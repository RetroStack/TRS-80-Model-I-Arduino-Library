/*
 * ConsoleScreen.cpp - Console-style screen implementation
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

// Built only into a sketch that brings the Adafruit GFX Library in, by
// including M1Shield.h, a screen header other than Screen.h or a display
// provider. The test comes before every include: avr-gcc 7.3 skips an
// #include of a header that an earlier __has_include did not find (GCC bug
// 80753), and arduino-cli would then not add the library to the build.
// CONTRIBUTING.md has the rule.
#if __has_include(<Adafruit_GFX.h>)

#include "ConsoleScreen.h"
#include "M1Shield.h"
#include "utils.h"
#include <Adafruit_GFX.h>

// Default console settings (text metrics and colors come from UITheme.h)
constexpr uint8_t DEFAULT_TAB_SIZE = 4;

// The time an auto-forward counts its delay from: now or the millisecond
// before, whichever is odd. 0 stands for none pending, and a time ahead of
// millis() would count as long past.
static unsigned long autoForwardStart()
{
    return (millis() - 1) | 1;
}

// Constructor - initialize console with default settings
ConsoleScreen::ConsoleScreen() : ContentScreen(),
                                 _cursor{0, 0, false},              // The cursor at the top left
                                 _lineHeight(UI_CHAR_HEIGHT),
                                 _charWidth(UI_CHAR_WIDTH),
                                 _turnInWrite(false),
                                 _textSize(1),
                                 _drawTextSize(1),
                                 _textColor(UI_COLOR_TEXT_FG),      // Colours are raw RGB565, converted at draw time for each panel
                                 _textBgColor(UI_COLOR_TEXT_BG),
                                 _hasTextBgColor(false),            // Text is drawn on the console background
                                 _consoleBgColor(UI_COLOR_TEXT_BG),
                                 _tabSize(DEFAULT_TAB_SIZE),
                                 _pageWidth(0),                     // The page is settled when text is written
                                 _pageHeight(0),
                                 _screenOpenTime(0),
                                 _hasExecutedOnce(false),
                                 _autoForwardEnabled(false),        // Auto-forward is off
                                 _autoForwardDelayMs(5000),         // Default 5 second delay
                                 _executeOnceCompleteTime(0),
                                 _autoForwardTriggered(false),
                                 _countdownBar(0),
                                 _pagingMode(PAGING_WAIT_BOTH),     // Default to button and timeout-based paging
                                 _pagingTimeoutMs(5000),            // Default 5 second timeout
                                 _isWaitingForPaging(false),
                                 _pagingWaitStartTime(0),
                                 _pagingPaused(false),              // Paging timeout not paused initially
                                 _pagingBlocking(true),             // A page that waits holds write() until it is turned
                                 _pagingSeconds(0),
                                 _leaving(false)
{
}

// Initialize console when screen becomes active
bool ConsoleScreen::open()
{
    // Call parent implementation first
    if (!ContentScreen::open())
    {
        return false;
    }

    // Reset one-time execution tracking
    _screenOpenTime = millis();
    _hasExecutedOnce = false;

    // Reset auto-forward tracking
    _executeOnceCompleteTime = 0;
    _autoForwardTriggered = false;

    // Reset paging state
    _pagingPaused = false;
    _leaving = false;

    return true;
}

// Destructor
ConsoleScreen::~ConsoleScreen()
{
    // Base class handles cleanup
}

// Settle the text size and the page that text is laid out in
//
// Both come from the active target. Outside a render pass that is the primary
// one, which decides the layout for every target, so that all of them break
// lines and pages at the same characters.
void ConsoleScreen::_updateLayout()
{
    // Only allow small text on very small displays
    _drawTextSize = isSmallDisplay() ? 1 : _textSize;
    _charWidth = uiCharWidth(_drawTextSize);
    _lineHeight = uiCharHeight(_drawTextSize);

    _pageWidth = _getContentWidth();
    _pageHeight = _getContentHeight();

    // Without a footer the paging prompt takes the bottom of the content
    // area. The page ends above it there, so the prompt covers no text.
    if (_pagingMode != PAGING_AUTO_CLEAR && _getFooterHeight() == 0)
    {
        _pageHeight = saturatingSubtract(_pageHeight, _getOverlayHeight());
    }
}

// Main loop processing for console screen updates
void ConsoleScreen::loop()
{
    // A page that waits to be turned is turned here when its timeout has run
    // out or a button asks for it, whether or not anything else is written
    if (_isWaitingForPaging)
    {
        _pollPaging();
    }

    // Check for one-time execution
    if (!_hasExecutedOnce && (millis() - _screenOpenTime >= 100))
    {
        _executeOnce();
        _hasExecutedOnce = true;
        _executeOnceCompleteTime = autoForwardStart();
    }

    // Menu ended a page wait on its way back, inside a print() that has
    // returned since. Until the switch the console shows nothing more, also
    // what a subclass prints after this call. A back screen that is not built
    // leaves the console as it is.
    if (_leaving)
    {
        Screen *backScreen = _handleBackAction(BUTTON_MENU);
        if (backScreen != nullptr)
        {
            M1Shield.setScreen(backScreen);
            return;
        }
        _leaving = false;
    }

    // Check for auto-forward trigger (after executeOnce completes and delay passes)
    uint8_t countdown = 0;
    if (_autoForwardEnabled && _hasExecutedOnce && _executeOnceCompleteTime > 0)
    {
        const unsigned long waited = millis() - _executeOnceCompleteTime;
        if (waited >= _autoForwardDelayMs)
        {
            // The auto-forward is a call of actionTaken(BUTTON_MENU), which
            // the flag marks as no input of the user for as long as it runs.
            // An input after it is the user's, also where a subclass handled
            // MENU itself and did not pass it on, or Menu ended a page wait
            // in that call.
            _autoForwardTriggered = true;
            _executeOnceCompleteTime = 0; // Prevent repeated triggering
            Screen *newScreen = actionTaken(BUTTON_MENU, 0, 0);
            _autoForwardTriggered = false;

            if (newScreen != nullptr)
            {
                // M1Shield switches once its call into this screen has
                // returned. Until then this screen is whole, also for a
                // subclass that goes on after its call to this loop().
                M1Shield.setScreen(newScreen);
                return;
            }
        }
        else
        {
            countdown = countdownBarValue(waited, _autoForwardDelayMs);
        }
    }

    // The progress bar fills while an auto-forward is pending, and is empty
    // again once none is: it went ahead, or a button cancelled it
    _setCountdownBar(countdown);

    // Call parent ContentScreen::loop() to handle notification timeouts
    ContentScreen::loop();
}

// Handle user input actions
Screen *ConsoleScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    (void)offsetX; // Parameter not used in console screen
    (void)offsetY; // Parameter not used in console screen

    if (!isActive())
    {
        return nullptr;
    }

    // The auto-forward calls with BUTTON_MENU, as no input of the user
    if (_autoForwardTriggered)
    {
        // Tested before the back action, which consumes a factory with a context
        if (ILogger::isSet(getLogger()) && !hasBackScreen())
        {
            getLogger()->warnF(F("ConsoleScreen[%s]: actionTaken(): the auto-forward leads nowhere; no back screen is set"), _logName());
        }
    }
    else
    {
        // If this is a user-initiated action, cancel pending auto-forward
        _executeOnceCompleteTime = 0;

        // M1Shield.loop() has taken the press before loop() could poll for it.
        // One that pauses or turns a page that waits to be turned goes no further.
        // The stick pushed left or right acts as LEFT or RIGHT.
        if (_isWaitingForPaging && _servicePagingButtons(action))
        {
            return nullptr;
        }
    }

    // Handle back/menu button to exit console. LoggerScreen inherits this, so
    // both of the screens that advertise a back control are covered here.
    // Any other action stays on the console: nullptr.
    return _handleBackAction(action);
}

// Draw the console content area
void ConsoleScreen::_drawContent()
{
    // Fill console background
    _fillContentArea(_consoleBgColor);

    // The text is gone, so what is written next starts a fresh page
    _resetPage();
}

// Start a fresh page: cursor at the top left and no page waiting
void ConsoleScreen::_resetPage()
{
    _cursor = {0, 0, false};
    _isWaitingForPaging = false;
    _pagingPaused = false;
}

// Blank the rows of the console that an overlay band covered
//
// The console keeps no copy of its text, so drawing its content again would
// empty it. This way only the text in those rows is lost: the overlay band
// where there is no footer, and every row that a dialog with a message of
// several lines rose over. A line of text that the band cut is blanked whole,
// so that no half of it is left above the band. On a target without a footer,
// a page that waits to be turned had its prompt in the overlay band, and gets
// it back.
void ConsoleScreen::_restoreOverlayContent(uint16_t top, uint16_t height)
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Of the rows that were cleared, those of the console, from the top of
    // the line of text the first of them lies in
    const uint16_t contentTop = _getContentTop();
    const uint16_t contentEnd = (uint16_t)(contentTop + _getContentHeight());
    const uint16_t first = consoleLineTop(contentTop, _lineHeight, top);
    const uint16_t end = ((uint16_t)(top + height) < contentEnd) ? (uint16_t)(top + height) : contentEnd;

    gfx.fillRect(_getContentLeft(), first, _getContentWidth(), saturatingSubtract(end, first), M1Shield.convertColor(_consoleBgColor));

    if (_isWaitingForPaging && _getFooterHeight() == 0)
    {
        _drawPagingMessage();
    }
}

// Draw the footer, or the paging prompt that stands in its place while a
// page waits to be turned
//
// Whatever draws the footer again, such as a notification or a dialog that
// goes, puts the prompt of a waiting page back instead. The footer names the
// menu button where it leads back; no other control does anything on a
// console.
void ConsoleScreen::_drawFooter()
{
    if (_isWaitingForPaging && _getFooterHeight() > 0)
    {
        _drawPagingMessage();
        return;
    }

    _drawFooterHints(backHint(hasBackScreen()));
}

// Move the cursor through text until the text ends or the page has to be
// turned
//
// Returns the number of characters taken. A character that needs room on a
// full page is not among them. With draw set, each character is also drawn on
// the active target, wherever all of it lies inside the content area of that
// target.
size_t ConsoleScreen::_layoutText(const uint8_t *text, size_t size, bool draw)
{
    // Resolved per target - never hoist this out
    Adafruit_GFX *gfx = draw ? &M1Shield.getGFX() : nullptr;

    // Content area of the target that is drawn on
    const uint16_t contentLeft = draw ? _getContentLeft() : 0;
    const uint16_t contentTop = draw ? _getContentTop() : 0;
    const uint16_t contentWidth = draw ? _getContentWidth() : 0;
    const uint16_t contentHeight = draw ? _getContentHeight() : 0;

    const ConsolePage page = {_pageWidth, _pageHeight, _charWidth, _lineHeight, _tabSize};

    size_t taken = 0;
    while (taken < size)
    {
        const char c = (char)text[taken];
        uint16_t x = 0;
        uint16_t y = 0;

        const ConsoleCharStep step = consoleCharStep(_cursor, page, c, x, y);
        if (step == CONSOLE_CHAR_TURN)
        {
            break;
        }

        if (step == CONSOLE_CHAR_DRAW && gfx != nullptr && x + _charWidth <= contentWidth && y + _lineHeight <= contentHeight)
        {
            gfx->setCursor(contentLeft + x, contentTop + y);
            gfx->print(c);
        }

        taken++;
    }

    return taken;
}

// Print Interface Implementation

// Write a single character to the console (Print interface)
size_t ConsoleScreen::write(uint8_t c)
{
    return write(&c, 1);
}

// Write buffer of characters to console (Print interface optimization)
size_t ConsoleScreen::write(const uint8_t *buffer, size_t size)
{
    if (!isActive() || buffer == nullptr || size == 0)
        return 0;

    // A console that Menu is leading back from shows nothing more and lets
    // its caller go at once
    if (_leaving)
        return size;

    // A page that an earlier call left waiting: unless its time is up, the
    // prompt is shown again, in case something has drawn over it since.
    // Without blocking there is no need, the page is turned below.
    if (_isWaitingForPaging && _pagingBlocking && !_servicePaging(false, false, false))
    {
        _showPagingMessage();
    }

    // Inside a render pass the text goes onto the target of that pass, which
    // the pass pushes once its frame is whole
    const bool ownPass = !M1Shield.getRenderManager().inRenderPass();

    size_t written = 0;
    while (written < size)
    {
        // Block execution if we're waiting for paging action
        _waitForPagingIfNeeded();

        // Menu ended the wait: the rest of the text is not shown
        if (_leaving)
            return size;

        _updateLayout();

        // Laid out once without drawing: that tells how much of the text the
        // page takes, whichever targets it is then drawn on
        const uint8_t *text = buffer + written;
        const ConsoleCursor start = _cursor;
        const size_t taken = _layoutText(text, size - written, false);

        // Each target replays that part from the same starting cursor
        if (taken > 0)
        {
            M1Shield.renderAll([this, text, taken, start, ownPass]
                               {
                                   _cursor = start;

                                   // Resolved per target - never hoist this out
                                   Adafruit_GFX &gfx = M1Shield.getGFX();

                                   // Start bulk write transaction for better SPI performance
                                   gfx.startWrite();

                                   // Set text properties once for the entire
                                   // bulk operation. GFX draws no background
                                   // behind text of the same color, so such
                                   // text lies on the console background: on
                                   // a 1-bit panel, where that comes out the
                                   // same as well, the text takes a color
                                   // that shows on it.
                                   const uint16_t background = M1Shield.convertColor(_getTextBackground());
                                   uint16_t color = M1Shield.convertColor(_textColor);
                                   if (color == background)
                                   {
                                       color = M1Shield.convertColor(_visibleTextColor(_textColor, _consoleBgColor));
                                   }
                                   gfx.setTextColor(color, background);
                                   gfx.setTextSize(_drawTextSize);

                                   _layoutText(text, taken, true);

                                   gfx.endWrite();

                                   // A notification on a target without a
                                   // footer stands on the bottom lines of the
                                   // page: it is drawn again over the text
                                   if (isNotificationActive() && _getFooterHeight() == 0)
                                   {
                                       _refreshFooter();
                                   }

                                   // Single display update after processing
                                   // the whole part, in a pass of its own
                                   if (ownPass)
                                   {
                                       M1Shield.display();
                                   }
                               });
        }

        written += taken;

        // The page is full. Text that is left needs room on the next one.
        if (_cursor.full)
        {
            _handlePaging(written < size);
        }
    }

    return size;
}

// Print a text held in flash
size_t ConsoleScreen::print(const __FlashStringHelper *text)
{
    return _printFlash(text, false);
}

// Print a text held in flash and a line end
size_t ConsoleScreen::println(const __FlashStringHelper *text)
{
    return _printFlash(text, true);
}

// Write a text held in flash, and CR LF after it if asked. Print writes a
// flash text one character at a time, and every write() draws on every
// display and pushes it; copied in parts, a line of up to 32 characters is
// one write(). The layout goes character by character either way.
size_t ConsoleScreen::_printFlash(const __FlashStringHelper *text, bool lineEnd)
{
    const char *source = reinterpret_cast<const char *>(text);
    size_t remaining = (source != nullptr) ? strlen_P(source) : 0;
    bool lineEndOwed = lineEnd;

    uint8_t part[32];
    size_t printed = 0;
    while (remaining > 0 || lineEndOwed)
    {
        size_t length = (remaining < sizeof(part)) ? remaining : sizeof(part);
        memcpy_P(part, source, length);
        source += length;
        remaining -= length;

        // The line end goes with the last part of the text where it fits
        if (remaining == 0 && lineEndOwed && length + 2 <= sizeof(part))
        {
            part[length++] = '\r';
            part[length++] = '\n';
            lineEndOwed = false;
        }

        size_t written = write(part, length);
        printed += written;
        if (written < length)
        {
            break; // The console is not active: nothing is shown
        }
    }

    return printed;
}

// Console Control Methods

// Clear screen and reset cursor to top-left
void ConsoleScreen::cls()
{
    // Reset cursor to top-left. A page that waits to be turned is turned by
    // this, and its prompt goes with it.
    const bool wasWaiting = _isWaitingForPaging;
    _resetPage();

    if (!isActive())
        return;

    // Inside a render pass the target of that pass is cleared, and the pass
    // pushes it once its frame is whole. A page that write() turns is pushed
    // with the text after it, so that no empty page is pushed before the
    // text; Menu that ends a page wait on its way back leaves no text to
    // follow.
    const bool ownPass = !M1Shield.getRenderManager().inRenderPass() && (!_turnInWrite || _leaving);

    M1Shield.renderAll([this, wasWaiting, ownPass]
                       {
                           // Dimensions and colour are per-target
                           _fillContentArea(_consoleBgColor);

                           // The overlay band is put back over the cleared
                           // page: the footer where the prompt of a page that
                           // waited stood, or the notification that is
                           // showing. On a target without a footer the
                           // notification stands on rows that were cleared
                           // just now. Inside this pass the band is put back
                           // on its target alone and pushed with the page.
                           if (wasWaiting || (isNotificationActive() && _getFooterHeight() == 0))
                           {
                               _restoreOverlayBand();
                           }

                           if (ownPass)
                           {
                               M1Shield.display();
                           }
                       });
}

// Clear the console and reset the cursor to top-left, as cls() does
void ConsoleScreen::clearScreen()
{
    cls();
}

// Console Configuration Methods

// Set text color
//
// The text is drawn on the console background, whichever that is when the
// text is written.
void ConsoleScreen::setTextColor(uint16_t foreground)
{
    // Stored raw; converted at draw time
    _textColor = foreground;
    _hasTextBgColor = false;
}

// Set text color and background color
void ConsoleScreen::setTextColor(uint16_t foreground, uint16_t background)
{
    // Stored raw; converted at draw time
    _textColor = foreground;
    _textBgColor = background;
    _hasTextBgColor = true;
}

// Set console background color, which the console area is cleared to
void ConsoleScreen::setBackgroundColor(uint16_t color)
{
    // Stored raw; converted at draw time
    _consoleBgColor = color;
}

// Set console background color, as setBackgroundColor() does
void ConsoleScreen::setConsoleBackground(uint16_t color)
{
    setBackgroundColor(color);
}

// The warning of setTextSize() and setTabSize() for a size of 0, held in flash once
static const char SIZE_IS_ZERO[] PROGMEM = "ConsoleScreen[%s]: %S(): size is 0; set to 1";

// Set text size
//
// The size is kept as asked for. Which size a display shows is settled when
// text is written, because the display need not be known before that.
void ConsoleScreen::setTextSize(uint8_t size)
{
    if (size < 1)
    {
        ILogger::logWarnF(getLogger(), (const __FlashStringHelper *)SIZE_IS_ZERO, _logName(), F("setTextSize"));
        size = 1;
    }

    _textSize = size;
}

// Set tab size
void ConsoleScreen::setTabSize(uint8_t size)
{
    if (size < 1)
    {
        ILogger::logWarnF(getLogger(), (const __FlashStringHelper *)SIZE_IS_ZERO, _logName(), F("setTabSize"));
        size = 1;
    }
    _tabSize = size;
}

// Get the text color set for output
uint16_t ConsoleScreen::getTextColor() const
{
    return _textColor;
}

// Get the color text is drawn on
uint16_t ConsoleScreen::getTextBackgroundColor() const
{
    return _getTextBackground();
}

// Check if text has a background color of its own
bool ConsoleScreen::hasTextBackgroundColor() const
{
    return _hasTextBackground();
}

// Get the console background color
uint16_t ConsoleScreen::getBackgroundColor() const
{
    return _consoleBgColor;
}

// Get the text size asked for
uint8_t ConsoleScreen::getTextSize() const
{
    return _textSize;
}

// Get the tab size in characters
uint8_t ConsoleScreen::getTabSize() const
{
    return _tabSize;
}

// Text foreground color set for output
uint16_t ConsoleScreen::_getTextColor() const
{
    return _textColor;
}

// Text background color output is drawn on
uint16_t ConsoleScreen::_getTextBackground() const
{
    return _hasTextBgColor ? _textBgColor : _consoleBgColor;
}

// Whether text has a background color of its own
bool ConsoleScreen::_hasTextBackground() const
{
    return _hasTextBgColor;
}

// Background color of the console area
uint16_t ConsoleScreen::_getConsoleBackground() const
{
    return _consoleBgColor;
}

// Whether the cursor stands at the start of a line
bool ConsoleScreen::_isAtLineStart() const
{
    return _cursor.x == 0;
}

// Count the lines of text a page holds, laid out as text written now would
// be. A fresh page takes its first line whatever its height.
uint16_t ConsoleScreen::_getPageLines()
{
    _updateLayout();
    return (_lineHeight > 0 && _pageHeight >= _lineHeight) ? (uint16_t)(_pageHeight / _lineHeight) : 1;
}

// Set whether write() holds its caller while a page waits to be turned
//
// Without blocking, a page that fills still waits as its paging mode asks,
// but text that arrives while it waits turns it and is written on.
void ConsoleScreen::_setPagingBlocking(bool blocking)
{
    _pagingBlocking = blocking;
}

// Check whether write() holds its caller while a page waits to be turned
bool ConsoleScreen::_isPagingBlocking() const
{
    return _pagingBlocking;
}

// Wait for paging input if needed
void ConsoleScreen::_waitForPagingIfNeeded()
{
    if (!_isWaitingForPaging)
    {
        return;
    }

    // The page is turned in here, and pushed with the text after it
    _turnInWrite = true;

    if (!_pagingBlocking)
    {
        // Without blocking, what is written next turns a page that waits
        continuePaging();
    }
    else
    {
        // Block execution until paging wait is resolved. A notification ends
        // on time meanwhile, and the prompt takes its place then, with the
        // count the poll has just brought up to date. What is held as the
        // wait begins, and when it ends, sends nothing more until it has been
        // let go, so that its repeat does not act on the screen afterwards.
        M1Shield.dropHeldInput();
        while (_isWaitingForPaging)
        {
            const bool stepped = _pollPaging();
            _expireNotification();
            if (!stepped)
            {
                // Small delay to prevent excessive CPU usage
                delay(10);
            }
        }
        M1Shield.dropHeldInput();
    }

    _turnInWrite = false;
}

// Let a page that waits to be turned take its next step, with the buttons
// polled here
//
// Every button is polled, in every mode, as for a dialog: a press is taken
// here, so a button the mode does not listen to does nothing, and one held as
// the wait ends is not reported afterwards. In PAGING_WAIT_TIMEOUT, where the
// other buttons do not turn the page, Menu ends the wait where a back screen
// is set: the page is turned, write() shows nothing more, and loop() leads
// back once the print() that waited has returned. Where the joystick is
// active, a direction the stick newly enters on the left acts as LEFT and one
// on the right as RIGHT, a diagonal by the side it leans to, also one a push
// leans into from straight up or down; up and down do nothing here. Returns
// false when the page stays as it is.
bool ConsoleScreen::_pollPaging()
{
    uint16_t pressed = _pollButtons(BUTTON_ANY);
    pressed |= _pollStickSide();

    if (!_pagingUsesButtons() && (pressed & BUTTON_MENU) && hasBackScreen())
    {
        _leaving = true;
        continuePaging();
        return true;
    }

    if (_servicePagingButtons(pressed))
    {
        return true;
    }

    // The prompt counts its timeout down: it is drawn again when the second
    // it shows has changed. A notification that stands in its place is not
    // drawn over; the prompt follows it with the count of that moment.
    if (_updatePagingSeconds() && !isNotificationActive())
    {
        _showPagingMessage();
    }

    return false;
}

// ========== Paging Management Methods ==========

// Deal with a full page as the paging mode asks
//
// A full page stays on the screen, so that its last line can be read, until a
// character needs room: needsRoom tells whether one does. Then a mode that
// waits shows its prompt, and the others clear the page. Called from write()
// alone, which draws that character next.
void ConsoleScreen::_handlePaging(bool needsRoom)
{
    const bool usesTimeout = _pagingUsesTimeout();
    const bool usesButtons = _pagingUsesButtons();

    switch (pageFullStep(usesTimeout, usesButtons, needsRoom))
    {
    case PAGE_FULL_TURN:
        // write() pushes the cleared page with the text after it
        _turnInWrite = true;
        cls();
        _turnInWrite = false;
        break;

    case PAGE_FULL_WAIT:
        // Start waiting for paging action
        _isWaitingForPaging = true;
        _pagingWaitStartTime = millis();
        _showPagingMessage();
        break;

    case PAGE_FULL_KEEP:
        break;
    }
}

// Let a page that waits to be turned take its next step
//
// The step follows from the paging mode, the time the page has waited and the
// buttons pressed. LEFT and RIGHT are named because they hold the timeout and
// turn the page; other stands for any other button. Returns false when the
// page stays as it is.
bool ConsoleScreen::_servicePaging(bool left, bool right, bool other)
{
    const bool usesTimeout = _pagingUsesTimeout();
    const bool usesButtons = _pagingUsesButtons();

    switch (pageWaitStep(usesTimeout, usesButtons, _pagingPaused, millis() - _pagingWaitStartTime,
                         _pagingTimeoutMs, left, right, other))
    {
    case PAGE_WAIT_PAUSE:
        _pagingPaused = true;
        _showPagingMessage(); // Update the message to show paused state
        return true;

    case PAGE_WAIT_TURN:
        continuePaging();
        return true;

    case PAGE_WAIT_KEEP:
        break;
    }

    return false;
}

// Let a waiting page take its next step for inputs given by their bits of
// ActionTaken: any leftward input holds the timeout as LEFT does, any
// rightward one turns the page as RIGHT does, and Menu, Select, Up, Down and
// the push of the stick are the other buttons
bool ConsoleScreen::_servicePagingButtons(uint16_t pressed)
{
    return _servicePaging((pressed & LEFT_ANY) != 0, (pressed & RIGHT_ANY) != 0,
                          (pressed & (BUTTON_MENU | BUTTON_SELECT | BUTTON_UP | BUTTON_DOWN | BUTTON_JOYSTICK)) != 0);
}

// Draw the paging prompt into the overlay band of the active target
void ConsoleScreen::_drawPagingMessage()
{
    if (!isActive())
        return;

    uint16_t top = _getOverlayTop();
    uint16_t height = _getOverlayHeight();
    if (height == 0)
        return;

    const bool usesTimeout = _pagingUsesTimeout();
    const bool usesButtons = _pagingUsesButtons();

    // The band is 4 pixels clear of either edge
    const uint16_t width = saturatingSubtract(M1Shield.getScreenWidth(), 8);

    // What a timeout does with the page, and the hints for the buttons that
    // act on it in this paging mode. The text is as large as the band can
    // carry where the prompt fits it whole, and small where it does not.
    char message[PAGE_PROMPT_SIZE];
    uint8_t textSize = _getOverlayTextSize();
    while (!pagePromptText(usesTimeout, usesButtons, _pagingPaused, _pagingSeconds, _pagingTimeoutMs,
                           (uint16_t)(width / uiCharWidth(textSize)), message, sizeof(message)) &&
           textSize > 1)
    {
        textSize--;
    }

    // Draw paging band (black on cyan)
    _drawOverlayBand(top, height, UI_COLOR_PAGING_BG, UI_COLOR_PAGING_FG, textSize);

    // Centered in the band and cut to what fits
    _drawCenteredText(message, 4, overlayTextY(top, height, uiCharHeight(textSize)), width, uiCharWidth(textSize));
}

// Bring the count the paging prompt shows up to date
//
// The prompt shows the seconds left of a timeout that runs. Returns whether
// that count changed, which is when the prompt has to be drawn again.
bool ConsoleScreen::_updatePagingSeconds()
{
    return pageCountdownStep(_pagingUsesTimeout(), _pagingPaused, millis() - _pagingWaitStartTime, _pagingTimeoutMs, _pagingSeconds);
}

// Show the paging prompt on every enabled render target
//
// A notification that is showing keeps its place: the prompt is not drawn over
// it, and follows it when it goes, as the footer or the content is put back.
void ConsoleScreen::_showPagingMessage()
{
    // Every target shows the count of this moment
    _updatePagingSeconds();

    if (isNotificationActive())
    {
        return;
    }

    M1Shield.renderAll([this]
                       {
                           _drawPagingMessage();
                           M1Shield.display();
                       });
}

// ========== Paging Configuration Methods ==========

// Set paging mode
//
// A page that waits to be turned is from here on turned as the new mode asks:
// at once when that mode waits for nothing, and otherwise with a fresh
// timeout and the prompt of that mode.
void ConsoleScreen::setPagingMode(ConsolePagingMode mode)
{
    if (mode == _pagingMode)
        return;

    _pagingMode = mode;

    if (!_isWaitingForPaging)
        return;

    if (mode == PAGING_AUTO_CLEAR)
    {
        continuePaging();
    }
    else
    {
        _pagingPaused = false;
        _pagingWaitStartTime = millis();
        _showPagingMessage();
    }
}

// Set paging timeout
void ConsoleScreen::setPagingTimeout(uint16_t timeoutMs)
{
    _pagingTimeoutMs = timeoutMs;
}

// Get current paging mode
ConsolePagingMode ConsoleScreen::getPagingMode() const
{
    return _pagingMode;
}

// Get current paging timeout
uint16_t ConsoleScreen::getPagingTimeout() const
{
    return _pagingTimeoutMs;
}

// Check if console is currently waiting for paging action
bool ConsoleScreen::isWaitingForPaging() const
{
    return _isWaitingForPaging;
}

// Turn a page that waits to be turned: the prompt and the page are cleared
void ConsoleScreen::continuePaging()
{
    if (_isWaitingForPaging)
    {
        cls(); // Clears the prompt and the page, and ends the wait
    }
}

// Set auto-forward behavior
//
// Switched on once _executeOnce() has run, it counts its delay from now: also
// after an input cancelled it, and where _executeOnce() returned long ago. A
// countdown that runs is not put back by switching it on again.
void ConsoleScreen::setAutoForward(bool enabled, unsigned long delayMs)
{
    const bool wasEnabled = _autoForwardEnabled;
    _autoForwardEnabled = enabled;
    _autoForwardDelayMs = delayMs;

    // If disabling auto-forward, cancel any pending auto-forward
    if (!enabled)
    {
        _executeOnceCompleteTime = 0;
        _autoForwardTriggered = false;
    }
    else if (isActive() && _hasExecutedOnce && (!wasEnabled || _executeOnceCompleteTime == 0))
    {
        _executeOnceCompleteTime = autoForwardStart();
    }
}

// Count the delay of a pending auto-forward down in the progress bar; 0
// empties the bar
//
// The bar is this console's while it is empty or holds the value the console
// gave it. With any other value in it the sketch is using it, and it is left
// as it is.
void ConsoleScreen::_setCountdownBar(uint8_t value)
{
    if (getProgressValue() != _countdownBar)
    {
        _countdownBar = 0; // The sketch's, until the sketch empties it
        return;
    }

    if (value != _countdownBar)
    {
        _countdownBar = value;
        setProgressValue(value);
    }
}

// Check if auto-forward is enabled
bool ConsoleScreen::isAutoForwardEnabled() const
{
    return _autoForwardEnabled;
}

// Get the auto-forward delay
unsigned long ConsoleScreen::getAutoForwardDelay() const
{
    return _autoForwardDelayMs;
}

#endif // __has_include(<Adafruit_GFX.h>)
