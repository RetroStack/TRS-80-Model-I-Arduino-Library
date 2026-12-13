/*
 * ContentScreen.cpp - Structured layout template for screens with header, content, footer, and progress bar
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

#include "ContentScreen.h"
#include "M1Shield.h"
#include "utils.h"
#include <Adafruit_GFX.h>

// Half the height of size-1 text as the overlay band of a small display is
// sized by it; the character cell itself and every color come from UITheme.h.
// Text is centered in a band or an area with overlayTextY().
constexpr uint8_t TEXT_SIZE_1_HALF_HEIGHT = 3; // Half-height of size-1 text

// Height of the overlay band of a display without a footer: one line of
// size-1 text with a margin, borrowed from the bottom of the content area
constexpr uint16_t SMALL_OVERLAY_HEIGHT = (TEXT_SIZE_1_HALF_HEIGHT * 2) + 4;

// Header region styling. The heights of the header, the footer and the
// progress bar, and the padding between them, come from uiChrome() in UITheme.h.
constexpr uint8_t HEADER_TEXT_SIZE = 80;    // Most characters of a header text that a subclass builds, the terminator included: a line of 480 pixels at text size 1
constexpr uint16_t HEADER_MARGIN = 2;       // Pixels the header line keeps free at either end of the panel
constexpr uint8_t HEADER_POSITION_SIZE = 2; // Text size of a list position in the header of a display that is not small

// Said when the list of the button labels cannot be allocated, by both forms
// of setButtonItems() that allocate one. It takes the name of the screen.
static const char NO_LABEL_LIST[] PROGMEM = "ContentScreen[%s]: setButtonItems(): cannot allocate the label list; the footer has no labels";

// A text as a log line takes it: an empty one in place of none
static const char *textOrEmpty(const char *text)
{
    return (text != nullptr) ? text : "";
}

// Log that there is no memory for the copy of a text that a dialog was to
// show, while there is the stack for the line. The lines of the two functions
// differ in the name of the function and in what the call answers: outcome is
// empty for an alert and names the left choice for a confirmation.
static void logNoTextMemory(ILogger *logger, const char *screen, const __FlashStringHelper *function, const __FlashStringHelper *outcome)
{
    if (ILogger::isSet(logger) && canLogAllocFailure(logger))
    {
        logger->errF(F("ContentScreen[%s]: %S(): cannot allocate the text; it is not shown%S"), screen, function, outcome);
    }
}

// Said for a String without text, in Screen.cpp: it takes the class, the
// name of the screen and the function
extern const char SCREEN_NO_STRING_TEXT[] PROGMEM;

// Log that a String a function was given has no text, while there is the
// stack for the line: a String has none where the heap was short
static inline __attribute__((always_inline)) void logNoStringText(ILogger *logger, const char *screen, const __FlashStringHelper *function)
{
    if (ILogger::isSet(logger) && canLogAllocFailure(logger))
    {
        logger->errF((const __FlashStringHelper *)SCREEN_NO_STRING_TEXT, F("ContentScreen"), screen, function);
    }
}

// Log that a dialog was asked for on a screen that is not open, where it is
// not shown and not waited for; outcome as for logNoTextMemory()
static void logNotOpen(ILogger *logger, const char *screen, const __FlashStringHelper *function, const char *text, const __FlashStringHelper *outcome)
{
    ILogger::logErrF(logger, F("ContentScreen[%s]: %S(): the screen is not open; '%s' is not shown%S"), screen, function, text, outcome);
}

// Said when a back screen factory returns nullptr: an error about a failed
// allocation where the factory took its context, a debug line where it did not
static const char BACK_NOT_CREATED[] PROGMEM = "ContentScreen[%s]: _handleBackAction(): the back screen was not created; this screen stays";

// What a confirmation that is not shown answers, as its line says
static const char LEFT_ANSWERED[] PROGMEM = "; the left choice is answered";

// Constructor
ContentScreen::ContentScreen() : Screen(),
                                 _buttonItems(nullptr),                          // No button storage allocated initially
                                 _buttonItemCount(0),
                                 _hasOwnButtonItems(false),                      // The footer shows the hints of the screen until the sketch sets labels
                                 _footerHints(0),
                                 _progressValue(0),
                                 _notificationText(nullptr),                     // No notification
                                 _notificationStartTime(0),
                                 _notificationDuration(0),
                                 _notificationCheckTime(0),
                                 _notificationActive(false),
                                 _notificationBgColor(UI_COLOR_NOTIFICATION_BG),
                                 _backScreenFactory(nullptr),                    // No back destination until one is set
                                 _backScreenContext(nullptr),
                                 _backScreenContextFree(nullptr),
                                 _errorMessage(nullptr),                         // Not in an error state
                                 _errorText(nullptr),
                                 _shownListIndex(0),                             // No header drawn yet
                                 _shownListCount(0),
                                 _isHeaderInvalid(false),
                                 _isCopyFailureLogged(false),
                                 _stickPush(0)                                   // No push of the stick under way
{
}

// Show a message in place of the content
//
// Every error state of the screens of the library is set here, which makes
// this the one line in the log for all of them. "Out of memory" is logged
// only while the stack has room for the line.
void ContentScreen::_setErrorState(const __FlashStringHelper *message)
{
    if (message != nullptr && ILogger::isSet(getLogger()) && (message != uiText(UI_TEXT_NO_MEMORY) || hasAllocFailureLogStack()))
    {
        getLogger()->warnF(F("ContentScreen[%s]: _setErrorState(): '%S' is shown in place of the content"), _logName(), message);
    }

    _setError(message, nullptr);
}

// Show a copy of a message in place of the content
void ContentScreen::_setErrorState(const char *message)
{
    if (message == nullptr)
    {
        _setError(nullptr, nullptr);
        return;
    }

    // The flash message stands in for the copy when there is no memory for
    // it. The line says the text that is shown.
    char *copy = strdup(message);
    if (copy != nullptr)
    {
        ILogger::logWarnF(getLogger(), F("ContentScreen[%s]: _setErrorState(): '%s' is shown in place of the content"), _logName(), copy);
    }
    else
    {
        _logAllocFailure(F("ContentScreen[%s]: _setErrorState(): cannot allocate the message"));
        _setErrorState(uiText(UI_TEXT_NO_MEMORY));
        return;
    }

    _setError(uiText(UI_TEXT_NO_MEMORY), copy);
}

// Show a copy of an Arduino String object in place of the content. One
// without text clears the error, as nullptr does, and is logged.
void ContentScreen::_setErrorState(String message)
{
    if (message.c_str() == nullptr)
    {
        logNoStringText(getLogger(), _logName(), F("_setErrorState"));
    }
    _setErrorState(message.c_str());
}

// The same without a message: the error state is cleared, as by a null C
// string
void ContentScreen::_setErrorState(decltype(nullptr))
{
    _setError(nullptr, nullptr);
}

// Replace the error shown and redraw. The text, if there is one, is owned from
// here on and shown in place of the flash message.
void ContentScreen::_setError(const __FlashStringHelper *message, char *ownedText)
{
    free(_errorText);
    _errorText = ownedText;
    _errorMessage = message;

    if (isActive())
    {
        refresh();
    }
}

// Resume drawing content
void ContentScreen::_clearErrorState()
{
    if (_errorMessage == nullptr)
    {
        return;
    }

    _setError(nullptr, nullptr);
}

// Whether an error is being shown instead of the content
bool ContentScreen::_hasErrorState() const
{
    return _errorMessage != nullptr;
}

// Next selectable item, wrapping at either end
uint8_t ContentScreen::_findNextEnabledItem(uint8_t startIndex, bool forward, uint8_t itemCount) const
{
    if (itemCount == 0)
        return 0;

    if (startIndex >= itemCount)
    {
        startIndex = itemCount - 1;
    }

    // Nothing enabled leaves the index where it was
    _findEnabledItem(startIndex, forward, itemCount);
    return startIndex;
}

// _isItemEnabled() of a screen, as the index helpers in utils ask it
bool ContentScreen::_isItemEnabledAt(uint8_t index, const void *screen)
{
    return static_cast<const ContentScreen *>(screen)->_isItemEnabled(index);
}

// Settle on an item that can be selected
bool ContentScreen::_findEnabledItem(uint8_t &index, bool forward, uint8_t itemCount) const
{
    return findEnabledIndex(index, itemCount, forward, _isItemEnabledAt, this);
}

// Move to the next item that can be selected
bool ContentScreen::_stepEnabledItem(uint8_t &index, bool forward, uint8_t itemCount) const
{
    return stepEnabledIndex(index, itemCount, forward, _isItemEnabledAt, this);
}

// What an input asks of a list of items that follow each other along one axis
//
// An input along the axis selects the item before or after the selected one.
// An input across it activates the selected item, as the select button and
// the push of the stick do, and the menu button leaves the screen. Of inputs
// that arrive together, activating comes first, then leaving, then the item
// before. A diagonal of the stick counts for the axis the stick is further
// out on, and for neither when it is as far out on both.
ContentScreen::ItemAction ContentScreen::_itemActionOf(ActionTaken action, int8_t offsetX, int8_t offsetY, bool vertical)
{
    const uint16_t diagonals = JOYSTICK_UP_LEFT | JOYSTICK_UP_RIGHT | JOYSTICK_DOWN_LEFT | JOYSTICK_DOWN_RIGHT;
    const int8_t alongOffset = vertical ? offsetY : offsetX;
    const int8_t acrossOffset = vertical ? offsetX : offsetY;
    const uint8_t along = (uint8_t)abs(alongOffset);
    const uint8_t across = (uint8_t)abs(acrossOffset);

    // The inputs that count for each axis: the straight ones for both, and
    // the diagonals for the one the stick is further out on
    uint16_t alongInputs = action & (uint16_t)~diagonals;
    uint16_t acrossInputs = alongInputs;
    if (along > across)
    {
        alongInputs = action;
    }
    else if (across > along)
    {
        acrossInputs = action;
    }

    if (acrossInputs & (BUTTON_SELECT | BUTTON_JOYSTICK | (vertical ? (LEFT_ANY | RIGHT_ANY) : (UP_ANY | DOWN_ANY))))
    {
        return ITEM_ACTION_ACTIVATE;
    }
    if (action & BUTTON_MENU)
    {
        return ITEM_ACTION_BACK;
    }
    if (alongInputs & (vertical ? UP_ANY : LEFT_ANY))
    {
        return ITEM_ACTION_PREVIOUS;
    }
    if (alongInputs & (vertical ? DOWN_ANY : RIGHT_ANY))
    {
        return ITEM_ACTION_NEXT;
    }
    return ITEM_ACTION_NONE;
}

// The copy made of a flash string, as it is given
//
// Without the memory for it there is no copy. That is logged with the line
// given, which takes the title of the screen as its one argument. A draw
// path comes here for every text of every frame, and a copy that fails keeps
// failing: the first one is logged for a screen.
const char *ContentScreen::_flashTextOrLog(const char *copy, const __FlashStringHelper *failureFormat) const
{
    if (copy == nullptr && !_isCopyFailureLogged)
    {
        _isCopyFailureLogged = true;
        _logAllocFailure(failureFormat);
    }

    return copy;
}

// Set where the menu button leads
void ContentScreen::setBackScreen(BackScreenFactory factory, void *context, BackScreenContextFree freeContext)
{
    // The destination being replaced never ran, so its context is still owned here
    if (context != _backScreenContext)
    {
        _freeBackScreenContext();
    }

    const bool hadBackScreen = hasBackScreen();

    _backScreenFactory = factory;
    _backScreenContext = context;
    _backScreenContextFree = freeContext;

    // The footer names the menu button only where it leads back
    if (hadBackScreen != hasBackScreen())
    {
        _refreshFooter();
    }
}

// Whether a back destination has been set
bool ContentScreen::hasBackScreen() const
{
    return _backScreenFactory != nullptr;
}

// Build the back screen if the menu button was pressed
Screen *ContentScreen::_handleBackAction(ActionTaken action)
{
    if (!(action & BUTTON_MENU) || _backScreenFactory == nullptr)
    {
        return nullptr;
    }

    BackScreenFactory factory = _backScreenFactory;
    void *context = _backScreenContext;

    // A context changes hands exactly once. The factory owns it from here on,
    // so nothing stays behind that could pass it on or release it again.
    if (context != nullptr)
    {
        _backScreenFactory = nullptr;
        _backScreenContext = nullptr;
        _backScreenContextFree = nullptr;
    }

    Screen *backScreen = factory(context);

    if (backScreen == nullptr)
    {
        const __FlashStringHelper *line = (const __FlashStringHelper *)BACK_NOT_CREATED;

        // A factory that took its context and built nothing leaves this
        // screen without a way back, and its footer says so. The factories
        // of the library fail only for want of memory, and the display says
        // that, as a file browser does that cannot build a viewer.
        if (context != nullptr)
        {
            _logAllocFailure(line);
            _refreshFooter();
            notifyF(uiText(UI_TEXT_NO_MEMORY));
        }
        // A factory without a context returns nullptr to keep this screen,
        // as ContentScreen.md says, and is asked again by the next press: a
        // debug line, not one about a failed allocation. It waits for the
        // stack all the same, since a factory of new (std::nothrow) returns
        // nullptr without memory as well, but is not counted.
        else if (ILogger::isSet(getLogger()) && hasAllocFailureLogStack())
        {
            getLogger()->debugF(line, _logName());
        }
    }

    return backScreen;
}

// Begin to handle an input on a screen whose menu button only leads back
//
// A screen that is not active takes no input, and the menu button builds the
// back screen where one is set. In both cases result is what actionTaken()
// has to return and the input is dealt with. Otherwise it is the caller's to
// handle, the menu button included where no back screen is set or it could
// not be built.
bool ContentScreen::_beginAction(ActionTaken action, Screen *&result)
{
    result = nullptr;
    if (!isActive())
    {
        return false;
    }

    result = _handleBackAction(action);
    return result == nullptr;
}

// Hand the back destination over to the caller and forget it
void ContentScreen::_releaseBackScreen(BackScreenFactory &factory, void *&context, BackScreenContextFree &freeContext)
{
    factory = _backScreenFactory;
    context = _backScreenContext;
    freeContext = _backScreenContextFree;

    _backScreenFactory = nullptr;
    _backScreenContext = nullptr;
    _backScreenContextFree = nullptr;
}

// Release a back context that no factory received
void ContentScreen::_freeBackScreenContext()
{
    if (_backScreenContext != nullptr && _backScreenContextFree != nullptr)
    {
        _backScreenContextFree(_backScreenContext);
    }

    _backScreenContext = nullptr;
    _backScreenContextFree = nullptr;
}

// Destructor: the labels are freed without the footer being drawn
ContentScreen::~ContentScreen()
{
    _freeButtonItems();
    _clearNotification();
    _freeBackScreenContext();
    free(_errorText);
}

// Draw the complete screen layout with header, content, footer, and progress bar
void ContentScreen::_drawScreen()
{
    if (!isActive())
        return;

    uint16_t screenWidth = M1Shield.getScreenWidth();

    Adafruit_GFX &gfx = M1Shield.getGFX();
    gfx.fillScreen(M1Shield.convertColor(UI_COLOR_SCREEN_BG));

    // Render all layout regions in order
    _drawHeader();

    // Every target is drawn in a pass like this one, so that is the text
    // and the list position every header shows from here on
    const ListPosition position = _getHeaderListPosition();
    _shownListIndex = position.index;
    _shownListCount = position.count;
    _isHeaderInvalid = false;

    _drawMainContent(); // Combines primary and secondary content with borders

    // Draw either notification or footer
    if (_notificationActive)
    {
        _drawNotification();
    }
    else
    {
        _drawFooter();
    }

    _drawProgressBar();

    // Add decorative border if not a small display
    if (!isSmallDisplay())
    {
        // Draw separator line above progress bar
        uint16_t progressTop = _getProgressBarTop();
        gfx.drawFastHLine(0, progressTop - 1, screenWidth, M1Shield.convertColor(UI_COLOR_SCREEN_FG));
    }
}

// Combines primary and secondary content areas with borders
void ContentScreen::_drawMainContent()
{
    if (!isActive())
        return;

    _drawPrimaryContent();
    _drawContentFrame();
}

// Draw primary content, or the error that replaces it
void ContentScreen::_drawPrimaryContent()
{
    if (_errorMessage != nullptr)
    {
        // The copy of a message from RAM, or the flash message, read where
        // it lies
        if (_errorText != nullptr)
        {
            _drawMessage(_errorText, false);
        }
        else
        {
            _drawMessage((const char *)_errorMessage, true);
        }
        _drawMessageHints(_footerHints, false);
    }
    else
    {
        _drawContent();
    }
}

// Draw hints on a target without a footer, where no footer shows them:
// compact, centered, one line under a message drawn in place of the content,
// where the content area has room for it. Those that leave an error state
// stand under its message, and BinaryFileViewer's under the note of an empty
// file, which SELECT reads again.
void ContentScreen::_drawMessageHints(UIHintSet hints, bool clear)
{
    if (!isActive() || _getFooterHeight() != 0)
        return;

    const uint16_t top = _getContentTop();
    const uint16_t height = _getContentHeight();
    const uint8_t messageHeight = uiCharHeight(_getMessageTextSize());
    const uint16_t y = (uint16_t)(overlayTextY(top, height, messageHeight) + messageHeight + 2);
    _drawHintLine(hints, _getContentLeft(), y, _getContentWidth(), (uint16_t)(top + height), true, clear);
}

// The order in which hints are left out where the lines of hints under an
// error or an empty folder do not hold them all: those that help least to
// leave the state first, and [M]Back, [M]Up, [^v]Retry and [S]Retry last.
// The paging hints of a console, which no such line shows, come between.
static const uint8_t HINT_DROP_ORDER[] PROGMEM = {
    UI_HINT_AUTO, UI_HINT_SCROLL, UI_HINT_ENDS, UI_HINT_SELECT, UI_HINT_OPEN, UI_HINT_MOVE, UI_HINT_PAGE,
    UI_HINT_PAUSE, UI_HINT_NEXT, UI_HINT_ANY, UI_HINT_RETRY, UI_HINT_REREAD, UI_HINT_UP, UI_HINT_BACK};
static_assert(sizeof(HINT_DROP_ORDER) == UI_HINT_COUNT, "every hint has its place in the order, so that hintToDrop() finds one in any set");

// The hint of a set that is not empty to leave out first
static UIHintSet hintToDrop(UIHintSet hints)
{
    uint8_t i = 0;
    while ((hints & uiHintBit((UIHint)pgm_read_byte(&HINT_DROP_ORDER[i]))) == 0)
        i++;
    return uiHintBit((UIHint)pgm_read_byte(&HINT_DROP_ORDER[i]));
}

// The hints of a set behind the first `count` of them, in the order of UIHint
static UIHintSet hintsAfter(UIHintSet hints, uint8_t count)
{
    for (; count > 0; count--)
        hints &= (UIHintSet)(hints - 1);
    return hints;
}

// How many lines a set of hints takes in their compact form, as many whole
// hints on a line as hintTexts() writes into `size`; 255 where one of them
// fits on no line
static uint8_t hintLineCount(UIHintSet hints, char *text, uint8_t size)
{
    uint8_t lines = 0;
    while (hints != 0)
    {
        const uint8_t count = hintTexts(hints, true, ' ', text, size);
        if (count == 0)
            return 255;
        hints = hintsAfter(hints, count);
        lines++;
    }
    return lines;
}

// Draw hints in their compact form, in size-1 text in the screen foreground,
// on the line at y of a region of the primary content area of a target
// without a footer: centered in it, or from its left edge. A hint is never
// cut: as many whole hints as the line holds stand on it, and the rest on a
// second line under it, where the area has room for one and no notification
// band covers its rows. Where the lines do not hold them all, hints are left
// out whole, the one that helps least first. With clear the lines of the
// region are cleared first, also where no hint fits. Nothing is drawn where
// the first line would end below the content area, whose last row is above
// areaEnd. The hint line under a message drawn in place of the content and
// FileBrowser's under an empty top folder are drawn here.
void ContentScreen::_drawHintLine(UIHintSet hints, uint16_t x, uint16_t y, uint16_t width, uint16_t areaEnd, bool centered, bool clear)
{
    // Rows of a panel, far from the end of 16 bits
    if ((uint16_t)(y + UI_CHAR_HEIGHT) > areaEnd)
        return;

    // A notification takes the bottom rows of the content area of a target
    // without a footer, which the second line can fall on
    const uint16_t secondY = (uint16_t)(y + UI_CHAR_HEIGHT + 2);
    const uint16_t secondEnd = (uint16_t)(secondY + UI_CHAR_HEIGHT);
    const bool hasSecondLine = (uint16_t)(secondEnd + (_notificationActive ? SMALL_OVERLAY_HEIGHT : 0)) <= areaEnd;

    Adafruit_GFX &gfx = M1Shield.getGFX();
    if (clear)
    {
        gfx.fillRect(x, y, width, (uint16_t)((hasSecondLine ? secondEnd : y + UI_CHAR_HEIGHT) - y), M1Shield.convertColor(UI_COLOR_SCREEN_BG));
    }

    // hintTexts() asks room for the full text of a hint, one character more
    // than its compact form, and for a terminator: a line of `columns`
    // characters takes a size of columns + 2
    uint16_t columns = width / UI_CHAR_WIDTH;
    if (columns > UI_HINT_ROW_SIZE - 2)
        columns = UI_HINT_ROW_SIZE - 2;
    const uint8_t size = (uint8_t)(columns + 2);

    char text[UI_HINT_ROW_SIZE];
    while (hintLineCount(hints, text, size) > (hasSecondLine ? 2 : 1))
        hints &= (UIHintSet)~hintToDrop(hints);

    if (hints == 0)
        return;

    gfx.setTextColor(M1Shield.convertColor(UI_COLOR_SCREEN_FG));
    gfx.setTextSize(1);
    for (uint16_t lineY = y; hints != 0; lineY = secondY)
    {
        const uint8_t count = hintTexts(hints, true, ' ', text, size);
        _drawTruncatedText(text, x, lineY, width, UI_CHAR_WIDTH, centered);
        hints = hintsAfter(hints, count);
    }
}

// Text size of a message drawn in place of the content, and so of the line
// the hints of an error go under
uint8_t ContentScreen::_getMessageTextSize() const
{
    return isSmallDisplay() ? 1 : 2;
}

// Fill the primary content area of the display being drawn with a color,
// given as raw RGB565 and converted for that display
void ContentScreen::_fillContentArea(uint16_t rawColor)
{
    M1Shield.getGFX().fillRect(_getContentLeft(), _getContentTop(), _getContentWidth(), _getContentHeight(), M1Shield.convertColor(rawColor));
}

// The color text is drawn in on a background, both raw RGB565, on the display
// being drawn. A 1-bit panel lights a pixel for a color or not, so a color
// that comes out as the background does would leave the text unseen: there
// the text is black or white, whichever reads on the background.
uint16_t ContentScreen::_visibleTextColor(uint16_t color, uint16_t background)
{
    if (M1Shield.isMonochrome() && M1Shield.convertColor(color) == M1Shield.convertColor(background))
    {
        return rgb565TextColorOn(background, true);
    }
    return color;
}

// Draw a message in place of the primary content
//
// The area is cleared and the text stands in its middle, on one line that is
// cut to the width of the area: in size 2, and in size 1 on a small display.
// An error state is shown this way, and so is what a screen draws from
// _drawContent() while it has no content: every screen then says it in the
// same place. Without a text the area is cleared and stays empty.
void ContentScreen::_drawContentMessage(const char *message)
{
    _drawMessage(message, false);
}

// The same for a text in flash, drawn from where it lies without a copy
void ContentScreen::_drawContentMessage(const __FlashStringHelper *message)
{
    _drawMessage((const char *)message, true);
}

// The same without a text: the area is cleared and stays empty
void ContentScreen::_drawContentMessage(decltype(nullptr))
{
    _drawMessage(nullptr, false);
}

// Title the screen with the name of the file a path names, "LEVEL2.ROM" for
// "/ROMS/LEVEL2.ROM", or with the fallback for a path that names no file. A
// title the sketch sets later replaces it.
void ContentScreen::_setTitleFromPath(const char *path, const __FlashStringHelper *fallback)
{
    const char *name = pathBaseName(path);
    if (name[0] != '\0')
    {
        setTitle(name);
    }
    else
    {
        setTitleF(fallback);
    }
}

// Draw a message in place of the primary content, from RAM or from flash
void ContentScreen::_drawMessage(const char *message, bool inFlash)
{
    uint16_t primaryLeft = _getContentLeft();
    uint16_t primaryTop = _getContentTop();
    uint16_t primaryWidth = _getContentWidth();
    uint16_t primaryHeight = _getContentHeight();

    Adafruit_GFX &gfx = M1Shield.getGFX();
    uint8_t textSize = _getMessageTextSize();
    uint8_t charWidth = uiCharWidth(textSize);

    _fillContentArea(UI_COLOR_SCREEN_BG);
    gfx.setTextColor(M1Shield.convertColor(UI_COLOR_SCREEN_FG));
    gfx.setTextSize(textSize);

    // Centered in the area as the dialogs center their text in their band
    _drawFittedText(message, inFlash, primaryLeft, overlayTextY(primaryTop, primaryHeight, uiCharHeight(textSize)),
                    primaryWidth, charWidth, true);
}

// Draw the secondary content area and the borders of both content areas
void ContentScreen::_drawContentFrame()
{
    // Get content area dimensions
    uint16_t primaryLeft = _getContentLeft();
    uint16_t primaryTop = _getContentTop();
    uint16_t primaryWidth = _getContentWidth();
    uint16_t primaryHeight = _getContentHeight();

    // Get secondary content area dimensions
    uint16_t secondaryLeft = _getSecondaryContentLeft();
    uint16_t secondaryTop = _getSecondaryContentTop();
    uint16_t secondaryWidth = _getSecondaryContentWidth();
    uint16_t secondaryHeight = _getSecondaryContentHeight();

    // Draw secondary content if it has non-zero size
    if (secondaryWidth > 0 && secondaryHeight > 0)
    {
        _drawSecondaryContent();
    }

    // Add decorative borders if not a small display
    if (!isSmallDisplay())
    {
        Adafruit_GFX &gfx = M1Shield.getGFX();
        uint16_t borderColor = M1Shield.convertColor(UI_COLOR_SCREEN_FG);

        // Draw border around primary content area
        gfx.drawRect(primaryLeft - 1, primaryTop - 1, primaryWidth + 2, primaryHeight + 2, borderColor);

        // Draw border around secondary content area if visible
        if (secondaryHeight > 0)
        {
            gfx.drawRect(secondaryLeft - 1, secondaryTop - 1, secondaryWidth + 2, secondaryHeight + 2, borderColor);
        }
    }
}

// Main loop for content screen
void ContentScreen::loop()
{
    // Base ContentScreen loop handles notification timeout management
    // Derived classes can override this but should call ContentScreen::loop() first
    _expireNotification();

    // A push of the stick ends at the center
    if (_stickPush != 0 && M1Shield.isJoystickCentered())
    {
        _stickPush = 0;
    }
}

// End a notification whose time is up and put back what it covered
//
// It looks at most every 200 ms. loop() calls it, and so does a screen that
// waits in a loop of its own, as a console does while a page waits to be
// turned, so that a notification also ends on time there.
void ContentScreen::_expireNotification()
{
    if (_notificationActive)
    {
        // Check notification timeout more frequently when active
        unsigned long currentTime = millis();

        if (currentTime - _notificationCheckTime >= 200) // Check every 200ms
        {
            _notificationCheckTime = currentTime;

            // Check if notification should expire
            if (currentTime - _notificationStartTime >= _notificationDuration)
            {
                // Notification has expired - clear it and put back what it covered
                _clearNotification();
                _restoreOverlayBand();
            }
        }
    }
}

// Get the top position of the header
uint16_t ContentScreen::_getHeaderTop() const
{
    return 0;
}

// Chrome of the display being drawn: the heights of its header, footer and
// progress bar, the text size of its title and the padding between regions
UIChrome ContentScreen::_getChrome() const
{
    return uiChrome(isSmallDisplay(), M1Shield.getScreenHeight());
}

// Get the height of the header
uint16_t ContentScreen::_getHeaderHeight() const
{
    // Lower on a small display, and on a short one
    return _getChrome().headerHeight;
}

// Draw the header
void ContentScreen::_drawHeader()
{
    _drawHeaderParts(false);
}

// Draw the header, or the list position in it alone
//
// The position of a list that does not fit one page stands at the right end
// of the line as "n/N", right-aligned in the room headerSplit() keeps for the
// longest position of the list. The title keeps clear of that room. It has
// the largest text size at which all of it fits there, from the size the
// display has for its title down to 1, and is cut only when it does not fit
// at size 1. Each display decides for its own width. With `positionOnly` the
// room is emptied and the position drawn again, which is all a header needs
// when the selection has moved. The text is formatted on the stack.
void ContentScreen::_drawHeaderParts(bool positionOnly)
{
    if (!isActive())
        return;

    uint16_t screenWidth = M1Shield.getScreenWidth();
    uint16_t top = _getHeaderTop();
    const UIChrome chrome = _getChrome();
    uint16_t height = chrome.headerHeight;

    const bool isSmall = isSmallDisplay();
    const uint8_t positionSize = isSmall ? 1 : HEADER_POSITION_SIZE;
    const ListPosition position = _getHeaderListPosition();
    const uint16_t lineWidth = saturatingSubtract(screenWidth, 2 * HEADER_MARGIN);

    // The title, or what a subclass shows in its place, which it is given a
    // buffer for that holds no more than this header has room for at text
    // size 1 beside the position: the room a text too long for every size is
    // cut to
    char built[HEADER_TEXT_SIZE];
    const HeaderSplit narrowest = headerSplit(lineWidth, 256, UI_CHAR_WIDTH, position.count, position.perPage, uiCharWidth(positionSize));
    const uint16_t room = narrowest.titleWidth / UI_CHAR_WIDTH;
    const char *title = _getHeaderText(built, (room < HEADER_TEXT_SIZE) ? (uint8_t)(room + 1) : HEADER_TEXT_SIZE);
    const uint16_t titleLength = (title != nullptr) ? strlen(title) : 0;
    const uint8_t titleSize = headerTextSize(lineWidth, titleLength, UI_CHAR_WIDTH, chrome.headerTextSize, position.count, position.perPage, uiCharWidth(positionSize));
    const HeaderSplit split = headerSplit(lineWidth, titleLength, uiCharWidth(titleSize), position.count, position.perPage, uiCharWidth(positionSize));

    Adafruit_GFX &gfx = M1Shield.getGFX();

    // On a 1-bit panel the lit header leaves its last row dark, so that it
    // does not run into a lit selected row below it; the text stays where it
    // is, clear of that row
    const uint16_t fillHeight = M1Shield.isMonochrome() ? saturatingSubtract(height, 1) : height;

    if (!positionOnly)
    {
        // Draw header background and centered title
        gfx.fillRect(0, top, screenWidth, fillHeight, M1Shield.convertColor(UI_COLOR_HEADER_BG));

        // Check whether title is set
        if (title != nullptr && title[0] != '\0')
        {
            gfx.setTextColor(M1Shield.convertColor(UI_COLOR_HEADER_FG));
            gfx.setTextSize(titleSize);

            // Center vertically at its size: 1 pixel from the top of the
            // 10-pixel header; 5, 9 or 13 from the top of the 34-pixel one at
            // size 3, 2 or 1; 2 or 6 from the top of the 20-pixel one of a
            // short display at size 2 or 1
            _drawCenteredText(title, HEADER_MARGIN, top + centeredOffset(height, uiCharHeight(titleSize)), split.titleWidth, uiCharWidth(titleSize));
        }
    }

    if (split.positionWidth != 0)
    {
        // The room ends where the header line ends
        const uint16_t right = screenWidth - HEADER_MARGIN;
        if (positionOnly)
        {
            gfx.fillRect(right - split.positionWidth, top, split.positionWidth, fillHeight, M1Shield.convertColor(UI_COLOR_HEADER_BG));
        }

        char text[LIST_POSITION_SIZE];
        const uint8_t length = formatListPosition(position.index, position.count, position.perPage, text);

        // Center vertically: 1 pixel from the top of the 10-pixel header, 9
        // from the top of the 34-pixel one, (34 - 16) / 2, and 2 from the top
        // of the 20-pixel one
        gfx.setTextColor(M1Shield.convertColor(UI_COLOR_HEADER_FG));
        gfx.setTextSize(positionSize);
        gfx.setCursor(right - length * uiCharWidth(positionSize), top + centeredOffset(height, uiCharHeight(positionSize)));
        gfx.print(text);
    }
}

// Where the selection stands in a list (default: the screen has no list)
ListPosition ContentScreen::_getListPosition() const
{
    return {0, 0, 0};
}

// The list position the header shows on the display being drawn
//
// An error takes the place of the content, and with it of the list: there is
// no position to show while it stands.
ListPosition ContentScreen::_getHeaderListPosition() const
{
    ListPosition position = _getListPosition();
    if (_errorMessage != nullptr)
    {
        position.index = 0;
        position.count = 0;
    }
    return position;
}

// Text the header shows
//
// The title. A subclass with something else to show there builds it in the
// buffer and returns the buffer. It is asked each time a header is drawn, for
// the target that is being drawn, and the buffer is as large as the text that
// fits the header of that target at text size 1, so that a subclass can
// choose which part of a longer text stays. The header then shows what it is
// given at the largest size at which all of it fits. A text that is longer
// than the header at size 1 is cut at its end, as a title is.
const char *ContentScreen::_getHeaderText(char *buffer, uint8_t size) const
{
    (void)buffer;
    (void)size;
    return getTitle();
}

// Have the next _refreshContent() draw the whole header again
//
// For a screen whose _getHeaderText() gives another text than the header
// shows, as a browser does that has moved to another folder. Nothing is drawn
// here: the header follows with the content, in one pass and one push, with
// its text and the list position laid out together for what the list then is.
void ContentScreen::_invalidateHeader()
{
    _isHeaderInvalid = true;
}

// Get the top position of the content area
uint16_t ContentScreen::_getContentTop() const
{
    const UIChrome chrome = _getChrome();
    return chrome.headerHeight + chrome.padding;
}

// Get the left position of the content area
uint16_t ContentScreen::_getContentLeft() const
{
    return 1;
}

// Get the height of the content area
uint16_t ContentScreen::_getContentHeight() const
{
    // The chrome is read once; the footer and the secondary area are asked
    // for, as a subclass can give them another height
    const UIChrome chrome = _getChrome();
    const uint8_t padding = chrome.padding;
    uint16_t secondaryContentHeight = _getSecondaryContentHeight();
    return M1Shield.getScreenHeight() - chrome.headerHeight - padding - _getFooterHeight() - padding - chrome.progressBarHeight - padding - (secondaryContentHeight > 0 ? secondaryContentHeight + padding : 0);
}

// Get the width of the content area
uint16_t ContentScreen::_getContentWidth() const
{
    return M1Shield.getScreenWidth() - 2;
}

// Get the top position of the secondary content area
uint16_t ContentScreen::_getSecondaryContentTop() const
{
    // Below the primary area and the padding that _getContentHeight() set
    // aside between the two, which holds the borders of both
    return _getContentTop() + _getContentHeight() + _getPadding();
}

// Get the left position of the secondary content area
uint16_t ContentScreen::_getSecondaryContentLeft() const
{
    return 1;
}

// Get the height of the secondary content area, which a subclass overrides to have one
uint16_t ContentScreen::_getSecondaryContentHeight() const
{
    return 0; // Default: not visible
}

// Get the width of the secondary content area
uint16_t ContentScreen::_getSecondaryContentWidth() const
{
    return M1Shield.getScreenWidth() - 2;
}

// Get the Y position of the footer
uint16_t ContentScreen::_getFooterTop() const
{
    uint16_t screenHeight = M1Shield.getScreenHeight();
    uint8_t padding = _getPadding();
    uint16_t bottom = screenHeight - _getProgressBarHeight() - padding;
    return bottom - _getFooterHeight();
}

// Get the height of the footer
uint16_t ContentScreen::_getFooterHeight() const
{
    // A small display has no footer
    return _getChrome().footerHeight;
}

// Draw the footer
void ContentScreen::_drawFooter()
{
    _drawFooterHints(0);
}

// Draw the footer with the button labels or, in their place, control hints
//
// A sketch that set or cleared the button labels has the footer to itself.
// Otherwise the footer shows the hints given, in the order of UIHint and as
// many as a footer holds: in full on a display that has the width for them,
// compact on a narrower one.
void ContentScreen::_drawFooterHints(UIHintSet hints)
{
    const bool isChanged = (hints != _footerHints);
    _footerHints = hints;

    if (!isActive())
        return;

    // On a target without a footer the hints stand under the message of an
    // error state. The content draws them with the hints last given here, so
    // they are drawn again when these are others.
    if (_getFooterHeight() == 0)
    {
        if (isChanged && _errorMessage != nullptr)
        {
            _drawMessageHints(hints, true);
        }
        return;
    }

    uint16_t screenWidth = M1Shield.getScreenWidth();
    uint16_t top = _getFooterTop();

    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Draw footer background
    gfx.fillRect(0, top, screenWidth, _getFooterHeight(), M1Shield.convertColor(UI_COLOR_FOOTER_BG));

    // The labels of the sketch, or the hints as labels: their texts one
    // behind the other in a buffer
    const char *const *labels = _buttonItems;
    uint8_t labelCount = _buttonItemCount;
    char hintText[UI_HINT_ROW_SIZE];
    const char *hintLabels[UI_HINT_ROW_COUNT];

    if (!_hasOwnButtonItems)
    {
        labelCount = hintTexts(hints, screenWidth < UI_HINT_FULL_WIDTH, '\0', hintText, sizeof(hintText));
        if (labelCount > UI_HINT_ROW_COUNT)
        {
            labelCount = UI_HINT_ROW_COUNT;
        }

        const char *label = hintText;
        for (uint8_t i = 0; i < labelCount; i++)
        {
            hintLabels[i] = label;
            label += strlen(label) + 1;
        }
        labels = hintLabels;
    }

    // Render the labels if there are any; a count above 0 comes only with
    // the labels it counts
    if (labelCount > 0)
    {
        gfx.setTextColor(M1Shield.convertColor(UI_COLOR_FOOTER_FG));
        gfx.setTextSize(1);

        // Calculate vertical center position for text in footer
        uint16_t textY = top + (_getFooterHeight() - UI_CHAR_HEIGHT) / 2; // Height of size-1 text

        // Distribute buttons evenly across footer width. Labels that would
        // run into each other or off the panel that way share the width in
        // equal slots, and one that is wider than its slot is cut to it;
        // labels that would stand less than half a character apart take
        // equal slots too, where each fits its slot whole.
        for (uint8_t i = 0; i < labelCount; i++)
        {
            // Check if button is allocated and not empty
            if (labels[i] != nullptr && labels[i][0] != '\0')
            {
                LabelSlot slot = footerLabelSlot(labels, labelCount, i, screenWidth, UI_CHAR_WIDTH);
                _drawCenteredText(labels[i], slot.x, textY, slot.width, UI_CHAR_WIDTH);
            }
        }
    }
}

// Draw the footer again unless these are the hints it was last drawn for
//
// For a screen whose hints follow its state: it calls this where the state
// may have changed without the screen being drawn. A footer that shows the
// labels of the sketch is left alone, and so is one that a notification
// covers: nothing is drawn there and nothing pushed, and the footer follows
// when the notification goes. On a target without a footer, the line of
// hints under the message of an error state is drawn again where the hints
// the screen shows differ from those it was drawn with: _drawFooter() asks
// _drawFooterHints() for that, with the hints of the line. That is so also
// while the sketch's labels are set or a notification shows, as
// _drawFooterHints() does on such a target.
void ContentScreen::_syncFooterHints(UIHintSet hints)
{
    if (hints == _footerHints)
    {
        return;
    }

    const UIHintSet shownHints = _footerHints;
    _footerHints = hints;
    if (!isActive())
    {
        return;
    }

    const bool footerFollows = !_hasOwnButtonItems && !_notificationActive;
    if (!footerFollows && _errorMessage == nullptr)
    {
        return;
    }

    const bool ownPass = !M1Shield.getRenderManager().inRenderPass();

    M1Shield.renderAll([this, shownHints, ownPass, footerFollows]
                       {
                           if (_getFooterHeight() == 0)
                           {
                               if (_errorMessage == nullptr)
                               {
                                   return;
                               }
                               _footerHints = shownHints;
                           }
                           else if (!footerFollows)
                           {
                               return;
                           }

                           _drawFooter();
                           if (ownPass)
                           {
                               M1Shield.display();
                           }
                       });
}

// Get number of button items (for derived classes)
uint8_t ContentScreen::_getButtonItemCount() const
{
    return _buttonItemCount;
}

// Get button item text by index (for derived classes)
const char *ContentScreen::_getButtonItem(uint8_t index) const
{
    // A count above 0 comes only with the array it counts
    return (index < _buttonItemCount) ? _buttonItems[index] : nullptr;
}

// Get the Y position of the progress bar
uint16_t ContentScreen::_getProgressBarTop() const
{
    uint16_t screenHeight = M1Shield.getScreenHeight();
    return screenHeight - _getProgressBarHeight();
}

// Get the height of the progress bar
uint16_t ContentScreen::_getProgressBarHeight() const
{
    // Thinner on a small display
    return _getChrome().progressBarHeight;
}

// Get the padding between content regions
uint8_t ContentScreen::_getPadding() const
{
    // None on a small display, to maximize the content area
    return _getChrome().padding;
}

// Draw the progress bar
void ContentScreen::_drawProgressBar()
{
    if (!isActive())
        return;

    uint16_t screenWidth = M1Shield.getScreenWidth();
    uint16_t top = _getProgressBarTop();

    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Calculate filled width based on progress percentage, in 32 bits: the
    // product passes 16 bits on a panel wider than 655 pixels
    uint16_t progressWidth = progressBarWidth(screenWidth, _progressValue);

    // Draw filled (progress) portion in yellow, or in white on a small display
    uint16_t height = _getProgressBarHeight();

    bool isSmall = isSmallDisplay();
    if (isSmall)
    {
        // Make it even smaller, but add a gap to content
        height--;
        top++;
    }

    if (progressWidth > 0)
    {
        gfx.fillRect(0, top, progressWidth, height, M1Shield.convertColor(isSmall ? UI_COLOR_PROGRESS_SMALL_FG : UI_COLOR_PROGRESS_FG));
    }

    // Draw remaining (empty) portion in black
    if (progressWidth < screenWidth)
    {
        gfx.fillRect(progressWidth, top, screenWidth - progressWidth, height, M1Shield.convertColor(UI_COLOR_PROGRESS_BG));
    }
}

// Set button items from an array of String objects
void ContentScreen::setButtonItems(const String *buttonItems, uint8_t buttonItemCount)
{
    if (buttonItems == nullptr || buttonItemCount == 0)
    {
        clearButtonItems();
        return;
    }

    // Delegate to the const char* form, as the project's string-API rule
    // requires, so the copying and failure handling live in one place.
    const char **items = (const char **)malloc(buttonItemCount * sizeof(const char *));
    if (items == nullptr)
    {
        clearButtonItems();
        _logAllocFailure((const __FlashStringHelper *)NO_LABEL_LIST);
        return;
    }

    // A String without text leaves its label empty, as nullptr does, and the
    // call says so once
    bool withoutText = false;
    for (uint8_t i = 0; i < buttonItemCount; i++)
    {
        items[i] = buttonItems[i].c_str();
        withoutText = withoutText || items[i] == nullptr;
    }
    if (withoutText && ILogger::isSet(getLogger()))
    {
        _logAllocFailure(F("ContentScreen[%s]: setButtonItems(): a String argument has no text, as when it found no memory"));
    }

    setButtonItems(items, buttonItemCount);
    free(items);
}

// Sets the button items (FlashString version)
void ContentScreen::setButtonItemsF(const __FlashStringHelper *const *buttonItems, uint8_t buttonItemCount)
{
    _storeButtonItems(buttonItems, buttonItemCount, true);
}

// Sets the button items
void ContentScreen::setButtonItems(const char *const *buttonItems, uint8_t buttonItemCount)
{
    _storeButtonItems(buttonItems, buttonItemCount, false);
}

// The same for nullptr: no array, so the footer has no labels
void ContentScreen::setButtonItems(decltype(nullptr), uint8_t buttonItemCount)
{
    _storeButtonItems(nullptr, buttonItemCount, false);
}

// Replace the button labels with copies of the strings of an array, which
// holds const char *, or const __FlashStringHelper * when inFlash is set
void ContentScreen::_storeButtonItems(const void *buttonItems, uint8_t buttonItemCount, bool inFlash)
{
    // The new labels are copied before the current ones are freed: they may
    // point into them, as the results of _getButtonItem() do
    char **items = nullptr;
    uint8_t itemCount = 0;

    // Allocate and copy new button labels if provided
    if (buttonItems != nullptr && buttonItemCount > 0)
    {
        // Allocate array of string pointers
        items = (char **)malloc(buttonItemCount * sizeof(char *));
        if (items != nullptr)
        {
            itemCount = buttonItemCount;

            // Allocate and copy each button label, a flash string straight
            // from flash into the block that keeps it. An entry that is null
            // or empty, or whose copy cannot be allocated, leaves its
            // position without a label. The copies that fail are logged in
            // one line.
            uint8_t failed = 0;
            for (uint8_t i = 0; i < buttonItemCount; i++)
            {
                if (!copyStringAt(buttonItems, i, inFlash, false, items[i]))
                {
                    failed++;
                }
            }
            if (failed > 0)
            {
                _logAllocFailure(F("ContentScreen[%s]: setButtonItems(): cannot allocate %d of the labels; those stay empty"), failed);
            }
        }
        else
        {
            _logAllocFailure((const __FlashStringHelper *)NO_LABEL_LIST);
        }
    }

    _freeButtonItems();
    _buttonItems = items;
    _buttonItemCount = itemCount;
    _hasOwnButtonItems = true;

    // Update footer immediately if screen is active
    _refreshFooter();
}

// Clear button items
void ContentScreen::clearButtonItems()
{
    _freeButtonItems();
    _hasOwnButtonItems = true; // An empty footer is what the sketch asked for

    // Update footer immediately if screen is active
    _refreshFooter();
}

// Hand the footer back to the hints of the screen, which it shows from then
// on as it did before labels were set or cleared
void ContentScreen::restoreFooterHints()
{
    _freeButtonItems();
    _hasOwnButtonItems = false;

    // Update footer immediately if screen is active
    _refreshFooter();
}

// Free the button labels without redrawing
void ContentScreen::_freeButtonItems()
{
    freeStringList(_buttonItems, _buttonItemCount);
    _buttonItems = nullptr;
    _buttonItemCount = 0;
}

// Draw on every enabled render target and push each one
//
// Called inside a render pass, the callable draws on the target of that pass
// and nothing is pushed: the frame is whole only when the pass that is running
// has drawn the rest of it, and that pass pushes it then. A push from here
// would put a half-drawn frame on a buffered display.
//
// The callable resolves getGFX() and every dimension itself, as they differ
// from target to target.
template <typename DrawFn>
void ContentScreen::_drawOnEveryTarget(DrawFn draw)
{
    const bool ownPass = !M1Shield.getRenderManager().inRenderPass();

    M1Shield.renderAll([&draw, ownPass]
                       {
                           draw();
                           if (ownPass)
                           {
                               M1Shield.display();
                           }
                       });
}

// Set progress value (0-100)
void ContentScreen::setProgressValue(int value)
{
    // Clamp value to valid range (0-100)
    if (value > 100)
        value = 100;
    if (value < 0)
        value = 0;

    _progressValue = value;

    // Update progress bar immediately if screen is active
    if (isActive())
    {
        _drawOnEveryTarget([this]
                           {
                               Adafruit_GFX &gfx = M1Shield.getGFX();
                               gfx.startWrite();
                               _drawProgressBar();
                               gfx.endWrite();
                           });
    }
}

// Get current progress value (0-100)
uint8_t ContentScreen::getProgressValue() const
{
    return _progressValue;
}

// Efficient function to clear main area
//
// On a target without a footer an active notification sits on the bottom of
// the content area, so it is drawn again on top, as _refreshContent() does.
void ContentScreen::clearContentArea()
{
    if (!isActive())
        return;

    _drawOnEveryTarget([this]
                       {
                           // Geometry differs per target, so the area is
                           // resolved inside the pass
                           Adafruit_GFX &gfx = M1Shield.getGFX();
                           gfx.startWrite();
                           _fillContentArea(UI_COLOR_SCREEN_BG);
                           if (_notificationActive && _getFooterHeight() == 0)
                           {
                               _drawNotification();
                           }
                           gfx.endWrite();
                       });
}

// Efficient function to clear secondary content area
void ContentScreen::clearSecondaryContentArea()
{
    if (!isActive())
        return;

    _drawOnEveryTarget([this]
                       {
                           // Geometry differs per target, so resolve it inside the pass
                           uint16_t x = _getSecondaryContentLeft();
                           uint16_t y = _getSecondaryContentTop();
                           uint16_t width = _getSecondaryContentWidth();
                           uint16_t height = _getSecondaryContentHeight();

                           // Only clear if secondary content area has non-zero size
                           if (width > 0 && height > 0)
                           {
                               Adafruit_GFX &gfx = M1Shield.getGFX();
                               gfx.startWrite();
                               gfx.fillRect(x, y, width, height, M1Shield.convertColor(UI_COLOR_SCREEN_BG));
                               gfx.endWrite();
                           }
                       });
}

// Draw text
void ContentScreen::drawText(uint16_t x, uint16_t y, const char *text, uint16_t color, uint8_t size)
{
    _drawAreaText(false, x, y, text, false, color, size);
}

// Draw text using String
void ContentScreen::drawText(uint16_t x, uint16_t y, String text, uint16_t color, uint8_t size)
{
    drawText(x, y, text.c_str(), color, size);
}

// Draw text from program memory
void ContentScreen::drawTextF(uint16_t x, uint16_t y, const __FlashStringHelper *text, uint16_t color, uint8_t size)
{
    _drawAreaText(false, x, y, (const char *)text, true, color, size);
}

// Draw text in the secondary content area
void ContentScreen::drawSecondaryText(uint16_t x, uint16_t y, const char *text, uint16_t color, uint8_t size)
{
    _drawAreaText(true, x, y, text, false, color, size);
}

// Draw text in the secondary content area using String
void ContentScreen::drawSecondaryText(uint16_t x, uint16_t y, String text, uint16_t color, uint8_t size)
{
    drawSecondaryText(x, y, text.c_str(), color, size);
}

// Draw text in the secondary content area from program memory
void ContentScreen::drawSecondaryTextF(uint16_t x, uint16_t y, const __FlashStringHelper *text, uint16_t color, uint8_t size)
{
    _drawAreaText(true, x, y, (const char *)text, true, color, size);
}

// Draw a text in RAM or, with inFlash, in flash at a position in the primary
// content area or, with secondary, the secondary one. No text and an empty
// text draw nothing and leave the display being drawn as it was. Inlined into
// each of the four forms, where both flags are constants: a sketch that draws
// only from RAM then holds no call that prints from flash.
__attribute__((always_inline)) inline void ContentScreen::_drawAreaText(bool secondary, uint16_t x, uint16_t y, const char *text, bool inFlash, uint16_t color, uint8_t size)
{
    if (text == nullptr || (inFlash ? pgm_read_byte(text) : (uint8_t)text[0]) == '\0')
    {
        return; // Nothing to draw
    }

    if (_beginText(secondary, x, y, color, size))
    {
        Adafruit_GFX &gfx = M1Shield.getGFX();
        if (inFlash)
        {
            // The display reads the text from flash as it draws it
            gfx.print((const __FlashStringHelper *)text);
        }
        else
        {
            gfx.print(text);
        }
    }
}

// Set the display being drawn up for text in the primary or the secondary
// content area
bool ContentScreen::_beginText(bool secondary, uint16_t x, uint16_t y, uint16_t color, uint8_t size)
{
    if (!isActive())
        return false;

    // Convert relative coordinates to absolute screen coordinates. Text that
    // starts outside the area is skipped, and so is all text on a screen or a
    // display whose area has no size. The position is compared with the size
    // of the area before its corner is added, so that a position left of it
    // or above it, which wraps around in 16 bits, is not taken for one inside.
    const bool inside = secondary ? areaTextPosition(_getSecondaryContentLeft(), _getSecondaryContentTop(),
                                                     _getSecondaryContentWidth(), _getSecondaryContentHeight(), x, y)
                                  : areaTextPosition(_getContentLeft(), _getContentTop(), _getContentWidth(), _getContentHeight(), x, y);
    if (!inside)
    {
        return false;
    }

    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Set text properties and place the cursor
    gfx.setTextColor(M1Shield.convertColor(color));
    gfx.setTextSize(size);
    gfx.setCursor(x, y);
    return true;
}

// =====================================================================================
// Notification System Implementation
// =====================================================================================

// Display a temporary notification message
void ContentScreen::notify(const char *text, unsigned long durationMs, uint16_t backgroundColor)
{
    _notify(text, false, durationMs, backgroundColor);
}

// Show a notification of a text in RAM or, with inFlash, in flash
//
// The text is copied, from flash straight into its block, before the
// notification that is showing goes: without the memory for the copy that
// one stays, with its text and its time.
void ContentScreen::_notify(const char *text, bool inFlash, unsigned long durationMs, uint16_t backgroundColor)
{
    if (text == nullptr)
        return;

    char *copy;
    if (!copyText(text, inFlash, true, copy))
    {
        // Behind isSet() here, as the text is chosen at run time: a call of
        // _logAllocFailure() alone, out of line, keeps both texts in a large
        // sketch without a logger
        if (ILogger::isSet(getLogger()))
        {
            _logAllocFailure(inFlash ? F("ContentScreen[%s]: notifyF(): cannot allocate the text; it is not shown")
                                     : F("ContentScreen[%s]: notify(): cannot allocate the text; it is not shown"));
        }
        return;
    }

    // Logged once the text is there to be shown. The library shows "Out of
    // memory" right after an allocation failed: that line is logged only
    // while the stack has room for it, and is not counted when it is not.
    if (ILogger::isSet(getLogger()) && (!inFlash || text != reinterpret_cast<const char *>(uiText(UI_TEXT_NO_MEMORY)) || hasAllocFailureLogStack()))
    {
        getLogger()->infoF(F("ContentScreen[%s]: notify(): '%s' for %lu ms"), _logName(), copy, durationMs);
    }

    // Clear any existing notification
    _clearNotification();
    _notificationText = copy;

    // Set notification timing and background color
    _notificationStartTime = millis();
    _notificationDuration = durationMs;
    _notificationBgColor = backgroundColor;
    _notificationActive = true;

    // Trigger immediate redraw to show notification
    if (isActive())
    {
        _drawOnEveryTarget([this]
                           {
                               _drawNotification();
                           });
    }
}

// Show a notification with Strings
void ContentScreen::notify(String text, unsigned long durationMs, uint16_t backgroundColor)
{
    // One without text shows nothing, as nullptr does, and is logged
    if (text.c_str() == nullptr)
    {
        logNoStringText(getLogger(), _logName(), F("notify"));
    }
    notify(text.c_str(), durationMs, backgroundColor);
}

// Show a notification with FlashStrings
void ContentScreen::notifyF(const __FlashStringHelper *text, unsigned long durationMs, uint16_t backgroundColor)
{
    _notify((const char *)text, true, durationMs, backgroundColor);
}

// Check if notification is currently active
bool ContentScreen::isNotificationActive() const
{
    return _notificationActive;
}

// Dismiss the current notification
void ContentScreen::dismissNotification()
{
    if (_notificationActive)
    {
        _clearNotification();

        // Put back what it covered (no need for full screen refresh)
        _restoreOverlayBand();
    }
}

// Redraw just the footer on every enabled render target
//
// A notification is shown in place of the footer. While one is active it is
// the notification that is drawn again, and the footer follows when it goes.
//
// Note the getGFX() call is inside the lambda: it must re-resolve for each
// target. Hoisting it out would draw every target into the primary's canvas,
// and would still compile.
void ContentScreen::_refreshFooter()
{
    if (!isActive())
        return;

    // A target without a footer shows the hints on a line in the content
    // area. It compares them with the set its line shows, the one before this
    // pass, as _syncFooterHints() does: a target drawn before it would
    // otherwise have taken the change for it. The line follows also while a
    // notification shows, which is drawn again over the bottom rows.
    const UIHintSet shownHints = _footerHints;
    _drawOnEveryTarget([this, shownHints]
                       {
                           Adafruit_GFX &gfx = M1Shield.getGFX();
                           gfx.startWrite();
                           const bool hasFooter = (_getFooterHeight() != 0);
                           if (!hasFooter)
                           {
                               _footerHints = shownHints;
                           }
                           if (!hasFooter || !_notificationActive)
                           {
                               _drawFooter();
                           }
                           if (_notificationActive)
                           {
                               _drawNotification();
                           }
                           gfx.endWrite();
                       });
}

// Redraw just the content areas on every enabled render target
//
// Nothing is cleared first: _drawContent() and _drawSecondaryContent() have to
// paint over what they drew before. On a target without a footer an active
// notification sits on the bottom of the content area, so it is drawn again
// on top.
void ContentScreen::_refreshContent()
{
    if (!isActive())
        return;

    // The headers show a list position as of their last draw. Each target is
    // asked what its header needs, because each pages the list for the rows it
    // has: where the position shown is another one it is drawn again, the
    // whole header where the room for it has changed or the text beside it is
    // another one, and nothing where the list fits one page. The targets are
    // compared with what was shown before this pass, so that is kept until
    // the last of them has been drawn.
    ListPosition position = {_shownListIndex, _shownListCount, 0};

    _drawOnEveryTarget([this, &position]
                       {
                           position = _getHeaderListPosition();
                           const HeaderRefresh headerRefresh = headerRefreshOf(_shownListIndex, _shownListCount, position.index, position.count, position.perPage, _isHeaderInvalid);
                           if (headerRefresh != HEADER_REFRESH_NONE)
                           {
                               _drawHeaderParts(headerRefresh == HEADER_REFRESH_POSITION);
                           }

                           _drawMainContent();
                           if (_notificationActive && _getFooterHeight() == 0)
                           {
                               _drawNotification();
                           }
                       });

    // Inside a render pass this was one target of several, and the others
    // are still to be compared
    if (!M1Shield.getRenderManager().inRenderPass())
    {
        _shownListIndex = position.index;
        _shownListCount = position.count;
        _isHeaderInvalid = false;
    }
}

// Put back what an overlay band covered, on every enabled render target
//
// On a target with a footer that is the footer. A target without one lent the
// band the bottom of its content area: there the band is cleared, because a
// screen need not fill its whole area, and the content drawn again over it.
// A notification that is showing keeps the band: it is drawn again in place
// of the footer, and on top of the content of a target without one.
void ContentScreen::_restoreOverlayBand()
{
    if (!isActive())
        return;

    _drawOnEveryTarget([this]
                       {
                           _restoreOverlayRows(_getOverlayTop());
                       });
}

// Put back what the band of a dialog covered, on every enabled render target,
// where it is laid out again as it was to be drawn
void ContentScreen::_restoreDialogBand(const char *text, const char *leftText, const char *rightText, bool isAlert)
{
    // alert() and confirm() call it on the screen they found active, which
    // nothing can close while they wait
    _drawOnEveryTarget([this, text, leftText, rightText, isAlert]
                       {
                           _restoreOverlayRows(_getDialogBand(text, leftText, rightText, isAlert).top);
                       });
}

// Put back what a band covered on the target being drawn: the rows from `top`
// down to where the overlay band ends
//
// The rows above the footer, which are all of them on a target without one,
// are cleared, because a screen need not fill its whole area, and drawn
// again: the primary content by _restoreOverlayContent(), then the secondary
// content and the borders. The footer follows where there is one, or the
// notification that is showing in its place: that one stays until it expires
// or is dismissed, whatever else gives the band back.
void ContentScreen::_restoreOverlayRows(uint16_t top)
{
    Adafruit_GFX &gfx = M1Shield.getGFX();
    const bool hasFooter = (_getFooterHeight() > 0);
    const uint16_t contentEnd = hasFooter ? _getFooterTop() : (uint16_t)(_getOverlayTop() + _getOverlayHeight());

    if (top < contentEnd)
    {
        const uint16_t height = (uint16_t)(contentEnd - top);

        gfx.fillRect(0, top, M1Shield.getScreenWidth(), height, M1Shield.convertColor(UI_COLOR_SCREEN_BG));
        _restoreOverlayContent(top, height);
        _drawContentFrame();
    }

    if (_notificationActive)
    {
        _drawNotification();
    }
    else if (hasFooter)
    {
        gfx.startWrite();
        _drawFooter();
        gfx.endWrite();
    }
}

// Draw again what an overlay band covered of the primary content area
//
// Runs in a render pass, after the `height` rows of the target from `top` down
// have been cleared: the rows the band took above the footer. A screen that
// cannot draw its content a second time overrides this and repaints those
// rows alone.
void ContentScreen::_restoreOverlayContent(uint16_t top, uint16_t height)
{
    (void)top;
    (void)height;

    _drawPrimaryContent();
}

// Poll buttons and say which of them were pressed
//
// `buttons` names them by their bits of ActionTaken, and the bits of those
// that report a press are returned. Polling a button takes its press, which
// M1Shield.loop() then does not send to the screen. A button that is not
// named is not read: a tap of it that ends before M1Shield.loop() runs again
// is lost, and one still held then is reported as a new press. A press is
// reported once however long the button is held, so one that is held when a
// wait begins does not answer it.
uint16_t ContentScreen::_pollButtons(uint16_t buttons)
{
    uint16_t pressed = 0;

    if ((buttons & BUTTON_MENU) && M1Shield.wasMenuPressed())
        pressed |= BUTTON_MENU;
    if ((buttons & BUTTON_SELECT) && M1Shield.wasSelectPressed())
        pressed |= BUTTON_SELECT;
    if ((buttons & BUTTON_LEFT) && M1Shield.wasLeftPressed())
        pressed |= BUTTON_LEFT;
    if ((buttons & BUTTON_RIGHT) && M1Shield.wasRightPressed())
        pressed |= BUTTON_RIGHT;
    if ((buttons & BUTTON_UP) && M1Shield.wasUpPressed())
        pressed |= BUTTON_UP;
    if ((buttons & BUTTON_DOWN) && M1Shield.wasDownPressed())
        pressed |= BUTTON_DOWN;
    if ((buttons & BUTTON_JOYSTICK) && M1Shield.wasJoystickPressed())
        pressed |= BUTTON_JOYSTICK;

    return pressed;
}

// Poll the stick once and say on which side of the center a direction it has
// newly entered lies
//
// M1Shield reads it as wasJoystickMoved() does, and takes a direction with a
// side: nothing more comes until the stick has been at the center, a
// direction that loop() has sent already gives none, and while the joystick
// is not active the stick is not read. Straight up or down is followed and
// not taken, so that a push that leans from it into the diagonal beside it
// gives that side at the lean. LEFT, UP_LEFT and DOWN_LEFT are JOYSTICK_LEFT,
// the three on the right JOYSTICK_RIGHT; straight up or down, and no
// direction, are 0.
uint16_t ContentScreen::_pollStickSide()
{
    const JoystickDirection moved = M1Shield._wasJoystickMovedAside();
    if (moved == LEFT || moved == UP_LEFT || moved == DOWN_LEFT)
    {
        return JOYSTICK_LEFT;
    }
    if (moved == RIGHT || moved == UP_RIGHT || moved == DOWN_RIGHT)
    {
        return JOYSTICK_RIGHT;
    }
    return 0;
}

// Height of the band the overlays draw into
uint16_t ContentScreen::_getOverlayHeight() const
{
    uint16_t footerHeight = _getFooterHeight();
    if (footerHeight > 0)
    {
        return footerHeight;
    }

    // Small panels give the footer no height at all. The overlays borrow one
    // line from the bottom of the content area there, so that a message still
    // reaches the user.
    uint16_t band = SMALL_OVERLAY_HEIGHT;
    uint16_t contentHeight = _getContentHeight();
    return (band > contentHeight) ? contentHeight : band;
}

// Top of the band the overlays draw into
uint16_t ContentScreen::_getOverlayTop() const
{
    if (_getFooterHeight() > 0)
    {
        return _getFooterTop();
    }

    return _getContentTop() + _getContentHeight() - _getOverlayHeight();
}

// Text size the overlay band can carry
uint8_t ContentScreen::_getOverlayTextSize() const
{
    return isSmallDisplay() ? 1 : 2;
}

// Fill a band across the full width of the active target and select the color
// and size of the text that goes into it
//
// Colors are raw RGB565 and converted here. The rectangle is an argument, not
// read from _getOverlayTop() and _getOverlayHeight(), so a caller can paint a
// band of its own. Nothing is pushed: the caller ends its render pass with
// M1Shield.display().
void ContentScreen::_drawOverlayBand(uint16_t top, uint16_t height, uint16_t backgroundColor,
                                     uint16_t textColor, uint8_t textSize)
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    gfx.fillRect(0, top, M1Shield.getScreenWidth(), height, M1Shield.convertColor(backgroundColor));
    gfx.setTextColor(M1Shield.convertColor(textColor));
    gfx.setTextSize(textSize);
}

// Draw text centered in a region, truncated and then clipped to it
void ContentScreen::_drawCenteredText(const char *text, uint16_t x0, uint16_t y,
                                      uint16_t availableWidth, uint8_t charWidth)
{
    _drawTruncatedText(text, x0, y, availableWidth, charWidth, true);
}

// Draw text truncated to a region
//
// The characters are written from the text itself, so nothing is allocated
// and no text is lost for want of memory. A text that does not fit ends in
// "..."; where only the dots fit, they stand alone.
//
// From the left edge of the region, nothing is drawn where not even the dots
// fit. Centered, the text is also clipped to the region: where the dots do
// not fit, the characters that do are drawn, and nothing is drawn past it.
void ContentScreen::_drawTruncatedText(const char *text, uint16_t x0, uint16_t y, uint16_t availableWidth,
                                       uint8_t charWidth, bool centered)
{
    _drawFittedText(text, false, x0, y, availableWidth, charWidth, centered);
}

// Draw text from flash truncated to a region, as _drawTruncatedText() draws it
// from RAM: measured and written where it lies, so it needs no copy either
void ContentScreen::_drawTruncatedTextF(const __FlashStringHelper *text, uint16_t x0, uint16_t y, uint16_t availableWidth,
                                        uint8_t charWidth, bool centered)
{
    _drawFittedText((const char *)text, true, x0, y, availableWidth, charWidth, centered);
}

// A character of a text that is drawn on one line: a line feed or a carriage
// return as a space, which the driver would otherwise take to the left edge of
// the panel and a line further down, or skip. Every other character, the
// glyphs of the font below 0x20 among them, is drawn as it is.
static uint8_t lineEndAsSpace(uint8_t c)
{
    return (c == '\n' || c == '\r') ? ' ' : c;
}

// Width of what is shown of a text that is cut to fit, as of a label without
// its marker
static uint16_t shownWidth(const TextFit &fit, uint8_t charWidth)
{
    return (uint16_t)((fit.length + fit.dots) * charWidth);
}

// Write the leading characters of a text in RAM or, with inFlash, in flash
// and the dots that follow where it is cut, a line end as a space
static void writeCut(Adafruit_GFX &gfx, const char *text, uint16_t length, uint8_t dots, bool inFlash = false)
{
    while (length-- > 0)
    {
        const uint8_t c = inFlash ? pgm_read_byte(text) : (uint8_t)*text;
        text++;
        gfx.write(lineEndAsSpace(c));
    }
    while (dots-- > 0)
    {
        gfx.write('.');
    }
}

// Draw a text in RAM or, with inFlash, in flash truncated to a region. A line
// end in it is drawn as a space and counts as a character.
void ContentScreen::_drawFittedText(const char *text, bool inFlash, uint16_t x0, uint16_t y, uint16_t availableWidth,
                                    uint8_t charWidth, bool centered)
{
    if (text == nullptr || charWidth == 0)
    {
        return;
    }

    uint16_t maxChars = availableWidth / charWidth;
    if (maxChars == 0)
    {
        return;
    }

    uint16_t textLength = inFlash ? strlen_P(text) : strlen(text);
    TextFit fit = textFit(textLength, availableWidth, charWidth);
    uint16_t xPos = x0;

    if (centered)
    {
        if (fit.dots == 0)
        {
            fit.length = (textLength < maxChars) ? textLength : maxChars;
        }

        uint16_t textWidth = shownWidth(fit, charWidth);
        xPos += (availableWidth > textWidth) ? (availableWidth - textWidth) / 2 : 0;
    }

    Adafruit_GFX &gfx = M1Shield.getGFX();
    gfx.setCursor(xPos, y);
    writeCut(gfx, text, fit.length, fit.dots, inFlash);
}

// Draw the notification
//
// The callers draw it on an active screen and only while a notification is
// active, which notify() makes it only with its text in place.
void ContentScreen::_drawNotification()
{
    uint16_t screenWidth = M1Shield.getScreenWidth();
    uint16_t top = _getOverlayTop();
    uint16_t height = _getOverlayHeight();
    if (height == 0)
        return;

    uint8_t textSize = _getOverlayTextSize();
    uint8_t charWidth = uiCharWidth(textSize);

    // The background is the caller's choice, so the text takes whichever of
    // black and white reads on it on the target being drawn.
    uint16_t textColor = rgb565TextColorOn(_notificationBgColor, M1Shield.isMonochrome());
    _drawOverlayBand(top, height, _notificationBgColor, textColor, textSize);

    // On the line a dialog of one line has in the same band
    _drawCenteredText(_notificationText, 2, overlayTextY(top, height, uiCharHeight(textSize)), screenWidth - 4, charWidth);
}

// Clear the notification
void ContentScreen::_clearNotification()
{
    free(_notificationText);
    _notificationText = nullptr;

    _notificationActive = false;
}

// =====================================================================================
// Alert and Confirmation System Implementation
// =====================================================================================

// Show an alert dialog
void ContentScreen::alert(const char *text)
{
    if (text == nullptr)
        return;

    if (!isActive())
    {
        logNotOpen(getLogger(), _logName(), F("alert"), text, F(""));
        return;
    }

    // Clear any existing notification to prevent conflicts
    _clearNotification();

    ILogger::logInfoF(getLogger(), F("ContentScreen[%s]: alert(): '%s'"), _logName(), text);

    // Draw the alert dialog on every enabled target
    M1Shield.renderAll([this, text]
                       {
                           _drawDialog(text, nullptr, nullptr, true);
                           M1Shield.display();
                       });

    // Block execution until a button is pressed: any of them acknowledges.
    // What is held as the wait begins, and when it ends, sends nothing more
    // until it has been let go, so that its repeat does not act on the
    // screen afterwards.
    M1Shield.dropHeldInput();
    while (_pollButtons(BUTTON_ANY) == 0)
    {
        delay(10); // Small delay to prevent excessive CPU usage
    }
    M1Shield.dropHeldInput();

    // Put back what the dialog covered (no need for full screen refresh),
    // then log: a log on this screen itself would print into the band
    _restoreDialogBand(text, nullptr, nullptr, true);

    ILogger::logDebugF(getLogger(), F("ContentScreen[%s]: alert(): acknowledged"), _logName());
}

// Show an alert dialog with Strings
void ContentScreen::alert(String text)
{
    // One without text shows nothing, as nullptr does, and is logged
    if (text.c_str() == nullptr)
    {
        logNoStringText(getLogger(), _logName(), F("alert"));
    }
    alert(text.c_str());
}

// Show an alert dialog with FlashString
void ContentScreen::alertF(const __FlashStringHelper *text)
{
    if (text == nullptr)
        return;

    // Convert FlashString to regular string
    FlashBuffer copy(text);
    if (!copy.valid())
    {
        logNoTextMemory(getLogger(), _logName(), F("alertF"), F(""));
        return; // Failed allocation
    }

    alert(copy.c_str());
}

// Show a confirmation dialog
ConfirmResult ContentScreen::confirm(const char *text, const char *leftText, const char *rightText)
{
    // Default to left/cancel for safety
    if (text == nullptr)
        return CONFIRM_LEFT;

    if (!isActive())
    {
        logNotOpen(getLogger(), _logName(), F("confirm"), text, (const __FlashStringHelper *)LEFT_ANSWERED);
        return CONFIRM_LEFT;
    }

    // Clear any existing notification to prevent conflicts
    _clearNotification();

    ILogger::logDebugF(getLogger(), F("ContentScreen[%s]: confirm(): '%s' with '%s' and '%s'"), _logName(), text, textOrEmpty(leftText), textOrEmpty(rightText));

    // Draw the confirmation dialog on every enabled target
    M1Shield.renderAll([this, text, leftText, rightText]
                       {
                           _drawDialog(text, leftText, rightText, false);
                           M1Shield.display();
                       });

    // Block execution until a button that answers is pressed, or the active
    // stick newly enters a direction on the left or the right side, which
    // answers as LEFT or RIGHT does. UP and DOWN are not polled: they do not
    // answer, nor does the stick straight up or down, though a push that
    // leans from it into the diagonal beside it does. What is held as the
    // wait begins, and when it is answered, sends nothing more until it has
    // been let go, as in alert(); UP or DOWN pressed meanwhile is not held by
    // the kernel yet and reaches the screen afterwards.
    M1Shield.dropHeldInput();
    while (true)
    {
        uint16_t pressed = _pollButtons(BUTTON_LEFT | BUTTON_MENU | BUTTON_RIGHT | BUTTON_SELECT | BUTTON_JOYSTICK);

        const uint16_t side = _pollStickSide();
        if (side == JOYSTICK_LEFT)
        {
            pressed |= BUTTON_LEFT;
        }
        else if (side == JOYSTICK_RIGHT)
        {
            pressed |= BUTTON_RIGHT;
        }

        ConfirmResult result;
        if (_confirmAnswerOf(pressed, result))
        {
            M1Shield.dropHeldInput();

            // Put back what the dialog covered, log as alert() does and
            // return the choice
            _restoreDialogBand(text, leftText, rightText, false);
            const bool left = (result == CONFIRM_LEFT);
            ILogger::logInfoF(getLogger(), F("ContentScreen[%s]: confirm(): '%s' answered with the %S choice '%s'"), _logName(), text,
                              left ? F("left") : F("right"), textOrEmpty(left ? leftText : rightText));
            return result;
        }

        delay(10); // Small delay to prevent excessive CPU usage
    }
}

// The sides of the center a direction of the stick lies on, by the bits of
// ActionTaken of its straight directions: a diagonal lies on two of them
static uint8_t stickSidesOf(uint8_t direction)
{
    uint8_t sides = (uint8_t)(direction & (JOYSTICK_LEFT | JOYSTICK_RIGHT | JOYSTICK_UP | JOYSTICK_DOWN));
    if (direction & (JOYSTICK_UP_LEFT | JOYSTICK_UP_RIGHT))
    {
        sides |= JOYSTICK_UP;
    }
    if (direction & (JOYSTICK_DOWN_LEFT | JOYSTICK_DOWN_RIGHT))
    {
        sides |= JOYSTICK_DOWN;
    }
    if (direction & (JOYSTICK_UP_LEFT | JOYSTICK_DOWN_LEFT))
    {
        sides |= JOYSTICK_LEFT;
    }
    if (direction & (JOYSTICK_UP_RIGHT | JOYSTICK_DOWN_RIGHT))
    {
        sides |= JOYSTICK_RIGHT;
    }
    return sides;
}

// What an input does to a list of items with a selection
//
// The action is that of _itemActionOf(), checked against the list: an item is
// activated only where it can be selected, and a move carries the item it
// steps to, the next one that can be selected and wrapping at either end. An
// activation or a move that has no item to go to is ITEM_ACTION_NONE. Leaving
// needs no item.
//
// One push of the stick that leans a little off an axis turns from a straight
// direction to the diagonal beside it, or back, and the kernel sends each
// turn: within one push such a turn is no input of its own. A direction held
// on, which repeats, counts, and so does every direction of a push that
// follows the return of the stick to the center, which loop() notes.
ContentScreen::ItemStep ContentScreen::_itemStepOf(ActionTaken action, int8_t offsetX, int8_t offsetY, bool vertical, uint8_t selected, uint8_t itemCount) const
{
    const uint8_t sides = stickSidesOf((uint8_t)(action & JOYSTICK_ANY));
    if (sides != 0)
    {
        const uint8_t shared = (uint8_t)(_stickPush & sides);
        const bool isTurn = _stickPush != 0 && sides != _stickPush && (shared == _stickPush || shared == sides);
        _stickPush = sides;
        if (isTurn)
        {
            action = (ActionTaken)(action & (uint16_t)~JOYSTICK_ANY);
        }
    }

    ItemStep step = {_itemActionOf(action, offsetX, offsetY, vertical), selected};

    if (step.action == ITEM_ACTION_ACTIVATE && !_isItemEnabled(selected))
    {
        step.action = ITEM_ACTION_NONE;
    }
    else if ((step.action == ITEM_ACTION_PREVIOUS || step.action == ITEM_ACTION_NEXT) &&
             !_stepEnabledItem(step.index, step.action == ITEM_ACTION_NEXT, itemCount))
    {
        step.action = ITEM_ACTION_NONE;
    }

    return step;
}

// What the buttons pressed in one poll answer a confirmation
//
// LEFT and MENU, the back key, give the left choice, the safe one, also when
// another button comes with them. RIGHT, SELECT and the push of the stick,
// SELECT's twin everywhere else, give the right one. No other button answers.
bool ContentScreen::_confirmAnswerOf(uint16_t pressed, ConfirmResult &result)
{
    if (pressed & (BUTTON_LEFT | BUTTON_MENU))
    {
        result = CONFIRM_LEFT;
        return true;
    }
    if (pressed & (BUTTON_RIGHT | BUTTON_SELECT | BUTTON_JOYSTICK))
    {
        result = CONFIRM_RIGHT;
        return true;
    }
    return false;
}

// Show a confirmation dialog with Strings
ConfirmResult ContentScreen::confirm(String text, String leftText, String rightText)
{
    // A String without text is taken as nullptr: without the message the
    // left choice is returned at once, without a label the dialog has none
    // there. One line says so, for any of the three.
    if (text.c_str() == nullptr || leftText.c_str() == nullptr || rightText.c_str() == nullptr)
    {
        logNoStringText(getLogger(), _logName(), F("confirm"));
    }

    // Delegate to regular confirm method using c_str()
    return confirm(text.c_str(), leftText.c_str(), rightText.c_str());
}

// Show a confirmation dialog with FlashString and the default buttons
ConfirmResult ContentScreen::confirmF(const __FlashStringHelper *text)
{
    return confirmF(text, F("Cancel"), F("OK"));
}

// Show a confirmation dialog with FlashString
ConfirmResult ContentScreen::confirmF(const __FlashStringHelper *text, const __FlashStringHelper *leftText, const __FlashStringHelper *rightText)
{
    if (text == nullptr)
        return CONFIRM_LEFT; // Default to left/cancel for safety

    // Three copies, each released when its scope ends, also when one of the
    // others could not be allocated. A label that is null has none and stays
    // null: confirm() shows no label at that end.
    FlashBuffer textCopy(text);
    FlashBuffer leftCopy(leftText);
    FlashBuffer rightCopy(rightText);

    if (!textCopy.valid() || (leftText != nullptr && !leftCopy.valid()) || (rightText != nullptr && !rightCopy.valid()))
    {
        logNoTextMemory(getLogger(), _logName(), F("confirmF"), (const __FlashStringHelper *)LEFT_ANSWERED);

        return CONFIRM_LEFT; // Default to left/cancel for safety
    }

    ConfirmResult result = confirm(textCopy.c_str(), leftCopy.c_str(), rightCopy.c_str());

    return result;
}

// Whether a confirmation has a label to show at one of its ends
static bool hasLabel(const char *label)
{
    return label != nullptr && label[0] != '\0';
}

// What is shown of the two labels of a confirmation in the row they share:
// "<" and the left label from 2 pixels inside the panel, the right label and
// ">" up to 2 pixels inside its other edge, a column free between the two.
// Labels that are together too long for that are cut and end in "...".
static void fitConfirmLabels(const char *leftText, const char *rightText, uint16_t screenWidth, uint8_t charWidth,
                             TextFit &left, TextFit &right)
{
    const uint16_t leftLength = hasLabel(leftText) ? strlen(leftText) : 0;
    const uint16_t rightLength = hasLabel(rightText) ? strlen(rightText) : 0;

    // Columns for the two texts: the markers and the free column are not among them
    const uint8_t taken = (uint8_t)((leftLength != 0 ? 1 : 0) + (rightLength != 0 ? 1 : 0) + ((leftLength != 0 && rightLength != 0) ? 1 : 0));
    const uint16_t columns = saturatingSubtract(saturatingSubtract(screenWidth, 4) / charWidth, taken);
    const LabelPair pair = labelPairFit(columns, leftLength, rightLength);

    left = textFit(leftLength, (uint16_t)(pair.left * charWidth), charWidth);
    right = textFit(rightLength, (uint16_t)(pair.right * charWidth), charWidth);
}

// Lay a dialog out on the target being drawn
//
// A message of one line has the overlay band as it is. Every further line
// makes the band higher by a line of text: it grows upwards, at most to the
// top of the content area, so that the header stays. An alert keeps its
// message a character and 4 pixels clear of either edge. A confirmation keeps
// it between its labels where it fits there on one line; otherwise the
// message has the width of the panel and the labels the last row to
// themselves. A message that needs more lines than there is room for
// is laid out again in size 1 where the band has a larger size, and is cut on
// its last line only when that does not fit either.
ContentScreen::DialogBand ContentScreen::_getDialogBand(const char *text, const char *leftText, const char *rightText, bool isAlert) const
{
    const uint16_t screenWidth = M1Shield.getScreenWidth();
    const uint16_t top = _getOverlayTop();
    const uint16_t room = saturatingSubtract(top, _getContentTop()); // Rows of pixels the band can grow by

    DialogBand band;
    uint16_t lineHeight;
    uint8_t rows;

    for (band.textSize = _getOverlayTextSize();; band.textSize--)
    {
        const uint8_t charWidth = uiCharWidth(band.textSize);
        lineHeight = uiCharHeight(band.textSize);

        // Rows of text the band has room for; a count of lines is 8 bits wide
        const uint16_t growth = room / lineHeight;
        const uint8_t maxRows = (growth < 200) ? (uint8_t)(growth + 1u) : 200;

        uint8_t maxLines = maxRows;
        bool labelRow = false;
        band.textX = isAlert ? (uint16_t)(charWidth + 4u) : 4;
        band.textWidth = saturatingSubtract(screenWidth, isAlert ? (uint16_t)(2u * charWidth + 8u) : 8);

        if (hasLabel(leftText) || hasLabel(rightText))
        {
            TextFit left, right;
            fitConfirmLabels(leftText, rightText, screenWidth, charWidth, left, right);
            const ConfirmLayout between = confirmLayout(screenWidth, shownWidth(left, charWidth), shownWidth(right, charWidth), charWidth);

            if (text[0] == '\0' || maxRows < 2 || wrappedLineCount(text, between.messageWidth / charWidth, 2) == 1)
            {
                band.textX = between.messageX;
                band.textWidth = between.messageWidth;
                maxLines = 1;
            }
            else
            {
                labelRow = true;
                maxLines = (uint8_t)(maxRows - 1u);
            }
        }

        const uint8_t lines = wrappedLineCount(text, band.textWidth / charWidth, (uint8_t)(maxLines + 1u));
        band.lines = (lines > maxLines) ? maxLines : lines;
        rows = (uint8_t)(band.lines + (labelRow ? 1u : 0u));

        if (lines <= maxLines || band.textSize <= 1)
            break;
    }

    // A band without a message still has its row, which has the labels of a
    // confirmation
    const uint16_t growth = (rows > 1) ? (uint16_t)((rows - 1u) * lineHeight) : 0;

    band.top = (uint16_t)(top - growth);
    band.height = (uint16_t)(_getOverlayHeight() + growth);
    band.textY = overlayTextY(band.top, band.height, (uint16_t)(growth + lineHeight));
    band.labelY = (uint16_t)(band.textY + growth);
    return band;
}

// Draw the message of a dialog into its band, from the text itself and
// without a copy
void ContentScreen::_drawDialogText(const char *text, const DialogBand &band)
{
    Adafruit_GFX &gfx = M1Shield.getGFX();
    const uint8_t charWidth = uiCharWidth(band.textSize);
    const uint16_t columns = band.textWidth / charWidth;

    for (uint8_t i = 0; i < band.lines; i++)
    {
        const WrappedLine line = wrappedLine(text, columns, band.lines, i);
        const uint16_t lineWidth = (uint16_t)((line.length + line.dots) * charWidth);

        gfx.setCursor(band.textX + centeredOffset(band.textWidth, lineWidth), band.textY + i * uiCharHeight(band.textSize));
        writeCut(gfx, text + line.start, line.length, line.dots);
    }
}

// Draw an alert or a confirmation dialog. An alert has no labels and no
// markers, since any button acknowledges it.
void ContentScreen::_drawDialog(const char *text, const char *leftText, const char *rightText, bool isAlert)
{
    // alert() and confirm() call it with a text, on an active screen
    uint16_t screenWidth = M1Shield.getScreenWidth();
    const DialogBand band = _getDialogBand(text, leftText, rightText, isAlert);
    if (band.height == 0)
        return;

    Adafruit_GFX &gfx = M1Shield.getGFX();
    uint8_t charWidth = uiCharWidth(band.textSize);

    // Draw the band: black on cyan for an alert, black on magenta for a
    // confirmation
    _drawOverlayBand(band.top, band.height, isAlert ? UI_COLOR_ALERT_BG : UI_COLOR_CONFIRM_BG,
                     isAlert ? UI_COLOR_ALERT_FG : UI_COLOR_CONFIRM_FG, band.textSize);

    // The two button labels share the last row, each cut to its part of it
    TextFit left, right;
    fitConfirmLabels(leftText, rightText, screenWidth, charWidth, left, right);

    // Left button text (left-aligned) - when provided, show as indicator
    if (hasLabel(leftText))
    {
        gfx.setCursor(2, band.labelY); // Small margin from left edge
        gfx.print('<');
        writeCut(gfx, leftText, left.length, left.dots);
    }

    // Main message: between the labels, or wrapped in the rows above them
    _drawDialogText(text, band);

    // Right button text (right-aligned) - when provided, show as indicator
    if (hasLabel(rightText))
    {
        gfx.setCursor(screenWidth - shownWidth(right, charWidth) - charWidth - 2, band.labelY); // Room for ">" and a small margin from right edge
        writeCut(gfx, rightText, right.length, right.dots);
        gfx.print('>');
    }
}

// Truncate text to fit within available width
char *ContentScreen::_truncateText(const char *text, uint16_t availableWidth, uint8_t charWidth)
{
    if (text == nullptr || text[0] == '\0')
        return nullptr;

    // What _drawTruncatedText() draws from the left edge of a region, as a copy
    TextFit fit = textFit(strlen(text), availableWidth, charWidth);
    uint16_t length = fit.length + fit.dots;
    if (length == 0)
        return nullptr; // Can't fit anything meaningful

    char *truncated = (char *)malloc(length + 1);
    if (truncated == nullptr)
    {
        _logAllocFailure(F("ContentScreen[%s]: _truncateText(): cannot allocate the copy; it returns nullptr"));
        return nullptr;
    }

    memcpy(truncated, text, fit.length);
    memset(truncated + fit.length, '.', fit.dots);
    truncated[length] = '\0';
    return truncated;
}

#endif // __has_include(<Adafruit_GFX.h>)
