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
    _consoleBgColor = UI_COLOR_TEXT_BG;
    _tabSize = DEFAULT_TAB_SIZE;

    // Initialize cursor position
    _currentX = 0;
    _currentY = 0;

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
    _showPagingPrompt = true; // Show prompts by default
    _pagingPaused = false;    // Paging timeout not paused initially
    _pagingBlocking = true;   // A page that waits holds write() until it is turned

    // Set default button labels
    const char *buttonItems[1] = {"[M] Back"};
    setButtonItems(buttonItems, 1);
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
    if (_pagingMode != PAGING_AUTO_CLEAR && _showPagingPrompt && _getFooterHeight() == 0)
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
    _currentX = 0;
    _currentY = 0;
    _isWaitingForPaging = false;
    _pagingPaused = false;
}

// Blank the rows of the console that an overlay band covered
//
// The console keeps no copy of its text, so drawing its content again would
// empty it. This way only the text in those rows is lost.
void ConsoleScreen::_restoreOverlayContent()
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    gfx.fillRect(_getContentLeft(), _getOverlayTop(), _getContentWidth(), _getOverlayHeight(), M1Shield.convertColor(_consoleBgColor));
}

// Move to the next line (newline operation)
//
// Returns false when the page has no room for that line.
bool ConsoleScreen::_newLine()
{
    _currentX = 0;
    _currentY += _lineHeight;

    return _currentY + _lineHeight < _pageHeight;
}

// Process tab character - move to next tab stop
//
// Returns false when that is on a line the page has no room for.
bool ConsoleScreen::_processTab()
{
    // Calculate current character position
    uint16_t charPos = _currentX / _charWidth;

    // Calculate next tab stop
    uint16_t nextTabStop = ((charPos / _tabSize) + 1) * _tabSize;
    uint16_t nextTabX = nextTabStop * _charWidth;

    // Check if tab stop fits on current line
    if (nextTabX < _pageWidth)
    {
        _currentX = nextTabX;
        return true;
    }

    return _newLine();
}

// Move the cursor through text until the text or the page ends
//
// Returns the number of characters taken. A character that finds the page
// full is not among them, unless it is the newline or tab that filled it, and
// pageFull is set. With draw set, each character is also drawn on the active
// target, wherever all of it lies inside the content area of that target.
size_t ConsoleScreen::_layoutText(const uint8_t *text, size_t size, bool draw, bool &pageFull)
{
    // Resolved per target - never hoist this out
    Adafruit_GFX *gfx = draw ? &M1Shield.getGFX() : nullptr;

    size_t taken = 0;
    while (taken < size && !pageFull)
    {
        const char c = (char)text[taken];

        if (c == '\n')
        {
            pageFull = !_newLine();
        }
        else if (c == '\t')
        {
            pageFull = !_processTab();
        }
        else if (c >= 32 && c <= 126) // Printable ASCII characters
        {
            // Check if character would exceed line width. The first one of a
            // line always stays on it, so that every line takes a character.
            if (_currentX > 0 && _currentX + _charWidth > _pageWidth && !_newLine())
            {
                pageFull = true;
                break;
            }

            if (gfx != nullptr && _currentX + _charWidth <= _contentWidth && _currentY + _lineHeight <= _contentHeight)
            {
                gfx->setCursor(_contentLeft + _currentX, _contentTop + _currentY);
                gfx->print(c);
            }

            // Advance cursor position
            _currentX += _charWidth;
        }
        // Ignore other control characters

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
        const uint16_t startX = _currentX;
        const uint16_t startY = _currentY;
        bool pageFull = false;
        const size_t taken = _layoutText(text, size - written, false, pageFull);

        // Each target replays that part from the same starting cursor
        if (taken > 0)
        {
            M1Shield.renderAll([this, text, taken, startX, startY]
                               {
                                   _currentX = startX;
                                   _currentY = startY;
                                   _updateDimensions();

                                   // Resolved per target - never hoist this out
                                   Adafruit_GFX &gfx = M1Shield.getGFX();

                                   // Start bulk write transaction for better SPI performance
                                   gfx.startWrite();

                                   // Set text properties once for the entire bulk operation
                                   gfx.setTextColor(M1Shield.convertColor(_textColor), M1Shield.convertColor(_textBgColor));
                                   gfx.setTextSize(_drawTextSize);

                                   bool ignored = false;
                                   _layoutText(text, taken, true, ignored);

                                   gfx.endWrite();

                                   // Single display update after processing the whole part
                                   M1Shield.display();
                               });
        }

        written += taken;

        // What is left of the text goes on the next page
        if (pageFull)
        {
            _handlePaging();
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

    if (wasWaiting)
    {
        _restoreOverlayBand();
    }

    M1Shield.renderAll([this]
                       {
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

// Set text color and background color
void ConsoleScreen::setTextColor(uint16_t foreground, uint16_t background)
{
    // Stored raw; converted at draw time
    _textColor = foreground;
    _textBgColor = background;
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

// Text background color set for output
uint16_t ConsoleScreen::_getTextBackground() const
{
    return _textBgColor;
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
// Only the buttons the paging mode listens to are polled. A press of another
// one stays for M1Shield.loop() to report. Returns false when the page stays
// as it is.
bool ConsoleScreen::_pollPaging()
{
    const bool left = M1Shield.wasLeftPressed();
    const bool right = M1Shield.wasRightPressed();
    const bool other = (_pagingMode == PAGING_WAIT_BUTTON || _pagingMode == PAGING_WAIT_BOTH) &&
                       (M1Shield.wasMenuPressed() || M1Shield.wasSelectPressed() || M1Shield.wasUpPressed() ||
                        M1Shield.wasDownPressed() || M1Shield.wasJoystickPressed());

    return _servicePaging(left, right, other);
}

// ========== Paging Management Methods ==========

// Handle a full page based on current mode
void ConsoleScreen::_handlePaging()
{
    if (_pagingMode == PAGING_AUTO_CLEAR)
    {
        // Original behavior - clear immediately
        cls();
        return;
    }

    // Start waiting for paging action
    _isWaitingForPaging = true;
    _pagingWaitStartTime = millis();
    _showPagingMessage();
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

    // Prepare message text based on current paging mode
    String message = "";
    switch (_pagingMode)
    {
    case PAGING_WAIT_BUTTON:
        message = "Any button to continue";
        break;

    case PAGING_WAIT_TIMEOUT:
    case PAGING_WAIT_BOTH:
        if (_pagingPaused)
        {
            message = "Paused - [>] go";
        }
        else
        {
            unsigned long remaining = (_pagingTimeoutMs - (millis() - _pagingWaitStartTime)) / 1000 + 1;
            message = "Next in " + String(remaining) + "s - [<] hold [>] go";
        }
        break;

    default:
        return; // No message to show
    }

    // Centered in the band, 4 pixels clear of either edge, and cut to what fits
    _drawCenteredText(message.c_str(), 4, overlayTextY(top, height, uiCharHeight(textSize)),
                      saturatingSubtract(M1Shield.getScreenWidth(), 8), uiCharWidth(textSize));
}

// Show the paging prompt on every enabled render target
void ConsoleScreen::_showPagingMessage()
{
    if (!_showPagingPrompt)
        return;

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