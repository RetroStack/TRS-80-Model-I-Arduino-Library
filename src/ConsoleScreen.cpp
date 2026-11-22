/*
 * ConsoleScreen.cpp - Console-style screen implementation
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "ConsoleScreen.h"
#include "M1Shield.h"
#include "utils.h"
#include <Adafruit_GFX.h>

// Default console settings (text metrics and colors come from UITheme.h)
constexpr uint8_t DEFAULT_TAB_SIZE = 4;

// Constructor - initialize console with default settings
ConsoleScreen::ConsoleScreen() : ContentScreen()
{
    // Initialize text settings
    _textSize = 1;
    _drawTextSize = 1;
    _charWidth = UI_CHAR_WIDTH;
    _lineHeight = UI_CHAR_HEIGHT;

    // Colours are stored raw (RGB565) and converted at draw time, so the same
    // console renders correctly on panels with different colour formats.
    _textColor = UI_COLOR_TEXT_FG;
    _textBgColor = UI_COLOR_TEXT_BG;
    _hasTextBgColor = false; // Text is drawn on the console background
    _consoleBgColor = UI_COLOR_TEXT_BG;
    _tabSize = DEFAULT_TAB_SIZE;

    // Initialize cursor position
    _cursor = {0, 0, false};

    // Page and cache will be updated when text is written
    _pageWidth = 0;
    _pageHeight = 0;
    _contentLeft = 0;
    _contentTop = 0;
    _contentWidth = 0;
    _contentHeight = 0;

    // Initialize one-time execution tracking
    _screenOpenTime = 0;
    _hasExecutedOnce = false;

    // Initialize auto-forward functionality (disabled by default)
    _autoForwardEnabled = false;
    _autoForwardDelayMs = 5000; // Default 5 second delay
    _executeOnceCompleteTime = 0;
    _autoForwardTriggered = false;

    // Initialize paging management
    _pagingMode = PAGING_WAIT_BOTH; // Default to button and timeout-based paging
    _pagingTimeoutMs = 5000;        // Default 5 second timeout
    _isWaitingForPaging = false;
    _pagingWaitStartTime = 0;
    _pagingPaused = false;  // Paging timeout not paused initially
    _pagingBlocking = true; // A page that waits holds write() until it is turned
}

// Initialize console when screen becomes active
bool ConsoleScreen::open()
{
    // Call parent implementation first
    bool result = ContentScreen::open();

    // Reset one-time execution tracking
    _screenOpenTime = millis();
    _hasExecutedOnce = false;

    // Reset auto-forward tracking
    _executeOnceCompleteTime = 0;
    _autoForwardTriggered = false;

    // Reset paging state
    _pagingPaused = false;

    return result;
}

// Destructor
ConsoleScreen::~ConsoleScreen()
{
    // Base class handles cleanup
}

// Update cached screen dimensions from ContentScreen
void ConsoleScreen::_updateDimensions()
{
    _contentLeft = _getContentLeft();
    _contentTop = _getContentTop();
    _contentWidth = _getContentWidth();
    _contentHeight = _getContentHeight();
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
        _executeOnceCompleteTime = millis(); // Capture completion timestamp for auto-forward
    }

    // Check for auto-forward trigger (after executeOnce completes and delay passes)
    if (_autoForwardEnabled && _hasExecutedOnce && _executeOnceCompleteTime > 0)
    {
        if (millis() - _executeOnceCompleteTime >= _autoForwardDelayMs)
        {
            // Set flag and trigger auto-forward by calling actionTaken with BUTTON_MENU
            _autoForwardTriggered = true;
            _executeOnceCompleteTime = 0; // Prevent repeated triggering

            // Call actionTaken and handle the result properly
            Screen *newScreen = actionTaken(BUTTON_MENU, 0, 0);
            if (newScreen != nullptr)
            {
                // M1Shield switches once its call into this screen has
                // returned. Until then this screen is whole, also for a
                // subclass that goes on after its call to this loop().
                M1Shield.setScreen(newScreen);
                return;
            }
        }
    }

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

    // Check if auto-forward was triggered (no user action)
    if (_autoForwardTriggered)
    {
        _autoForwardTriggered = false; // Reset flag
        // Continue processing the BUTTON_MENU action (already set when called from loop)
    }
    else
    {
        // If this is a user-initiated action, cancel pending auto-forward
        if (_executeOnceCompleteTime > 0)
        {
            _executeOnceCompleteTime = 0; // Cancel pending auto-forward
        }

        // M1Shield.loop() has taken the press before loop() could poll for it.
        // One that pauses or turns a page that waits to be turned goes no further.
        if (_isWaitingForPaging &&
            _servicePaging((action & BUTTON_LEFT) != 0, (action & BUTTON_RIGHT) != 0,
                           (action & (BUTTON_MENU | BUTTON_SELECT | BUTTON_UP | BUTTON_DOWN | BUTTON_JOYSTICK)) != 0))
        {
            return nullptr;
        }
    }

    // Handle back/menu button to exit console. LoggerScreen inherits this, so
    // both of the screens that advertise a back control are covered here.
    Screen *backScreen = _handleBackAction(action);
    if (backScreen != nullptr)
    {
        return backScreen;
    }

    // No navigation for other actions - stay on console
    return nullptr;
}

// Draw the console content area
void ConsoleScreen::_drawContent()
{
    _updateDimensions();

    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Fill console background
    gfx.fillRect(_contentLeft, _contentTop, _contentWidth, _contentHeight, M1Shield.convertColor(_consoleBgColor));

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
// several lines rose over. On a target without a footer, a page that waits
// to be turned had its prompt in the overlay band, and gets it back.
void ConsoleScreen::_restoreOverlayContent(uint16_t top, uint16_t height)
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Of the rows that were cleared, those of the console
    const uint16_t contentTop = _getContentTop();
    const uint16_t contentEnd = (uint16_t)(contentTop + _getContentHeight());
    const uint16_t first = (top > contentTop) ? top : contentTop;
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

        if (step == CONSOLE_CHAR_DRAW && gfx != nullptr && x + _charWidth <= _contentWidth && y + _lineHeight <= _contentHeight)
        {
            gfx->setCursor(_contentLeft + x, _contentTop + y);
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
    if (!isActive() || size == 0)
        return 0;

    // A page that an earlier call left waiting: unless its time is up, the
    // prompt is shown again, in case something has drawn over it since.
    // Without blocking there is no need, the page is turned below.
    if (_isWaitingForPaging && _pagingBlocking && !_servicePaging(false, false, false))
    {
        _showPagingMessage();
    }

    size_t written = 0;
    while (written < size)
    {
        // Block execution if we're waiting for paging action
        _waitForPagingIfNeeded();

        _updateLayout();

        // Laid out once without drawing: that tells how much of the text the
        // page takes, whichever targets it is then drawn on
        const uint8_t *text = buffer + written;
        const ConsoleCursor start = _cursor;
        const size_t taken = _layoutText(text, size - written, false);

        // Each target replays that part from the same starting cursor
        if (taken > 0)
        {
            M1Shield.renderAll([this, text, taken, start]
                               {
                                   _cursor = start;
                                   _updateDimensions();

                                   // Resolved per target - never hoist this out
                                   Adafruit_GFX &gfx = M1Shield.getGFX();

                                   // Start bulk write transaction for better SPI performance
                                   gfx.startWrite();

                                   // Set text properties once for the entire bulk operation
                                   gfx.setTextColor(M1Shield.convertColor(_textColor), M1Shield.convertColor(_getTextBackground()));
                                   gfx.setTextSize(_drawTextSize);

                                   _layoutText(text, taken, true);

                                   gfx.endWrite();

                                   // Single display update after processing the whole part
                                   M1Shield.display();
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

    M1Shield.renderAll([this, wasWaiting]
                       {
                           // Inside this pass the band is put back on its
                           // target alone and pushed with the cleared page
                           if (wasWaiting)
                           {
                               _restoreOverlayBand();
                           }

                           // Dimensions and colour are per-target
                           _updateDimensions();

                           Adafruit_GFX &gfx = M1Shield.getGFX();
                           gfx.fillRect(_contentLeft, _contentTop, _contentWidth, _contentHeight,
                                        M1Shield.convertColor(_consoleBgColor));

                           M1Shield.display();
                       });
}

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

// Set console background color
// This color is used to clear the console area
void ConsoleScreen::setConsoleBackground(uint16_t color)
{
    // Stored raw; converted at draw time
    _consoleBgColor = color;
}

// Set text size
//
// The size is kept as asked for. Which size a display shows is settled when
// text is written, because the display need not be known before that.
void ConsoleScreen::setTextSize(uint8_t size)
{
    if (size < 1)
        size = 1;

    _textSize = size;
}

// Set tab size
void ConsoleScreen::setTabSize(uint8_t size)
{
    if (size < 1)
        size = 1;
    _tabSize = size;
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

// Set whether write() holds its caller while a page waits to be turned
//
// Without blocking, a page that fills still waits as its paging mode asks,
// but text that arrives while it waits turns it and is written on.
void ConsoleScreen::_setPagingBlocking(bool blocking)
{
    _pagingBlocking = blocking;
}

// Wait for paging input if needed
void ConsoleScreen::_waitForPagingIfNeeded()
{
    // Without blocking, what is written next turns a page that waits
    if (!_pagingBlocking)
    {
        continuePaging();
        return;
    }

    // Block execution until paging wait is resolved
    while (_isWaitingForPaging)
    {
        if (!_pollPaging())
        {
            // Small delay to prevent excessive CPU usage
            delay(10);
        }
    }
}

// Let a page that waits to be turned take its next step, with the buttons
// polled here
//
// Only the buttons the paging mode listens to are polled: LEFT and RIGHT in
// every mode, and every button, as for a dialog, where the mode listens to
// the buttons. A press of another one stays for M1Shield.loop() to report.
// Returns false when the page stays as it is.
bool ConsoleScreen::_pollPaging()
{
    const bool usesButtons = (_pagingMode == PAGING_WAIT_BUTTON || _pagingMode == PAGING_WAIT_BOTH);
    const uint16_t pressed = _pollButtons(usesButtons ? BUTTON_ANY : (BUTTON_LEFT | BUTTON_RIGHT));

    return _servicePaging((pressed & BUTTON_LEFT) != 0, (pressed & BUTTON_RIGHT) != 0,
                          (pressed & (BUTTON_MENU | BUTTON_SELECT | BUTTON_UP | BUTTON_DOWN | BUTTON_JOYSTICK)) != 0);
}

// ========== Paging Management Methods ==========

// Deal with a full page as the paging mode asks
//
// A mode that waits shows its prompt as soon as the page is full. Without a
// wait the page stays on the screen, so that its last line can be read, and
// is cleared when a character needs room: needsRoom tells whether one does.
void ConsoleScreen::_handlePaging(bool needsRoom)
{
    const bool usesTimeout = (_pagingMode == PAGING_WAIT_TIMEOUT || _pagingMode == PAGING_WAIT_BOTH);
    const bool usesButtons = (_pagingMode == PAGING_WAIT_BUTTON || _pagingMode == PAGING_WAIT_BOTH);

    switch (pageFullStep(usesTimeout, usesButtons, needsRoom))
    {
    case PAGE_FULL_TURN:
        cls();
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
    const bool usesTimeout = (_pagingMode == PAGING_WAIT_TIMEOUT || _pagingMode == PAGING_WAIT_BOTH);
    const bool usesButtons = (_pagingMode == PAGING_WAIT_BUTTON || _pagingMode == PAGING_WAIT_BOTH);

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

// Draw the paging prompt into the overlay band of the active target
void ConsoleScreen::_drawPagingMessage()
{
    if (!isActive())
        return;

    uint16_t top = _getOverlayTop();
    uint16_t height = _getOverlayHeight();
    if (height == 0)
        return;

    // The text is as large as the band can carry
    uint8_t textSize = _getOverlayTextSize();

    // Draw paging band (black on cyan)
    _drawOverlayBand(top, height, UI_COLOR_PAGING_BG, UI_COLOR_PAGING_FG, textSize);

    // The hints for the buttons that act on the page in this paging mode
    const bool usesTimeout = (_pagingMode == PAGING_WAIT_TIMEOUT || _pagingMode == PAGING_WAIT_BOTH);
    const bool usesButtons = (_pagingMode == PAGING_WAIT_BUTTON || _pagingMode == PAGING_WAIT_BOTH);
    const UIHintSet hints = pagingHints(usesTimeout, usesButtons, _pagingPaused);
    if (hints == 0)
        return; // No message to show

    // The band is 4 pixels clear of either edge
    const uint16_t width = saturatingSubtract(M1Shield.getScreenWidth(), 8);
    const uint16_t columns = width / uiCharWidth(textSize);

    // What a timeout does with the page, and behind it the hints: in full
    // where the band has the columns for the whole message, else compact
    char message[41]; // "Next in ", the seconds in up to 10 digits, "s - ", "[<] Pause [>] Next" and the terminating zero
    for (uint8_t compact = 0; compact < 2; compact++)
    {
        message[0] = '\0';
        if (usesTimeout && _pagingPaused)
        {
            strcpy_P(message, PSTR("Paused - "));
        }
        else if (usesTimeout)
        {
            // Drawn again after its time is up, the count stays at the end
            const unsigned long elapsed = millis() - _pagingWaitStartTime;
            unsigned long remaining = ((elapsed < _pagingTimeoutMs) ? (_pagingTimeoutMs - elapsed) : 0) / 1000 + 1;
            strcpy_P(message, PSTR("Next in "));
            ultoa(remaining, message + 8, 10);
            strcat_P(message, PSTR("s - "));
        }

        const uint8_t length = (uint8_t)strlen(message);
        hintTexts(hints, compact != 0, ' ', message + length, (uint8_t)(sizeof(message) - length));
        if (strlen(message) <= columns)
            break;
    }

    // Centered in the band and cut to what fits
    _drawCenteredText(message, 4, overlayTextY(top, height, uiCharHeight(textSize)), width, uiCharWidth(textSize));
}

// Show the paging prompt on every enabled render target
void ConsoleScreen::_showPagingMessage()
{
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

// Continue paging after it was paused
void ConsoleScreen::continuePaging()
{
    if (_isWaitingForPaging)
    {
        cls(); // Clears the prompt and the page, and ends the wait
    }
}

// Set auto-forward behavior
void ConsoleScreen::setAutoForward(bool enabled, unsigned long delayMs)
{
    _autoForwardEnabled = enabled;
    _autoForwardDelayMs = delayMs;

    // If disabling auto-forward, cancel any pending auto-forward
    if (!enabled)
    {
        _executeOnceCompleteTime = 0;
        _autoForwardTriggered = false;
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