/*
 * ContentScreen.h - Structured layout template for screens with header, content, footer, and progress bar
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef CONTENT_SCREEN_H
#define CONTENT_SCREEN_H

#include <Arduino.h>
#include <Adafruit_GFX.h> // Brings the GFX library into the build of a sketch that includes this header or a screen header built on it, which ContentScreen.cpp and those screens need
#include "Screen.h"
#include "UITheme.h"
#include "UIHints.h"

// Result values for confirmation dialogs
enum ConfirmResult
{
    CONFIRM_LEFT, // The left choice, the safe one (typically "Cancel"): LEFT, MENU or the active stick to the left; also what a confirmation that cannot be shown returns
    CONFIRM_RIGHT // The right choice (typically "OK"): RIGHT, SELECT, the push of the stick or the active stick to the right
};

// Index that MenuScreen and ButtonScreen ask their subclass for a screen with
// when the menu button is pressed and no back screen is set
constexpr int ITEM_INDEX_BACK = -1;

// Where the selection stands in a list that a screen shows a page at a time
struct ListPosition
{
    uint8_t index;   // Index of the selected item
    uint8_t count;   // Items in the list; 0 when there is no list
    uint8_t perPage; // Items one page holds on the display being drawn
};

// Template base class providing structured screen layouts
class ContentScreen : public Screen
{
    friend class FileBrowser; // Calls _drawHintLine() and compares its hints with _footerHints
    friend class BinaryFileViewer; // Calls _drawMessageHints() under the note of an empty file and compares its hints with _footerHints

public:
    // Where the menu button goes back to: a factory, not a screen pointer, because setScreen() deletes the current screen before it opens the next.
    // The optional context is what the factory needs to rebuild that screen; the screen owns it until the factory or the free function receives it.
    typedef Screen *(*BackScreenFactory)(void *context);  // Builds the back screen and takes over the context
    typedef void (*BackScreenContextFree)(void *context); // Releases a context that no factory received

private:
    char **_buttonItems;      // Dynamic array of button label buffers (allocated as needed)
    uint8_t _buttonItemCount; // Number of button labels currently set
    bool _hasOwnButtonItems;  // Whether the sketch set or cleared the button labels: the footer is then its own and shows no hints
    UIHintSet _footerHints;   // Hints the footer was last drawn for
    uint8_t _progressValue;   // Progress bar value (0-100)

    // Notification system
    char *_notificationText;              // Dynamic notification text buffer
    unsigned long _notificationStartTime; // When notification was shown
    unsigned long _notificationDuration;  // How long to show notification (ms)
    unsigned long _notificationCheckTime; // When loop() last looked whether the notification has expired
    bool _notificationActive;             // Whether notification is currently active
    uint16_t _notificationBgColor;        // Custom notification background color

    BackScreenFactory _backScreenFactory;         // Builds the screen the menu button returns to
    void *_backScreenContext;                     // Handed to that factory when it runs, owned until then
    BackScreenContextFree _backScreenContextFree; // Releases the context if the factory never receives it
    const __FlashStringHelper *_errorMessage;     // Drawn in place of the content when set
    char *_errorText;                             // Own copy of an error message given from RAM, drawn in place of _errorMessage when set
    uint8_t _shownListIndex;                      // Index of the list position the headers were last drawn for
    uint8_t _shownListCount;                      // Length of the list they were drawn for; 0 when it had none
    bool _isHeaderInvalid;                        // Whether the headers show a text that is no longer the one to show, until they are next drawn whole
    mutable bool _isCopyFailureLogged;            // Whether _flashTextOrLog() has logged a copy that failed: one fails again with every frame and is logged once
    mutable uint8_t _stickPush;                   // Sides of the center the direction of the stick that _itemStepOf() last took in the push under way lies on, by the bits of ActionTaken of the straight directions; 0 once loop() found the stick at the center

    UIChrome _getChrome() const;                                                       // Chrome of the display being drawn: header, footer and progress bar heights, title text size and padding
    uint8_t _getPadding() const;                                                       // Gets the padding between areas
    void _drawNotification();                                                          // Draw notification overlay in place of footer
    void _clearNotification();                                                         // Clear notification text and free memory
    void _notify(const char *text, bool inFlash, unsigned long durationMs, uint16_t backgroundColor); // Show a notification of a text in RAM or, with inFlash, in flash; without memory for its copy the one showing stays
    void _drawDialog(const char *text, const char *leftText, const char *rightText, bool isAlert); // Draw an alert, without labels, or a confirmation with its labels, in place of the footer

    // How a dialog sits on the display being drawn
    struct DialogBand
    {
        uint16_t top;       // Top of its band
        uint16_t height;    // Height of its band
        uint16_t textX;     // Left edge of the region the lines of its message are centered in
        uint16_t textWidth; // Width of that region
        uint16_t textY;     // Y of the first line of its message
        uint16_t labelY;    // Y of its last row, which has the labels of a confirmation
        uint8_t textSize;   // Size of its text
        uint8_t lines;      // Lines its message is shown on
    };

    DialogBand _getDialogBand(const char *text, const char *leftText, const char *rightText, bool isAlert) const; // Lay a dialog out on the display being drawn: a band as high as its message needs there, at most up to the top of the content area
    void _drawDialogText(const char *text, const DialogBand &band);                                               // Draw the message of a dialog into its band, wrapped and each line centered
    void _restoreDialogBand(const char *text, const char *leftText, const char *rightText, bool isAlert);         // Put back what the band of a dialog covered on every enabled render target
    void _restoreOverlayRows(uint16_t top);                                                                       // Put back what a band from this row down to the end of the overlay band covered on the display being drawn
    void _drawPrimaryContent();                                                                                   // Draw the primary content area, or the error shown in its place
    void _drawContentFrame();                                                                                     // Draw the secondary content area and the borders of both content areas
    void _freeBackScreenContext();                                                     // Release a back context that no factory received
    void _setError(const __FlashStringHelper *message, char *ownedText);               // Replace the error shown and redraw: a flash message and, shown in its place, a text that this screen owns from then on
    void _freeButtonItems();                                                           // Free the button labels without redrawing
    void _storeButtonItems(const void *buttonItems, uint8_t buttonItemCount, bool inFlash); // Replace the button labels with copies of the strings of an array of const char *, or of const __FlashStringHelper * when inFlash is set, and redraw the footer
    static bool _isItemEnabledAt(uint8_t index, const void *screen);                   // _isItemEnabled() of a screen, as the index helpers in utils ask it
    void _drawAreaText(bool secondary, uint16_t x, uint16_t y, const char *text, bool inFlash, uint16_t color, uint8_t size); // drawText() and drawSecondaryText() of a text in RAM or, with inFlash, in flash: no text and an empty text draw nothing
    bool _beginText(bool secondary, uint16_t x, uint16_t y, uint16_t color, uint8_t size); // Set the display being drawn up for text at a position in the primary content area or, with secondary, the secondary one; false when the screen is not active or the position lies outside that area
    void _drawFittedText(const char *text, bool inFlash, uint16_t x0, uint16_t y, uint16_t availableWidth,
                         uint8_t charWidth, bool centered);                            // _drawTruncatedText() of a text in RAM or, with inFlash, in flash
    void _drawMessage(const char *message, bool inFlash);                              // _drawContentMessage() of a text in RAM or, with inFlash, in flash
    void _drawMessageHints(UIHintSet hints, bool clear);                               // On a target without a footer, hints one line under a message drawn in place of the content, compact, as those that leave an error state; with clear, over a cleared line
    void _drawHintLine(UIHintSet hints, uint16_t x, uint16_t y, uint16_t width, uint16_t areaEnd, bool centered, bool clear); // On a display without a footer, hints in their compact form on the line at y of a region of the primary content area, which ends above row areaEnd: centered in it or from its left edge, whole hints only, the rest on a second line where the area has room and no notification covers it, those that help least left out where the lines do not hold them all; with clear, over cleared lines; nothing where the first line ends below the area
    uint8_t _getMessageTextSize() const;                                               // Text size of a message drawn in place of the content: 2, and 1 on a small display
    ListPosition _getHeaderListPosition() const;                                       // List position the header shows on the display being drawn: that of the screen, or none while an error takes the place of the content
    void _drawHeaderParts(bool positionOnly);                                          // Draw the header, or with positionOnly the list position alone, over the room the header keeps for it

    template <typename DrawFn>
    void _drawOnEveryTarget(DrawFn draw); // Draw on every enabled render target and push each; inside a render pass, only on its target, which that pass pushes

protected:
    // Text fitting, protected so that every subclass cuts its texts the same way
    char *_truncateText(const char *text, uint16_t availableWidth, uint8_t charWidth); // Truncated copy with "..." if needed
    void _drawCenteredText(const char *text, uint16_t x0, uint16_t y,
                           uint16_t availableWidth, uint8_t charWidth); // Centered, truncated and clipped to the region
    void _drawTruncatedText(const char *text, uint16_t x0, uint16_t y, uint16_t availableWidth,
                            uint8_t charWidth, bool centered); // Drawn from the text itself, without a copy: truncated with "..." from the left edge of the region or, centered, in its middle and clipped to it
    void _drawTruncatedTextF(const __FlashStringHelper *text, uint16_t x0, uint16_t y, uint16_t availableWidth,
                             uint8_t charWidth, bool centered); // The same for a text in flash (F() macro), read where it lies

    Screen *_handleBackAction(ActionTaken action); // Back screen when the menu button was pressed, else nullptr
    void _releaseBackScreen(BackScreenFactory &factory, void *&context,
                            BackScreenContextFree &freeContext); // Hand the back destination to the caller, who owns its context from then on

    // Whether the item at an index can be selected (default: every item); MenuScreen and ButtonScreen answer with their own hooks
    virtual bool _isItemEnabled(uint8_t index) const { (void)index; return true; }
    // Next selectable item, wrapping at either end; the start index when there is none
    uint8_t _findNextEnabledItem(uint8_t startIndex, bool forward, uint8_t itemCount) const;
    bool _findEnabledItem(uint8_t &index, bool forward, uint8_t itemCount) const; // Settle on the item at index or, if it cannot be selected, the next one that can; false, index untouched, when there is none
    bool _stepEnabledItem(uint8_t &index, bool forward, uint8_t itemCount) const; // Move to the next item that can be selected, wrapping at either end; false, index untouched, when there is none

    // What an input asks of a list of items that follow each other along one
    // axis. MenuScreen reads its inputs through this for rows from top to
    // bottom, ButtonScreen for buttons from left to right.
    enum ItemAction : uint8_t
    {
        ITEM_ACTION_NONE,     // Nothing
        ITEM_ACTION_ACTIVATE, // Activate the selected item
        ITEM_ACTION_BACK,     // Leave the screen
        ITEM_ACTION_PREVIOUS, // Select the item before the selected one
        ITEM_ACTION_NEXT      // Select the item after the selected one
    };
    static ItemAction _itemActionOf(ActionTaken action, int8_t offsetX, int8_t offsetY, bool vertical); // What an input asks of a list whose items follow each other from top to bottom (vertical) or from left to right

    // What an input does to a list of items, and the item it does it to
    struct ItemStep
    {
        ItemAction action; // ITEM_ACTION_ACTIVATE, ITEM_ACTION_BACK, ITEM_ACTION_PREVIOUS or ITEM_ACTION_NEXT for a move, or ITEM_ACTION_NONE
        uint8_t index;     // The item to activate, or the one a move selects; the selected item otherwise
    };
    ItemStep _itemStepOf(ActionTaken action, int8_t offsetX, int8_t offsetY, bool vertical, uint8_t selected, uint8_t itemCount) const; // _itemActionOf() for a list with that selection: ACTIVATE only for an item that can be selected, a move with the item it steps to, NONE where there is none
    static bool _confirmAnswerOf(uint16_t pressed, ConfirmResult &result);                              // What the buttons pressed in a poll, by their bits of ActionTaken, answer a confirmation: LEFT or MENU the left choice, else RIGHT, SELECT or the push of the stick the right one; false when none of them answers
    const char *_flashTextOrLog(const char *copy, const __FlashStringHelper *failureFormat) const;      // The copy made of a flash string as it is given; when it is nullptr, for want of memory, the line given is logged, which takes the title of the screen: once for a screen, as a draw path comes back with every frame
    bool _beginAction(ActionTaken action, Screen *&result);                                             // Begin to handle an input on a screen whose menu button only leads back; false, with what actionTaken() has to return in result, when the screen is not active or the back screen was built

    // A screen that cannot show its content -- no card, unreadable file --
    // stays open and says so, rather than refusing to open.
    void _setErrorState(const __FlashStringHelper *message); // Show this instead of the content
    void _setErrorState(const char *message);                // Show a copy of this instead of the content
    void _setErrorState(String message);                     // Show a copy of this Arduino String object instead of the content
    void _setErrorState(decltype(nullptr));                  // The same without a message, which a call with nullptr would leave ambiguous: the error state is cleared, as a null C string clears it
    void _clearErrorState();                                 // Resume drawing content
    bool _hasErrorState() const;                             // Whether an error is being shown
    void _drawContentMessage(const char *message);           // Clear the primary content area and draw a text in its middle, as an error is shown: for _drawContent() of a screen that has no content to show
    void _drawContentMessage(const __FlashStringHelper *message); // The same for a text in flash (F() macro), read where it lies
    void _drawContentMessage(decltype(nullptr));                  // The same without a text, which a call with nullptr would leave ambiguous: the area is cleared and stays empty
    void _setTitleFromPath(const char *path, const __FlashStringHelper *fallback); // Title the screen with the name of the file a path names, without the folders that lead to it, or with the fallback for a path that names none
    void _fillContentArea(uint16_t rawColor);                 // Fill the primary content area of the display being drawn with a raw RGB565 color, converted for it; draws nothing else and pushes nothing
    static uint16_t _visibleTextColor(uint16_t color, uint16_t background); // The raw RGB565 color to draw text of a color in on a background, on the display being drawn: on a 1-bit panel, where the two come out alike, black or white, whichever reads; else the color itself

    void _drawHeader();         // Draw the header region with the title, at the largest text size at which it fits, and, for a list that does not fit one page, the position in it. A subclass that changes what its header shows calls _invalidateHeader() and _refreshContent() instead
    virtual const char *_getHeaderText(char *buffer, uint8_t size) const; // Text the header shows: the title, unless a subclass builds another in the buffer, which has room for the characters the header holds at text size 1 beside the list position, where it shows one, and a terminator, 80 bytes at most
    void _invalidateHeader();   // Have the next _refreshContent() draw the whole header again: for a screen whose _getHeaderText() gives another text than the header shows
    virtual void _drawFooter(); // Draw the footer region with button labels (virtual for customization)
    void _drawFooterHints(UIHintSet hints); // Draw the footer region: the button labels where the sketch set or cleared them, else these control hints, compact on a narrow display
    void _syncFooterHints(UIHintSet hints); // Draw the footer again unless these are the hints it was last drawn for
    void _refreshFooter();      // Redraw the footer, or the notification shown in its place, on every enabled render target
    void _refreshContent();     // Redraw just the content areas on every enabled render target, and the list position of a header that shows another one, or the whole header after _invalidateHeader()
    void _drawProgressBar();    // Draw the progress bar region

    void _drawScreen() override;         // Implement Screen's _drawScreen() to manage layout regions
    virtual void _drawContent() = 0;     // Pure virtual method for primary content area rendering
    virtual void _drawSecondaryContent() // Virtual method for secondary content area rendering (default: empty)
    {
        // Default implementation does nothing - secondary content is optional
    }
    virtual ListPosition _getListPosition() const; // Where the selection stands in a list the screen shows a page at a time, with the items a page holds on the display being drawn; the header shows it as "n/N" when the list does not fit one page (default: no list)
    void _drawMainContent(); // Combines primary and secondary content areas with borders

    // Layout dimension getters for content positioning
    uint16_t _getContentTop() const;    // Get Y coordinate of content area top edge
    uint16_t _getContentLeft() const;   // Get X coordinate of content area left edge
    uint16_t _getContentHeight() const; // Get available height of content area
    uint16_t _getContentWidth() const;  // Get available width of content area

    // Secondary content area dimensions (default: zero size, not visible)
    virtual uint16_t _getSecondaryContentTop() const;    // Get Y coordinate of secondary content area top edge
    virtual uint16_t _getSecondaryContentLeft() const;   // Get X coordinate of secondary content area left edge
    virtual uint16_t _getSecondaryContentHeight() const; // Get available height of secondary content area
    virtual uint16_t _getSecondaryContentWidth() const;  // Get available width of secondary content area

    uint16_t _getHeaderTop() const;            // Get Y coordinate of header region
    uint16_t _getHeaderHeight() const;         // Get height of header region
    virtual uint16_t _getFooterTop() const;    // Get Y coordinate of footer region, which lies its height above the progress bar (virtual for subclasses)
    virtual uint16_t _getFooterHeight() const; // Get height of footer region (virtual for ButtonScreen override)
    uint16_t _getProgressBarTop() const;       // Get Y coordinate of progress bar region
    uint16_t _getProgressBarHeight() const;    // Get height of progress bar region

    // The band the notification and dialog overlays draw into. Normally the
    // footer; where the footer has no height, on every small display unless a
    // subclass gives it one as ButtonScreen does, they borrow the bottom of the
    // content area rather than not drawing at all.
    uint16_t _getOverlayTop() const;     // Y coordinate of the overlay band
    uint16_t _getOverlayHeight() const;  // Height of the overlay band
    uint8_t _getOverlayTextSize() const; // Text size the overlay band can carry
    void _drawOverlayBand(uint16_t top, uint16_t height, uint16_t backgroundColor,
                          uint16_t textColor, uint8_t textSize); // Fill a full-width band and select the color and size of its text
    void _restoreOverlayBand();                                  // Put back what the band covered on every enabled render target: the footer, or the content where there is none
    void _expireNotification();                                  // End a notification whose time is up, looking at most every 200 ms, and put back what it covered: loop() calls it, and a screen that waits in a loop of its own
    virtual void _restoreOverlayContent(uint16_t top, uint16_t height); // Draw again what a band covered of the primary content area, after the rows it took above the footer, from top down, were cleared (virtual for screens that cannot redraw their content)
    uint16_t _pollButtons(uint16_t buttons);                     // Poll the buttons named by their bits of ActionTaken, once each, and return the bits of those that were pressed
    uint16_t _pollStickSide();                                   // Poll the stick once, as M1Shield.wasJoystickMoved() does, and return the side a direction it newly entered lies on: JOYSTICK_LEFT, JOYSTICK_RIGHT, or 0 for up, down or none; straight up or down is not taken, so that a lean from it into a diagonal gives that side

    uint8_t _getButtonItemCount() const;             // Get number of button items (for derived classes)
    const char *_getButtonItem(uint8_t index) const; // Get button item text by index (for derived classes)

public:
    ContentScreen();          // Constructor - no button labels, no notification, no back screen, progress 0
    ~ContentScreen() override; // Destructor - frees the labels, the notification text and the error copy, and releases an unreceived back context

    // Required Screen interface methods - must be implemented by derived classes
    void loop() override;                                                                // Base implementation handles notification timeouts, derived classes can override
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override = 0; // Handle input events

    // Back navigation, see BackScreenFactory above
    void setBackScreen(BackScreenFactory factory, void *context = nullptr,
                       BackScreenContextFree freeContext = nullptr); // Set where the menu button leads
    bool hasBackScreen() const;                                      // Whether a back destination is set

    // Progress control
    void setProgressValue(int value); // Set progress bar value (0-100)
    uint8_t getProgressValue() const; // Get current progress bar value

    // Button management
    void setButtonItems(const char *const *buttonItems, uint8_t buttonItemCount);                 // Set button labels for footer display
    void setButtonItems(const String *buttonItems, uint8_t buttonItemCount);                      // Set button labels from an array of Arduino String objects
    void setButtonItemsF(const __FlashStringHelper *const *buttonItems, uint8_t buttonItemCount); // Set button labels from FlashString array
    void setButtonItems(decltype(nullptr), uint8_t buttonItemCount);                            // The same for nullptr, which a call would leave ambiguous: no labels, as a null array leaves
    void clearButtonItems();                                                                      // Clear all button labels and free allocated memory
    void restoreFooterHints();                                                                    // Free the button labels and hand the footer back to the hints of the screen; a ButtonScreen's bar is emptied, as clearButtonItems() does

    // Content area utilities
    void clearContentArea();                                                                                   // Clear content area to background color
    void clearSecondaryContentArea();                                                                          // Clear secondary content area to background color
    void drawText(uint16_t x, uint16_t y, const char *text, uint16_t color, uint8_t size = 1);                 // Draw text at a position in the content area; nothing when the position lies outside it, and the text is not cut off at its edge
    void drawText(uint16_t x, uint16_t y, String text, uint16_t color, uint8_t size = 1);                      // Draw text in content area from Arduino String object
    void drawTextF(uint16_t x, uint16_t y, const __FlashStringHelper *text, uint16_t color, uint8_t size = 1); // Draw text in content area from FlashString (F() macro)
    void drawSecondaryText(uint16_t x, uint16_t y, const char *text, uint16_t color, uint8_t size = 1);                 // Draw text at a position in the secondary content area; nothing when the position lies outside it or the area has no size
    void drawSecondaryText(uint16_t x, uint16_t y, String text, uint16_t color, uint8_t size = 1);                      // Draw text in secondary content area from Arduino String object
    void drawSecondaryTextF(uint16_t x, uint16_t y, const __FlashStringHelper *text, uint16_t color, uint8_t size = 1); // Draw text in secondary content area from FlashString (F() macro)

    // Notification system methods
    // Non-blocking temporary notification message with customizable background color (defaults to yellow)
    void notify(const char *text, unsigned long durationMs = 3000, uint16_t backgroundColor = UI_COLOR_NOTIFICATION_BG);                 // Show a notification that temporarily replaces the footer
    void notify(String text, unsigned long durationMs = 3000, uint16_t backgroundColor = UI_COLOR_NOTIFICATION_BG);                      // Show a notification from Arduino String object
    void notifyF(const __FlashStringHelper *text, unsigned long durationMs = 3000, uint16_t backgroundColor = UI_COLOR_NOTIFICATION_BG); // Show a notification from FlashString (F() macro)

    bool isNotificationActive() const; // Check if a notification is currently active
    void dismissNotification();        // Manually dismiss current notification

    // Alert system methods
    // Blocking alert dialog with cyan background; any button dismisses it
    void alert(const char *text);                 // Show alert with character string
    void alert(String text);                      // Show alert from Arduino String object
    void alertF(const __FlashStringHelper *text); // Show alert from FlashString (F() macro)

    // Confirmation system methods
    // Blocking confirmation dialog with magenta background; LEFT, MENU and the active stick to the left answer the left choice, RIGHT, SELECT, the push and the active stick to the right the right one
    ConfirmResult confirm(const char *text, const char *leftText = "Cancel", const char *rightText = "OK");                             // Show character string with left/right button messages
    ConfirmResult confirm(String text, String leftText = "Cancel", String rightText = "OK");                                            // Show confirmation from Arduino String objects
    ConfirmResult confirmF(const __FlashStringHelper *text);                                                                            // Show confirmation from FlashString (F() macro) with the buttons "Cancel" and "OK"
    ConfirmResult confirmF(const __FlashStringHelper *text, const __FlashStringHelper *leftText, const __FlashStringHelper *rightText); // Show confirmation from FlashString (F() macro)
};

#endif /* CONTENT_SCREEN_H */
