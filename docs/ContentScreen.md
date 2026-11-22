# ContentScreen Class

`ContentScreen` is a [Screen](Screen.md) with a fixed layout: a header with the title, a content area that the derived class draws, a footer with labels or control hints, and a progress bar. Over that layout it shows notifications, alerts and confirmations, and it knows where the menu button leads back to. It is abstract: a sketch derives a class from it, implements `_drawContent()` and `actionTaken()`, creates the object with `new (std::nothrow)` and hands it to `M1Shield.setScreen()`. [MenuScreen](MenuScreen.md), [ButtonScreen](ButtonScreen.md), [ConsoleScreen](ConsoleScreen.md), [TextFileViewer](TextFileViewer.md) and [BinaryFileViewer](BinaryFileViewer.md) are built on it.

## Table of Contents

- [Constructor](#constructor)
- [String Function Overview](#string-function-overview)
- [Layout Structure](#layout-structure)
- [Protected Methods](#protected-methods)
  - [\_drawContent](#void-_drawcontent)
  - [\_drawSecondaryContent](#void-_drawsecondarycontent)
  - [\_drawMainContent](#void-_drawmaincontent)
  - [\_refreshContent](#void-_refreshcontent)
  - [\_getListPosition](#listposition-_getlistposition-const)
  - [\_restoreOverlayBand](#void-_restoreoverlayband)
  - [\_restoreOverlayContent](#void-_restoreoverlaycontentuint16_t-top-uint16_t-height)
  - [\_pollButtons](#uint16_t-_pollbuttonsuint16_t-buttons)
  - [\_getHeaderText](#virtual-const-char-_getheadertextchar-buffer-uint8_t-size-const)
  - [Error State](#error-state)
  - [Item Selection Helpers](#item-selection-helpers)
  - [Layout Getters](#layout-getters)
- [Public Methods](#public-methods)
  - [Progress Control](#progress-control)
    - [setProgressValue](#void-setprogressvalueint-value)
    - [getProgressValue](#uint8_t-getprogressvalue-const)
  - [Button Management](#button-management)
    - [setButtonItems](#button-functions)
    - [clearButtonItems](#void-clearbuttonitems)
  - [Content Area Utilities](#content-area-utilities)
    - [clearContentArea](#void-clearcontentarea)
    - [clearSecondaryContentArea](#void-clearsecondarycontentarea)
    - [drawText](#text-drawing-functions)
    - [drawSecondaryText](#void-drawsecondarytextuint16_t-x-uint16_t-y-const-char-text-uint16_t-color-uint8_t-size--1)
  - [Notification System](#notification-system)
    - [notify](#notification-functions)
    - [isNotificationActive](#bool-isnotificationactive-const)
    - [dismissNotification](#void-dismissnotification)
  - [Alert and Confirmation System](#alert-and-confirmation-system)
    - [alert](#alert-functions)
    - [confirm](#confirmation-functions)
  - [Back Navigation](#back-navigation)
    - [setBackScreen](#void-setbackscreenbackscreenfactory-factory-void-context--nullptr-backscreencontextfree-freecontext--nullptr)
    - [hasBackScreen](#bool-hasbackscreen-const)
- [Layout Regions](#layout-regions)
- [Secondary Content Area Usage](#secondary-content-area-usage)
- [Implementation Pattern](#implementation-pattern)
- [Examples](#examples)

## Constructor

```cpp
ContentScreen();
virtual ~ContentScreen();
```

The constructor calls `Screen()` and starts the screen without labels, without a notification, without a back screen and with a progress value of 0. The destructor frees the labels, the text of a notification and of an error state, and hands a back context that no factory received to its free function (see [Back Navigation](#back-navigation)).

A derived class implements `_drawContent()` and `actionTaken()`. The title is that of [Screen](Screen.md#title-management).

```cpp
class AddressScreen : public ContentScreen {
private:
    uint16_t _address;

protected:
    void _drawContent() override {
        clearContentArea();
        drawTextF(4, 4, F("Address"), 0xFFFF);
        drawText(4, 16, String(_address, HEX), 0x07E0, 2);
    }

public:
    AddressScreen() : ContentScreen(), _address(0x3C00) {
        setTitleF(F("Address"));
    }

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & UP_ANY) {
            _address++;
            _refreshContent(); // Draws the content again on every display
        }
        return _handleBackAction(action); // nullptr unless Menu leads back
    }
};

void showAddress() {
    M1Shield.setScreen(new (std::nothrow) AddressScreen());
}
```

## Layout

### Regions

```
+-----------------------------+
| Header: title, list position|
+-----------------------------+
|                             |
| Primary content area        |
|                             |
+-----------------------------+
| Secondary content area      |  only when the class asks for one
+-----------------------------+
| Footer: labels or hints     |  not on a small display
+-----------------------------+
| Progress bar                |
+-----------------------------+
```

The heights depend on the display that is being drawn. `uiChrome()` in `UITheme.h` decides them:

```cpp
struct UIChrome
{
    uint8_t headerHeight;
    uint8_t headerTextSize;
    uint8_t footerHeight;
    uint8_t progressBarHeight;
    uint8_t padding;
};

inline UIChrome uiChrome(bool small, uint16_t height);
constexpr uint16_t UI_SHORT_DISPLAY_HEIGHT = 200;
```

| Display                               | Header | Title text size | Footer | Progress bar | Padding |
| ------------------------------------- | ------ | --------------- | ------ | ------------ | ------- |
| Small: width or height of 128 or less | 10     | 1               | none   | 2            | 0       |
| Short: not small, height below 200    | 20     | 2               | 20     | 10           | 2       |
| Every other display                   | 34     | 3               | 20     | 10           | 2       |

All values are pixels. `small` is [`isSmallDisplay()`](Screen.md#bool-issmalldisplay-const), and `UI_SHORT_DISPLAY_HEIGHT` is the height below which a display counts as short. The padding is the free rows after the header, after each content area and after the footer. On a display that is not small, the padding holds a white border around each content area and a white line above the progress bar.

The primary content area gets what is left. It is 2 pixels narrower than the display and starts at x = 1:

| Display | Primary content area | Its top left corner |
| ------- | -------------------- | ------------------- |
| 480x320 | 478 x 250            | 1, 36               |
| 320x240 | 318 x 170            | 1, 36               |
| 240x240 | 238 x 170            | 1, 36               |
| 320x170 | 318 x 114            | 1, 22               |
| 128x160 | 126 x 148            | 1, 10               |
| 128x64  | 126 x 52             | 1, 10               |

The sizes are calculated from the table above, for a screen without a secondary content area and with the footer of `ContentScreen`.

Text is measured in the character cell of the built-in font, which is 6 by 8 pixels at text size 1 and a multiple of that at every other size:

```cpp
constexpr uint8_t UI_CHAR_WIDTH = 6;
constexpr uint8_t UI_CHAR_HEIGHT = 8;
constexpr uint16_t uiCharWidth(uint8_t textSize);
constexpr uint16_t uiCharHeight(uint8_t textSize);
```

### Layout Getters

```cpp
uint16_t _getContentTop() const;
uint16_t _getContentLeft() const;
uint16_t _getContentHeight() const;
uint16_t _getContentWidth() const;

virtual uint16_t _getSecondaryContentTop() const;
virtual uint16_t _getSecondaryContentLeft() const;
virtual uint16_t _getSecondaryContentHeight() const;
virtual uint16_t _getSecondaryContentWidth() const;

uint16_t _getHeaderTop() const;
uint16_t _getHeaderHeight() const;
virtual uint16_t _getFooterTop() const;
virtual uint16_t _getFooterHeight() const;
uint16_t _getProgressBarTop() const;
uint16_t _getProgressBarHeight() const;
```

Protected. Each returns a position or a size in pixels of the display, for the display that is being drawn. With a second display the answers differ from one call of `_drawContent()` to the next, so ask them while drawing and do not keep them in members.

- The four `_getContent...()` getters describe the primary content area.
- The four `_getSecondaryContent...()` getters describe the [secondary content area](#secondary-content-area). A class overrides them to have one.
- `_getHeaderTop()` is 0. `_getFooterHeight()` is 0 on a display without a footer. `ButtonScreen` overrides `_getFooterHeight()` for its higher footer, and `_getFooterTop()` follows from it.

## Drawing the Content

### `virtual void _drawContent() = 0`

Protected. Draws the primary content area on the display that is being drawn. `ContentScreen` calls it:

- when the screen is opened or refreshed, after the whole display was filled with the background
- from `_refreshContent()`, which clears nothing before
- when a notification or a dialog that covered a part of the content area goes

It is not called while an [error state](#error-state) is shown. Nothing has to be pushed: the caller does that. Because `_refreshContent()` does not clear, a `_drawContent()` whose output changes starts with `clearContentArea()` or paints over all it drew before.

### Text

```cpp
void drawText(uint16_t x, uint16_t y, const char *text, uint16_t color, uint8_t size = 1);
void drawText(uint16_t x, uint16_t y, String text, uint16_t color, uint8_t size = 1);
void drawTextF(uint16_t x, uint16_t y, const __FlashStringHelper *text, uint16_t color, uint8_t size = 1);

void drawSecondaryText(uint16_t x, uint16_t y, const char *text, uint16_t color, uint8_t size = 1);
void drawSecondaryText(uint16_t x, uint16_t y, String text, uint16_t color, uint8_t size = 1);
void drawSecondaryTextF(uint16_t x, uint16_t y, const __FlashStringHelper *text, uint16_t color, uint8_t size = 1);
```

`drawText()` and `drawTextF()` draw into the primary content area, the `drawSecondary...` forms into the secondary one.

- `x`, `y`: the position of the text **relative to the top left corner of its area**. `drawText(0, 0, ...)` starts in the corner. Do not add `_getContentLeft()` or `_getContentTop()`: the method does.
- `color`: a raw RGB565 value such as `0xFFFF`. The method converts it for the display, so do not pass it through `M1Shield.convertColor()`.
- `size`: the text size, 1 by default.

What to know about them:

- They draw on the display that is being drawn and push nothing. Call them from `_drawContent()` and `_drawSecondaryContent()`. To change text from `loop()` or `actionTaken()`, change the data and call `_refreshContent()`.
- Text whose position lies outside its area is not drawn, and nothing is drawn while the screen is not active. `drawText()` cannot reach the secondary area. The `drawSecondary...` forms draw nothing on a screen, or a display, without a secondary area.
- Only the position is tested. Text that starts inside the area and is longer than the rest of its row runs over the border and off the display. [`_drawTruncatedText()`](#text-that-has-to-fit) cuts text to a width.
- Only the pixels of the characters are drawn. Text that replaces other text needs the area cleared first.
- `drawTextF()` copies the text to the heap while it draws, and draws nothing without the memory for that. `drawSecondaryTextF()` has the display read the text from flash.

### Clearing

```cpp
void clearContentArea();
void clearSecondaryContentArea();
```

Fill the primary or the secondary content area with the background color, black. Inside `_drawContent()`, or any other render pass, they clear the area of the display that is being drawn and push nothing. Called from anywhere else, they clear it on every enabled display and push each one. They do nothing while the screen is not active.

### Refreshing

```cpp
void _refreshContent();
void _drawMainContent();
void _drawScreen() override;
```

Protected.

- `_refreshContent()` draws both content areas and their borders again on every enabled display and pushes each one. Header, footer and progress bar stay as they are, with one exception: a [list position](#listposition-_getlistposition-const) in the header that is out of date is drawn again in the same pass. It is the call for a change that only affects the content. Nothing is cleared before `_drawContent()` runs. On a display without a footer, a notification that is showing is drawn again on top. Inside a render pass it draws on the display of that pass and pushes nothing.
- `_drawMainContent()` is the part of it that draws one display: the primary content, or the error state in its place, then the secondary content and the borders.
- `_drawScreen()` is `ContentScreen`'s implementation of the hook of [Screen](Screen.md#virtual-void-_drawscreen--0). It fills the display with the background and draws the header, the content areas, the footer or the notification in its place, and the progress bar. A derived class implements `_drawContent()` and leaves `_drawScreen()` alone.

`refresh()` of `Screen` draws everything again, the header with a changed title included.

### Text That Has to Fit

```cpp
void _drawTruncatedText(const char *text, uint16_t x0, uint16_t y, uint16_t availableWidth, uint8_t charWidth, bool centered);
void _drawCenteredText(const char *text, uint16_t x0, uint16_t y, uint16_t availableWidth, uint8_t charWidth);
char *_truncateText(const char *text, uint16_t availableWidth, uint8_t charWidth);
```

Protected. The header, the footer and the overlays fit their texts with these.

- `_drawTruncatedText()` draws `text` into a region that is `availableWidth` pixels wide and starts at `x0`, `y`. Unlike `drawText()`, the position is one **on the display**, not relative to the content area, and the color and the size are those set on `M1Shield.getGFX()` before the call. `charWidth` is the width of a character at that size, `uiCharWidth(size)`. Text that fits is drawn whole. Text that does not ends in `...`. With `centered` it is centered in the region, and otherwise it starts at the left edge. Where not even the dots fit, nothing is drawn from the left edge, and centered the characters that fit are drawn. Nothing is allocated.
- `_drawCenteredText()` is `_drawTruncatedText()` with `centered` set.
- `_truncateText()` returns what `_drawTruncatedText()` draws from the left edge as a copy on the heap, which the caller releases with `free()`. It returns `nullptr` for an empty text, where nothing fits, and without memory, which is logged as an error.

```cpp
class NameScreen : public ContentScreen {
protected:
    void _drawContent() override {
        Adafruit_GFX &gfx = M1Shield.getGFX();
        const uint8_t size = isSmallDisplay() ? 1 : 2;

        clearContentArea();
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setTextSize(size);

        // A position on the display: the corner of the content area and a margin of 4 pixels
        _drawTruncatedText("A_LONG_NAME_OF_A_CASSETTE_IMAGE.CAS", _getContentLeft() + 4, _getContentTop() + 4,
                           _getContentWidth() - 8, uiCharWidth(size), false);
    }

public:
    NameScreen() : ContentScreen() {}

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        return _handleBackAction(action);
    }
};
```

## Secondary Content Area

```cpp
virtual void _drawSecondaryContent();
```

A screen can have a second content area below the primary one, for a status line or a summary. It is off by default: `_getSecondaryContentHeight()` returns 0.

- Override `_getSecondaryContentHeight()` to return its height. The primary area gets lower by that height and one padding, and the secondary area follows below it with the same left edge and width.
- Override `_drawSecondaryContent()` to draw it. It is called whenever the content is drawn and the area has a size, also while an error state stands in the primary area. On a display that is not small the area has a border of its own.
- The getters are asked for each display. Return 0 on a small display to leave the area out there.
- `_getSecondaryContentLeft()`, `_getSecondaryContentWidth()` and `_getSecondaryContentTop()` can be overridden as well, to make the area narrower or to move it.

```cpp
class BusScreen : public ContentScreen {
protected:
    void _drawContent() override {
        clearContentArea();
        drawTextF(4, 4, F("Address bus"), 0xFFFF);
    }

    void _drawSecondaryContent() override {
        clearSecondaryContentArea();
        drawSecondaryTextF(4, 4, F("TEST* is active"), 0x07E0); // Relative to the secondary area
    }

    uint16_t _getSecondaryContentHeight() const override {
        return isSmallDisplay() ? 0 : 16; // No second area on a small display
    }

public:
    BusScreen() : ContentScreen() {
        setTitleF(F("Bus"));
    }

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        return _handleBackAction(action);
    }
};
```

## Header

```cpp
void _drawHeader();
```

The header shows the [title](Screen.md#title-management) of the screen, centered, in black on green. `_drawHeader()`, protected, draws it on the display that is being drawn; `ContentScreen` calls it as part of the whole screen.

The title is drawn at the largest text size at which all of it fits the header line, from the size in the [table](#regions) down to 1. Each display decides for its own width, so one title can have size 3 on a 480 pixel wide display and size 2 on a 320 pixel wide one. Only a title that does not fit at size 1 is cut, and ends in `...`. The line is 4 pixels narrower than the display:

| Display width | Characters at size 3 | At size 2 | At size 1 |
| ------------- | -------------------- | --------- | --------- |
| 480           | 26                   | 39        | 79        |
| 320           | 17                   | 26        | 52        |
| 240           | 13                   | 19        | 39        |
| 128           | size 1 only          |           | 20        |

A new title does not appear by itself on an open screen: call `refresh()` after `setTitle()`.

### `const char *_getHeaderText(char *buffer, uint8_t size) const`

Protected, virtual. Returns the text the header shows. The default returns the title and does not use the buffer.

Override it in a screen whose header shows something other than its title. Build the text in `buffer` and return `buffer`; `size` is the room in it, the terminator included. That room is what fits the header of the display being drawn at text size 1, and never more than 80 bytes, so that a text that is too long can be shortened where it matters least. The header then shows the text like a title: at the largest size at which all of it fits, and cut at its end where it does not fit at size 1. Return `nullptr` or an empty text for an empty header. It is called every time a header is drawn, once for each display. `FileBrowser` overrides it to show the folder it is in.

### `ListPosition _getListPosition() const`

```cpp
struct ListPosition
{
    uint8_t index;
    uint8_t count;
    uint8_t perPage;
};
```

Protected, virtual. A screen that shows a list a page at a time says here where its selection stands: the `index` of the selected item, the `count` of items, and how many of them a page holds on the display that is being drawn, `perPage`. The default returns a `count` of 0: the screen has no list.

On every display whose page does not hold the whole list, the header shows the position as `n/N`, item `index + 1` of `count`, at its right end, in text size 2 (size 1 on a small display). A list that fits one page shows none. The header keeps room for the longest position of the list, `N/N`, so that nothing moves while the selection does, and the title keeps clear of that room: it stays centered in the whole line while that leaves a character free in between, and is centered in what is left otherwise. While an error state is shown there is no position.

`_refreshContent()` keeps the position up to date, so a screen that moves its selection and refreshes its content has nothing else to do. `MenuScreen` overrides this method; see [Position in the Header](MenuScreen.md#position-in-the-header).

```cpp
// A list of 40 tracks, ten pixels to a row
class TrackList : public ContentScreen {
private:
    uint8_t _selected;

    uint8_t _rowsPerPage() const {
        const uint16_t rows = _getContentHeight() / 10;
        return (rows == 0) ? 1 : (uint8_t)rows;
    }

protected:
    ListPosition _getListPosition() const override {
        return {_selected, 40, _rowsPerPage()};
    }

    void _drawContent() override {
        const uint8_t rows = _rowsPerPage();
        const uint8_t first = (uint8_t)(_selected - _selected % rows);

        clearContentArea();
        for (uint8_t row = 0; row < rows && first + row < 40; row++) {
            drawText(4, row * 10, String(F("Track ")) + (first + row), (first + row == _selected) ? 0xFFE0 : 0xFFFF);
        }
    }

public:
    TrackList() : ContentScreen(), _selected(0) {
        setTitleF(F("Tracks"));
    }

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if ((action & DOWN_ANY) && _selected < 39) {
            _selected++;
            _refreshContent(); // Draws the page and the position in the header
        } else if ((action & UP_ANY) && _selected > 0) {
            _selected--;
            _refreshContent();
        }
        return _handleBackAction(action);
    }
};
```

## Overlay Band

```cpp
uint16_t _getOverlayTop() const;
uint16_t _getOverlayHeight() const;
uint8_t _getOverlayTextSize() const;
void _drawOverlayBand(uint16_t top, uint16_t height, uint16_t backgroundColor, uint16_t textColor, uint8_t textSize);
void _restoreOverlayBand();
virtual void _restoreOverlayContent(uint16_t top, uint16_t height);
uint16_t _pollButtons(uint16_t buttons);
```

Protected. Notifications and dialogs draw into the overlay band, and a derived class can show a band of its own with the same helpers, as `ConsoleScreen` does for its paging prompt.

- `_getOverlayTop()` and `_getOverlayHeight()` describe the band on the display that is being drawn. It is the footer. A display without a footer lends it the bottom 10 rows of the primary content area instead.
- `_getOverlayTextSize()` is the text size the band carries: 2, and 1 on a small display.
- `_drawOverlayBand()` fills a band across the full width of the display that is being drawn and sets the color and the size of the text that follows. The colors are raw RGB565 and are converted here. The rectangle is an argument, so a band can be higher than the overlay band. Nothing is pushed.
- `_restoreOverlayBand()` puts back what the overlay band covered, on every enabled display, and pushes each one: the footer, or on a display without one the rows of the content area, which are cleared and then drawn by `_restoreOverlayContent()`. It does nothing while the screen is not active.
- `_restoreOverlayContent()` draws again what a band covered of the primary content area. `ContentScreen` calls it inside a render pass after it has cleared those rows, `height` of them from `top` down, across the display. The default draws the primary content, or the error state in its place; the secondary content and the borders follow by themselves. Override it in a screen that cannot draw its content a second time. `ConsoleScreen` does: it keeps no copy of its text, so it only fills the rows it is given.
- `_pollButtons()` polls the buttons named by their `ActionTaken` bits once each and returns the bits of those that were pressed; `BUTTON_ANY` names all seven. A press counts once however long the button is held. A press that is polled here is taken: `M1Shield.loop()` does not send it to `actionTaken()` as well.

```cpp
class PromptScreen : public ContentScreen {
private:
    // Shows a band of its own and waits for Select
    void _waitForSelect() {
        M1Shield.renderAll([this] {
            const uint8_t size = _getOverlayTextSize();
            const uint16_t top = _getOverlayTop();
            const uint16_t height = _getOverlayHeight();

            _drawOverlayBand(top, height, 0x07FF, 0x0000, size);
            _drawCenteredText("Press Select", 4, top + (height - uiCharHeight(size)) / 2,
                              M1Shield.getScreenWidth() - 8, uiCharWidth(size));
            M1Shield.display();
        });

        while (_pollButtons(BUTTON_SELECT) == 0) {
            delay(10);
        }

        _restoreOverlayBand();
    }

protected:
    void _drawContent() override {
        clearContentArea();
    }

public:
    PromptScreen() : ContentScreen() {}

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_DOWN) {
            _waitForSelect();
        }
        return _handleBackAction(action);
    }
};
```

## Error State

```cpp
void _setErrorState(const __FlashStringHelper *message);
void _setErrorState(const char *message);
void _setErrorState(String message);
void _clearErrorState();
bool _hasErrorState() const;
```

Protected. A screen that is open and cannot show its content, because a card is missing or a file cannot be read, shows a message in place of it and stays open.

- `_setErrorState()` shows `message` centered in the primary content area, on one line that is cut with `...` where it is too long, in size 2 (size 1 on a small display). `_drawContent()` is not called while it stands, and the header shows no list position. An open screen is drawn again at once.
- The flash form keeps the pointer it is given. The C-string and `String` forms keep a copy, so that a message built at run time can be shown; without memory for the copy a fixed message from flash says so instead.
- `_clearErrorState()` brings the content back and frees the copy. `_hasErrorState()` tells whether a message is showing.

```cpp
class BufferScreen : public ContentScreen {
private:
    uint8_t *_buffer;

protected:
    void _drawContent() override {
        clearContentArea();
        if (_buffer != nullptr) {
            drawTextF(4, 4, F("Buffer ready"), 0xFFFF);
        }
    }

public:
    BufferScreen() : ContentScreen(), _buffer(nullptr) {}

    ~BufferScreen() {
        free(_buffer);
    }

    bool open() override {
        if (!ContentScreen::open()) {
            return false;
        }

        _buffer = (uint8_t *)malloc(1024);
        if (_buffer == nullptr) {
            _setErrorState(F("Not enough memory")); // Draws the screen again with the message
        } else {
            _refreshContent();
        }
        return true; // Open either way: the screen says what is wrong
    }

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        return _handleBackAction(action);
    }
};
```

A screen whose `open()` returns `false` is kept by `M1Shield` as well and drawn as it is, with the error state if it set one; see [`open()`](Screen.md#virtual-bool-open). Returning `true` with an error state says the same without an error in the log.

## Item Selection Helpers

```cpp
virtual bool _isItemEnabled(uint8_t index) const;
bool _findEnabledItem(uint8_t &index, bool forward, uint8_t itemCount) const;
bool _stepEnabledItem(uint8_t &index, bool forward, uint8_t itemCount) const;
uint8_t _findNextEnabledItem(uint8_t startIndex, bool forward, uint8_t itemCount) const;

enum ItemAction : uint8_t
{
    ITEM_ACTION_NONE,
    ITEM_ACTION_ACTIVATE,
    ITEM_ACTION_BACK,
    ITEM_ACTION_PREVIOUS,
    ITEM_ACTION_NEXT
};
static ItemAction _itemActionOf(ActionTaken action, int8_t offsetX, int8_t offsetY, bool vertical);

const char *_flashTextOrLog(const char *copy, const __FlashStringHelper *failureFormat) const;
```

Protected. `MenuScreen` and `ButtonScreen` keep their selection with these, and a screen of your own with a list of items can do the same.

- `_isItemEnabled()` says whether the item at `index` can be selected. The default says yes for every index; a class with items that can be disabled overrides it. The helpers below only ask it about indices below `itemCount`.
- `_findEnabledItem()` settles `index` on an item that can be selected: the item itself or, if it cannot be selected, the next one that can, searching forward or backward and wrapping at either end. An index past the end starts from the last item.
- `_stepEnabledItem()` moves `index` one step to the next item that can be selected, wrapping at either end. The only such item stays selected. Both return `false` and leave `index` untouched when the list is empty or none of its items can be selected.
- `_findNextEnabledItem()` is `_findEnabledItem()` with the index as the result: `startIndex`, or the last index when it lies past the end, moved on to an item that can be selected, and left where it is when there is none. It returns 0 for an empty list. The screens of the library use the two methods above, which tell "none" apart from an item.
- `_itemActionOf()` says what an input asks of a list whose items follow each other from top to bottom (`vertical`) or from left to right:
  - `ITEM_ACTION_PREVIOUS` and `ITEM_ACTION_NEXT` for an input along the list: Up and Down in a vertical list, Left and Right in a horizontal one.
  - `ITEM_ACTION_ACTIVATE` for an input across the list, for Select and for the push button of the joystick.
  - `ITEM_ACTION_BACK` for Menu, and `ITEM_ACTION_NONE` for nothing.
  - Of inputs that arrive together, activating comes first, then leaving, then the item before.
  - A diagonal of the joystick counts for the axis the stick is further out on, by `offsetX` and `offsetY`, and for neither when it is as far out on both.
- `_flashTextOrLog()` returns `copy`, the copy that was made of a text from flash. When there was no memory for it and `copy` is `nullptr`, it logs `failureFormat` as an error; that format has one `%s`, for the title of the screen.

## Progress Bar

```cpp
void setProgressValue(int value);
uint8_t getProgressValue() const;
void _drawProgressBar();
```

The band at the bottom of the display is a progress bar. `setProgressValue()` sets how much of its width is filled, from 0 for nothing to 100 for all of it; a value outside of that range is taken as the nearest end. On an open screen the bar is drawn again at once, on every display. `getProgressValue()` returns the value, and `_drawProgressBar()`, protected, draws the bar on the display that is being drawn.

The band is kept free at every value, 0 included, so nothing moves when a bar appears. It is yellow on black and 10 pixels high. A small display shows a white line of one pixel in a band of 2.

```cpp
void showProgress(ContentScreen &screen, uint32_t done, uint32_t total) {
    screen.setProgressValue(total == 0 ? 0 : (int)(done * 100 / total));
}
```

## Footer

The footer is 20 pixels high and shows text of size 1 in white on black. A small display has no footer: labels and hints are kept, but not shown there.

What the footer shows is decided by the first of these that applies:

1. A [notification](#notifications), while one is showing.
2. The labels of the sketch, once `setButtonItems()`, `setButtonItemsF()` or `clearButtonItems()` was called. The footer is the sketch's from then on, also when it has no labels.
3. The [control hints](#control-hints) of the screen. `ContentScreen` itself has none, so the footer of a class that sets neither is empty.

### Labels

```cpp
void setButtonItems(const char **buttonItems, uint8_t buttonItemCount);
void setButtonItems(String *buttonItems, uint8_t buttonItemCount);
void setButtonItemsF(const __FlashStringHelper **buttonItems, uint8_t buttonItemCount);
void clearButtonItems();

uint8_t _getButtonItemCount() const;
const char *_getButtonItem(uint8_t index) const;
```

- `setButtonItems()` and `setButtonItemsF()` replace the labels with copies of the texts of an array: C-strings, Arduino `String` objects or texts from flash. The array itself is not kept. The labels are only text: they say what the buttons of the shield do on this screen, and it is `actionTaken()` that makes them true. [ButtonScreen](ButtonScreen.md) is the class with labels that can be selected.
- A `nullptr` or an empty text in the array leaves its place in the row without a label. An array of `nullptr`, or a count of 0, leaves the footer without labels.
- `clearButtonItems()` frees the labels and leaves the footer empty.
- `_getButtonItemCount()` and `_getButtonItem()`, protected, return the number of labels and the text of one of them. `_getButtonItem()` returns `nullptr` for an index without a label.

The labels are spread across the width, each centered at the same distance from its neighbors. Labels that would run into each other or off the display that way share the width in equal slots instead, and a label wider than its slot is cut and ends in `...`. Each call draws the footer again on an open screen. A label for which there is no memory is left out, and an error is logged.

```cpp
void labelCapture(ContentScreen &screen, bool running) {
    if (running) {
        const char *busy[] = {"[S] Stop", "", "[M] Back"}; // The middle place stays empty
        screen.setButtonItems(busy, 3);
    } else {
        const __FlashStringHelper *idle[] = {F("[S] Start"), F("[M] Back")};
        screen.setButtonItemsF(idle, 2);
    }
}
```

### Control Hints

```cpp
virtual void _drawFooter();
void _drawFooterHints(UIHintSet hints);
void _syncFooterHints(UIHintSet hints);
void _refreshFooter();
```

Protected. A hint names a control and what it does on the screen that shows it, as `[key] Verb`. The screens of the library show hints for the controls that do something in their current state. `UIHints.h` has the vocabulary:

| `UIHint`         | Text          | Meaning                                             |
| ---------------- | ------------- | --------------------------------------------------- |
| `UI_HINT_BACK`   | `[M] Back`    | Menu leads back to the screen before this one       |
| `UI_HINT_MOVE`   | `[^v] Move`   | Up and Down move the selection                      |
| `UI_HINT_PAGE`   | `[^v] Page`   | Up and Down turn the page                           |
| `UI_HINT_SCROLL` | `[<>] Scroll` | Left and Right scroll the text sideways             |
| `UI_HINT_ENDS`   | `[<>] Ends`   | Left goes to the first page and Right to the last   |
| `UI_HINT_SELECT` | `[S] Select`  | Select activates the selected item                  |
| `UI_HINT_OPEN`   | `[S] Open`    | Select opens the selected file or folder            |
| `UI_HINT_RETRY`  | `[S] Retry`   | Select reads the card again                         |
| `UI_HINT_AUTO`   | `[S] Auto`    | Select switches auto-paging on and off              |
| `UI_HINT_PAUSE`  | `[<] Pause`   | Left holds the timeout of a console page that waits |
| `UI_HINT_NEXT`   | `[>] Next`    | Right turns a console page that waits               |
| `UI_HINT_ANY`    | `[Any] Next`  | Any button turns a console page that waits          |

`UI_HINT_COUNT` is the number of hints, and `UI_HINT_TEXTS` holds their texts in flash, one behind the other.

```cpp
typedef uint16_t UIHintSet;
constexpr UIHintSet uiHintBit(UIHint hint);
UIHintSet backHint(bool hasBack);
uint8_t hintTexts(UIHintSet hints, bool compact, char separator, char *buffer, uint8_t size);

constexpr uint16_t UI_HINT_FULL_WIDTH = 264;
constexpr uint8_t UI_HINT_ROW_COUNT = 4;
constexpr uint8_t UI_HINT_ROW_SIZE = 40;
```

A `UIHintSet` has one bit for each hint: combine `uiHintBit()` values with `|`. `backHint()`, declared in `utils.h`, is `UI_HINT_BACK` where its argument is `true` and no hint otherwise. `hintTexts()`, declared there as well, writes the texts of a set into a buffer and returns how many it wrote.

- `_drawFooter()` draws the footer of the display that is being drawn. The default shows the labels of the sketch, or nothing. A class with hints overrides it and calls `_drawFooterHints()` with the hints for its state.
- `_drawFooterHints()` draws the footer: the labels where the sketch set or cleared them, and otherwise the hints given, in the order of the table and at most `UI_HINT_ROW_COUNT` of them. A display that is `UI_HINT_FULL_WIDTH` pixels wide or wider shows them in full; a narrower one shows the compact form without the space, `[M]Back`. `UI_HINT_ROW_SIZE` is the size of the buffer the row is built in.
- `_syncFooterHints()` draws the footer again on every display, unless these are the hints it was last drawn for. A screen calls it where its state may have changed without the screen being drawn. It leaves a footer with labels of the sketch alone, and one that a notification covers.
- `_refreshFooter()` draws the footer, or the notification in its place, again on every enabled display and pushes each one.

```cpp
#include <utils.h> // backHint()

class HintScreen : public ContentScreen {
protected:
    void _drawContent() override {}

    void _drawFooter() override {
        // [M] Back only where Menu leads somewhere, and [S] Select
        _drawFooterHints(backHint(hasBackScreen()) | uiHintBit(UI_HINT_SELECT));
    }

public:
    HintScreen() : ContentScreen() {}

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        return _handleBackAction(action);
    }
};
```

## Public Methods

### Notification System

The notification system provides a way to temporarily display important messages to the user by replacing the footer area with a highlighted notification banner. Custom background colors are supported for semantic color coding.

#### `void notify(const char* text, unsigned long durationMs = 3000, uint16_t backgroundColor = 0xFFE0)`

Shows a notification that temporarily replaces the footer area with customizable background color.

**Parameters:**

- `text`: Notification text to display (dynamically allocated copy made)
- `durationMs`: How long to show notification in milliseconds (default: 3000ms)
- `backgroundColor`: RGB565 background color (default: 0xFFE0 = yellow)

**Visual Appearance:**

- **Background**: Customizable color for semantic meaning (default: yellow)
- **Text Color**: Black on a light background, white on a dark one (below half luminance, such as red or blue); on a monochrome panel, whichever of the two the background is not
- **Positioning**: Replaces footer area temporarily
- **Duration**: Configurable timeout with automatic restoration

**Common Colors:**

- **Yellow (0xFFE0)**: Default - general information
- **Green (0x07E0)**: Success, enabled states
- **Red (0xF800)**: Errors, warnings, disabled states
- **Cyan (0x07FF)**: Updates, changes, neutral information
- **Blue (0x001F)**: System messages
- **Magenta (0xF81F)**: Special alerts

**Example:**

```cpp
// Default yellow notification
notify("File saved successfully!");

// Green for success
notify("Operation completed", 3000, 0x07E0);

// Red for warnings
notify("Warning: Low battery", 5000, 0xF800);

// Cyan for updates
notify("Settings updated", 2000, 0x07FF);
```

#### `void notify(String text, unsigned long durationMs = 3000, uint16_t backgroundColor = 0xFFE0)`

Shows a notification from Arduino String object with customizable background color.

**Parameters:**

- `text`: Arduino String notification text
- `durationMs`: How long to show notification in milliseconds (default: 3000ms)
- `backgroundColor`: RGB565 background color (default: 0xFFE0 = yellow)

**Example:**

```cpp
String status = enabled ? "Feature enabled" : "Feature disabled";
uint16_t color = enabled ? 0x07E0 : 0xF800; // Green or red
notify(status, 3000, color);
```

#### `void notifyF(const __FlashStringHelper* text, unsigned long durationMs = 3000, uint16_t backgroundColor = 0xFFE0)`

Shows a notification from FlashString (F() macro) for memory efficiency with customizable background color.

**Parameters:**

- `text`: FlashString notification text (automatically converted and copied)
- `durationMs`: How long to show notification in milliseconds (default: 3000ms)
- `backgroundColor`: RGB565 background color (default: 0xFFE0 = yellow)

**Example:**

```cpp
// Memory-efficient notification with custom colors
notifyF(F("System initialized"), 2000, 0x07E0);  // Green
notifyF(F("Error occurred"), 4000, 0xF800);      // Red
notifyF(F("Update available"), 3000, 0x07FF);    // Cyan
```

#### `bool isNotificationActive() const`

Checks if a notification is currently being displayed.

**Returns:** `true` if notification is active, `false` otherwise

**Example:**

```cpp
if (!isNotificationActive()) {
    notify("Ready for new operation");
}
```

#### `void dismissNotification()`

Manually dismisses the current notification immediately.

**Example:**

```cpp
// Dismiss notification on user action
if (M1Shield.wasMenuPressed() && isNotificationActive()) {
    dismissNotification();
}
```

#### Notification Behavior

- **Automatic Expiration**: Notifications automatically disappear after the specified duration
- **Footer Restoration**: Original footer content is restored when notification expires
- **Single Notification**: Only one notification can be active at a time (new ones replace existing)
- **Memory Management**: Notification text is dynamically allocated and automatically freed
- **Screen Updates**: Calling `notify()` automatically triggers a screen refresh if the screen is active
- **Small Display Handling**: Text size 1. A screen without a footer there shows the notification on the bottom line of its content area; when it goes, that line is cleared and the content is drawn again

#### Use Cases

- **Success Messages**: "File saved successfully", "Connection established"
- **Warnings**: "Low battery", "Network timeout", "Invalid input"
- **Status Updates**: "Processing...", "Upload complete", "System ready"
- **Error Notifications**: "Operation failed", "File not found", "Access denied"

### Alert and Confirmation System

The alert and confirmation system provides blocking dialog functionality for critical user interactions. Unlike notifications, these dialogs block execution until the user responds, ensuring important messages are acknowledged and decisions are made.

#### `void alert(const char* text)`

Shows a blocking alert dialog that halts execution until acknowledged.

**Parameters:**

- `text`: Alert message to display (each line centered; wrapped at spaces and at `\n` when it is longer than one line)

**Visual Appearance:**

- **Background**: Cyan color for high attention and urgency
- **Text Color**: Black text for maximum contrast
- **Positioning**: A band at the bottom of the display, in place of the footer; it grows upwards over the content by a line of text for every further line of the message
- **Blocking**: Execution halts until a button is pressed: MENU, SELECT, LEFT, RIGHT, UP, DOWN or the push of the joystick

**Example:**

```cpp
// Show critical alert
alert("System error detected!");

// Execution continues only after the user presses a button
notify("Alert acknowledged", 2000);
```

#### `void alertF(const __FlashStringHelper* text)`

Shows a blocking alert dialog from FlashString (F() macro) for memory efficiency.

**Parameters:**

- `text`: FlashString alert message (automatically converted)

**Example:**

```cpp
// Memory-efficient alert
alertF(F("Low battery warning!"));
alertF(F("File save failed"));
```

#### `ConfirmResult confirm(const char* text, const char* leftText = "Cancel", const char* rightText = "OK")`

Shows a blocking confirmation dialog that requires user choice.

**Parameters:**

- `text`: Main confirmation message (centered between the two button texts; when it does not fit there on one line, it is wrapped over rows of its own above them)
- `leftText`: Left button text (default: "Cancel", left-aligned)
- `rightText`: Right button text (default: "OK", right-aligned)

**Returns:**

- `CONFIRM_LEFT` if the LEFT button was pressed
- `CONFIRM_RIGHT` if the RIGHT or the SELECT button was pressed

**Visual Layout:**

```
[Cancel]        Delete all files?        [Delete]
```

**Example:**

```cpp
// Basic confirmation
ConfirmResult result = confirm("Delete file?");
if (result == CONFIRM_RIGHT) {
    // User chose OK/right option
    deleteFile();
    notify("File deleted", 2000);
} else {
    // User chose Cancel/left option
    notify("Operation cancelled", 2000);
}

// Custom button labels
ConfirmResult choice = confirm("Save changes?", "Discard", "Save");
if (choice == CONFIRM_RIGHT) {
    saveChanges();
}
```

#### `ConfirmResult confirm(String text, String leftText = "Cancel", String rightText = "OK")`

Shows a blocking confirmation dialog from Arduino String objects, with the same default button texts as the C-string form: `confirm(String("Delete ") + name + "?")`.

**Returns:** `CONFIRM_LEFT` or `CONFIRM_RIGHT`

#### `ConfirmResult confirmF(const __FlashStringHelper* text)`

#### `ConfirmResult confirmF(const __FlashStringHelper* text, const __FlashStringHelper* leftText, const __FlashStringHelper* rightText)`

Shows a blocking confirmation dialog from FlashString (F() macro).

**Parameters:**

- `text`: FlashString main message
- `leftText`, `rightText`: FlashString button labels. Give both, or neither: with the message alone the buttons are "Cancel" and "OK", which are kept in flash as well

**Returns:** `CONFIRM_LEFT` or `CONFIRM_RIGHT`

The dialog measures and shortens its texts in RAM, so the FlashStrings are copied to the heap for as long as the dialog is shown.

**Example:**

```cpp
// Memory-efficient confirmation with the default buttons
if (confirmF(F("Delete file?")) == CONFIRM_RIGHT) {
    deleteFile();
}

// With button texts all three arguments are FlashStrings: mixing F() with
// plain literals is exactly the pattern the project's own rules forbid, and
// it does not compile.
ConfirmResult result = confirmF(F("Format disk?"), F("Cancel"), F("Format"));
if (result == CONFIRM_RIGHT) {
    formatDisk();
}
```

#### Alert/Confirmation Behavior

- **Blocking Execution**: Functions do not return until user responds
- **Button Response**: Any button dismisses an `alert()`. A `confirm()` is answered by LEFT (the left choice) and by RIGHT or SELECT (the right choice); LEFT counts when it is pressed together with one of the others. MENU, UP, DOWN and the joystick do not answer a confirmation and are not polled by it: the dialog stays, and a press of one of them that is still held when the dialog is answered reaches the screen afterwards. A button that is held when a dialog opens does not answer it until it was let go and pressed again
- **Long Messages**: The message is shown whole. It breaks at spaces and at `\n`, and a word longer than a line is split. Every further line makes the band higher by a line of text, on each display by as much as the message needs there, at most up to the header. A message that needs more lines than that is drawn in text size 1 where the band has size 2, and ends in "..." on its last line when it still does not fit. Button texts that are together wider than the display are cut and end in "..." too. A message of one line that fits looks as it always did
- **M1Shield Processing**: `M1Shield.loop()` continues during blocking to maintain system responsiveness
- **Screen Restoration**: Original screen content is automatically restored after dialog dismissal
- **Conflict Prevention**: Any active notifications are cleared before showing dialogs
- **Small Display Handling**: Text size 1. A screen without a footer there shows the dialog at the bottom of its content area; when it is answered, the rows it took are cleared and the content is drawn again
- **Memory Management**: The C-string forms allocate nothing: the message is wrapped as it is drawn. The `String` and FlashString forms hold their copies while the dialog is shown

#### Multi-Step Confirmations

Alert and confirmation dialogs can be chained for complex decision workflows:

```cpp
// Multi-step critical operation
ConfirmResult step1 = confirm("Format drive?", "Cancel", "Continue");
if (step1 == CONFIRM_RIGHT) {
    ConfirmResult step2 = confirm("This will erase ALL data!", "Cancel", "Format");
    if (step2 == CONFIRM_RIGHT) {
        ConfirmResult step3 = confirm("Are you ABSOLUTELY sure?", "No", "Yes");
        if (step3 == CONFIRM_RIGHT) {
            alert("Formatting started...");
            performFormat();
            notify("Format complete!", 3000);
        }
    }
}
```

#### Use Cases

- **Critical Alerts**: System errors, low battery, connection failures
- **Delete Confirmations**: File deletion, data clearing, factory reset
- **Save Dialogs**: Unsaved changes, export operations, configuration updates
- **Action Verification**: Irreversible operations, dangerous commands
- **Multi-Step Processes**: Complex workflows requiring multiple confirmations

### Back Navigation

A screen can be told where the menu button leads back to. `MenuScreen`, `ButtonScreen`, `FileBrowser`, `ConsoleScreen`, `LoggerScreen`, `TextFileViewer` and `BinaryFileViewer` all honour it. A screen of your own that derives from `ContentScreen` directly does so by returning `_handleBackAction(action)` from its `actionTaken()` when that is not `nullptr`.

The destination is a factory function, not a screen pointer: `M1Shield.setScreen()` deletes the outgoing screen, so the screen to go back to no longer exists and has to be built again.

#### `void setBackScreen(BackScreenFactory factory, void* context = nullptr, BackScreenContextFree freeContext = nullptr)`

Sets the factory that builds the screen the menu button goes to. `setBackScreen(nullptr)` removes it.

- `factory`: `Screen* (*)(void* context)`. Returns the new screen, or `nullptr` to stay. A lambda without captures works: `setBackScreen([](void*) -> Screen* { return new MainMenu(); })`.
- `context`: optional, whatever the factory needs to rebuild the screen.
- `freeContext`: optional, `void (*)(void* context)`. Releases a context the factory never received.

**Who owns the context:**

- The screen owns it from the call on.
- When the menu button is pressed, the factory receives it and owns it from then on: it uses it up or releases it, also when it returns `nullptr`. The screen forgets a destination that had a context, so a context reaches the factory once.
- When the screen is destroyed, or given another destination, before that, it passes the context to `freeContext`.
- A destination without a context stays set, and its factory runs again on every press.

#### `bool hasBackScreen() const`

Returns whether a back destination is set.

#### `void _releaseBackScreen(BackScreenFactory& factory, void*& context, BackScreenContextFree& freeContext)`

Protected. Hands the back destination to the caller and makes the screen forget it; the caller owns the context from then on. `FileBrowser` uses it to pass its own back destination through a file viewer.

#### `void _drawFooterHints(UIHintSet hints)`

Protected. Draws the footer of a screen whose controls depend on its state. Where the sketch set labels with `setButtonItems()`, or cleared them with `clearButtonItems()`, those are drawn and the hints are not. Otherwise the footer shows the hints given, which are those of [`UIHints.h`](../Code-Structure.md#ui-hints-uihintsh): in the order of `UIHint`, in full on a display 264 pixels wide or wider and compact (`[M]Back`) on a narrower one. A screen overrides `_drawFooter()` to call it with the hints for its state; `backHint(hasBackScreen())` is `[M] Back` exactly when a back screen is set. `_drawFooter()` itself draws the labels and no hints.

#### `void _syncFooterHints(UIHintSet hints)`

Protected. Draws the footer again unless these are the hints it was last drawn for. A screen calls it where its state may have changed without the whole screen being drawn, as `MenuScreen::refreshMenu()` does. A display without a footer is not drawn on and not pushed.

#### `bool _beginAction(ActionTaken action, Screen*& result)`

Protected. Begins `actionTaken()` on a screen whose menu button only leads back, as the file viewers do. It returns `false` when the screen is not active, or when the menu button was pressed and the back screen was built: `result` is then what `actionTaken()` has to return, `nullptr` or the back screen. It returns `true` when the input is the screen's to handle. That includes the menu button where no back destination is set or its factory returned `nullptr`.

**Example:**

```cpp
class MainMenu : public MenuScreen
{
public:
    explicit MainMenu(uint8_t selected = 0)
    {
        const char *items[] = {"Browse Logs", "Read Me"};
        setMenuItems(items, 2);
        _setSelectedMenuItemIndex(selected);
    }

protected:
    Screen *_getSelectedMenuItemScreen(int index) override;
};

// No context: MENU builds a fresh main menu
Screen *backToMainMenu(void *)
{
    return new MainMenu();
}

// With a context: MENU builds the main menu with the same row selected.
// The factory owns the context once it is called, so it releases it.
Screen *backToMainMenuAt(void *context)
{
    uint8_t *selected = static_cast<uint8_t *>(context);
    MainMenu *menu = new MainMenu(*selected);
    delete selected;
    return menu;
}

// Called instead when the screen goes away without MENU having been pressed
void freeSelected(void *context)
{
    delete static_cast<uint8_t *>(context);
}

Screen *MainMenu::_getSelectedMenuItemScreen(int index)
{
    if (index == 0)
    {
        FileBrowser *browser = new FileBrowser("/logs");
        browser->setBackScreen(backToMainMenu);
        return browser;
    }

    if (index == 1)
    {
        TextFileViewer *viewer = new TextFileViewer("/readme.txt");
        viewer->setBackScreen(backToMainMenuAt, new uint8_t(1), freeSelected);
        return viewer;
    }

    return nullptr;
}
```

## Layout Regions

The heights depend on the display, and `uiChrome()` in `UITheme.h` is where they are decided:

| Display                                   | Header | Title text size | Footer | Progress bar | Padding between regions |
| ----------------------------------------- | ------ | --------------- | ------ | ------------ | ----------------------- |
| Small: width or height of 128 or less     | 10     | 1               | none   | 2            | 0                       |
| Short: not small, height below 200        | 20     | 2               | 20     | 10           | 2                       |
| Every other display                       | 34     | 3               | 20     | 10           | 2                       |

All values are pixels. On a 320x170 display that leaves 114 pixels for the content area, which is four rows of a `MenuScreen` or 14 lines of a console.

### Header Region

- **Purpose**: Title display and status indicators
- **Height**: 34 pixels with the title in text size 3; 20 pixels and text size 2 on a short display; 10 pixels and text size 1 on a small one
- **Content**: Title text, system status, current mode
- **Title size**: The text size above is the largest a title has. A title that does not fit the header line at that size is drawn at the largest smaller size at which all of it fits, beside the list position where there is one, and centered in the height of the header. Each display decides for its own width, so a title can be size 3 on a 480 pixel wide display and size 2 on a 320 pixel wide one. A 320 pixel wide header holds 17 characters at size 3, 26 at size 2 and 52 at size 1; a 240 pixel wide one 13, 19 and 39. Only a title that does not fit at size 1 is cut, and ends in `...`
- **List position**: `n/N` at the right end for a screen whose list is longer than one page, see [`_getListPosition()`](#listposition-_getlistposition-const)

### Content Region

- **Purpose**: Main application area (implemented by subclasses)
- **Size**: Remaining space after header, footer, and progress bar
- **Content**: Custom rendering by derived classes

### Footer Region

- **Purpose**: Button labels and help text
- **Height**: Automatically calculated based on button labels
- **Labels**: Centered at equal distances across the width. Labels that would run into each other or off the display that way share the width in equal slots instead, and a label wider than its slot is cut to it and ends in `...`
- **Content**: Action prompts, navigation hints, status text

### Progress Region

- **Purpose**: Progress indicator for long operations
- **Height**: 10 pixels, 2 on a small display. The band is reserved at every value, 0 included, so that nothing moves when a bar appears
- **Content**: Horizontal progress bar with percentage fill

## Secondary Content Area Usage

The secondary content area is positioned below the primary content area and provides an additional rendering space for derived classes. This is perfect for status panels, summary information, or secondary controls.

### Basic Secondary Content Pattern

The simplest way to enable secondary content is to override only the height method:

```cpp
class MyContentScreen : public ContentScreen {
protected:
    void _drawContent() override {
        // Primary content rendering, relative to the primary content area
        drawText(10, 10, "Main Content", 0xFFFF);
    }

    void _drawSecondaryContent() override {
        // Secondary content rendering (only called if height > 0),
        // relative to the secondary content area
        drawSecondaryText(10, 10, "Status Info", 0xFFFF);
    }

    uint16_t _getSecondaryContentHeight() const override {
        return 40; // Enable secondary area with 40 pixels height
    }
};
```

### Advanced Secondary Content Layout

For more control over secondary content positioning, override additional layout methods:

```cpp
class AdvancedContentScreen : public ContentScreen {
protected:
    uint16_t _getSecondaryContentHeight() const override {
        return 60; // Secondary area height
    }

    uint16_t _getSecondaryContentLeft() const override {
        return _getContentLeft() + 20; // Indent secondary content
    }

    uint16_t _getSecondaryContentWidth() const override {
        return _getContentWidth() - 40; // Narrower secondary content
    }

    void _drawSecondaryContent() override {
        // Custom positioned secondary content. The coordinates count from
        // the corner of the area, wherever the overrides above put it.
        drawSecondaryText(0, 5, "Secondary Area", 0xFFFF);
        drawSecondaryText(0, 20, "Custom Layout", 0xFFFF);
    }
};
```

### Secondary Content Best Practices

1. **Height-Only Override**: For most use cases, only override `_getSecondaryContentHeight()` - positioning is automatic
2. **Automatic Layout**: Primary content height automatically adjusts when secondary content is enabled
3. **Border Management**: Borders around both areas are drawn automatically by `_drawMainContent()`
4. **Clearing**: Use `clearSecondaryContentArea()` to refresh the secondary area
5. **Performance**: Secondary content is only rendered when height > 0
6. **Text**: Use `drawSecondaryText()` or `drawSecondaryTextF()` with coordinates relative to the secondary area; `drawText()` draws into the primary area only

### Use Cases for Secondary Content

- **Status Panels**: Real-time system information, connection status, performance metrics
- **Summary Information**: Data statistics, progress summaries, current settings
- **Secondary Controls**: Additional buttons, mini-menus, quick actions
- **Information Display**: Help text, tooltips, contextual information

## Implementation Pattern

Derived classes follow this standard pattern:

```cpp
class MyContentScreen : public ContentScreen {
private:
    int _currentValue;

protected:
    void _drawContent() override {
        // Get content area bounds
        uint16_t x = _getContentLeft();
        uint16_t y = _getContentTop();
        uint16_t w = _getContentWidth();
        uint16_t h = _getContentHeight();

        // Render content within bounds
        drawText(x + 10, y + 10, "Current Value:");
        drawText(x + 10, y + 30, String(_currentValue).c_str());
    }

public:
    MyContentScreen() : ContentScreen() {
        setTitle("My Screen");

        const char* buttons[] = {"< Back", "Select >"};
        setButtonItems(buttons, 2);

        setProgressValue(0);  // Hide progress bar
        _currentValue = 42;
    }

    void loop() override {
        // Update content as needed
        _currentValue++;
        if (_currentValue > 100) _currentValue = 0;
    }

    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_MENU) {
            return nullptr;  // Handle back navigation
        }
        return nullptr;  // Stay on current screen
    }
};
```

## Notes

- **Automatic Layout**: All layout calculations are handled automatically
- **Memory Management**: Title and button labels are dynamically managed
- **Change Detection**: Only modified regions are redrawn for efficiency
- **Consistent Styling**: All ContentScreen implementations share visual consistency
- **Responsive Design**: Layout adapts to different display sizes automatically

## Example

```cpp
#include <ContentScreen.h>

class StatusScreen : public ContentScreen {
private:
    uint8_t _batteryLevel;
    bool _wifiConnected;

protected:
    void _drawContent() override {
        uint16_t x = _getContentLeft();
        uint16_t y = _getContentTop();

        // Draw status information
        drawText(x + 10, y + 10, "System Status");

        String battery = "Battery: " + String(_batteryLevel) + "%";
        drawText(x + 10, y + 30, battery.c_str());

        String wifi = "WiFi: " + String(_wifiConnected ? "Connected" : "Disconnected");
        drawText(x + 10, y + 50, wifi.c_str());
    }

public:
    StatusScreen() : ContentScreen() {
        setTitle("Device Status");

        const char* buttons[] = {"< Back", "Refresh"};
        setButtonItems(buttons, 2);

        _batteryLevel = 85;
        _wifiConnected = true;
    }

    void loop() override {
        // Update status periodically
        static unsigned long lastUpdate = 0;
        if (millis() - lastUpdate > 5000) {
            _batteryLevel = random(0, 101);
            _wifiConnected = random(0, 2);
            lastUpdate = millis();
        }
    }

    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_MENU) {
            return previousScreen;  // Navigate back
        }
        if (action & BUTTON_RIGHT) {
            // Refresh status
            _batteryLevel = random(0, 101);
            _wifiConnected = random(0, 2);
        }
        return nullptr;
    }
};
```

## FlashString Example

This example demonstrates the memory-efficient FlashString methods using the F() macro:

```cpp
#include <ContentScreen.h>

class FlashStringDemo : public ContentScreen {
protected:
    void _drawContent() override {
        // Draw demonstration content using FlashString methods
        drawTextF(10, 20, F("FlashString Demo"), M1Shield.WHITE, 1);
        drawTextF(10, 40, F("Using F() macro for"), M1Shield.YELLOW, 1);
        drawTextF(10, 60, F("memory efficiency"), M1Shield.YELLOW, 1);

        drawTextF(10, 100, F("Title and buttons use"), M1Shield.GREEN, 1);
        drawTextF(10, 120, F("flash memory storage"), M1Shield.GREEN, 1);

        // Demonstrate mixed usage with regular drawText for dynamic content
        String timestamp = "Time: " + String(millis() / 1000) + "s";
        drawText(10, 140, timestamp.c_str(), M1Shield.CYAN, 1);
    }public:
    FlashStringDemo() : ContentScreen() {
        // Set title using FlashString - saves RAM
        setTitleF(F("Flash Memory Demo"));

        // Set button items using FlashString array - very memory efficient
        static const __FlashStringHelper* flashButtons[] = {
            F("Memory"),  // Stored in flash, not RAM
            F("Test"),
            F("Demo"),
            F("Exit")
        };
        setButtonItemsF(flashButtons, 4);
    }

    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_MENU) {
            // Change title dynamically using FlashString
            setTitleF(F("Menu Pressed!"));
        }
        if (action & BUTTON_RIGHT) {
            // Different button set using FlashString
            static const __FlashStringHelper* altButtons[] = {
                F("Home"),
                F("Settings")
            };
            setButtonItemsF(altButtons, 2);
        }
        return nullptr;
    }
};
```

**Memory Comparison:**

- **Regular methods**: All text stored in RAM (scarce resource)
  - `setTitle("text")`, `setButtonItems()`, `drawText()`
- **FlashString methods**: Text stored in flash memory (abundant)
  - `setTitleF(F("text"))`, `setButtonItemsF()`, `drawTextF()`
- **RAM savings**: Significant, especially with:
  - Multiple UI labels and status messages (`drawTextF`)
  - Menu items and button labels (`setButtonItemsF`)
  - Screen titles and headers (`setTitleF`)
- **Best practices**: Use FlashString for static text, regular methods for dynamic content

## Notification System Example

This example demonstrates the notification system for user feedback:

```cpp
class NotificationExampleScreen : public ContentScreen {
private:
    int _operationCount;
    unsigned long _lastOperation;

public:
    NotificationExampleScreen() : ContentScreen() {
        setTitleF(F("Notification Demo"));

        const char* buttons[] = {"Save", "Load", "Reset", "Exit"};
        setButtonItems(buttons, 4);

        _operationCount = 0;
        _lastOperation = 0;
    }

protected:
    void _drawContent() override {
        // Draw some content
        drawTextF(10, 10, F("Press buttons to see notifications:"), M1Shield.WHITE, 1);

        drawText(10, 30, "Operations completed: ", M1Shield.WHITE, 1);
        drawText(160, 30, String(_operationCount).c_str(), M1Shield.YELLOW, 1);

        if (isNotificationActive()) {
            drawTextF(10, 50, F("Notification is active"), M1Shield.GREEN, 1);
        } else {
            drawTextF(10, 50, F("No notification"), M1Shield.RED, 1);
        }
    }

public:
    void loop() override {
        // Update content periodically
        if (millis() - _lastOperation > 100) {
            refresh();
            _lastOperation = millis();
        }
    }

    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_LEFT) {
            // Save operation
            _operationCount++;
            notify("File saved successfully!", 2000);
        }
        else if (action & BUTTON_RIGHT) {
            // Load operation
            _operationCount++;
            notifyF(F("File loaded"), 3000);
        }
        else if (action & BUTTON_UP) {
            // Reset operation with warning
            _operationCount = 0;
            notify("System reset - all data cleared", 4000);
        }
        else if (action & BUTTON_DOWN) {
            // Manual dismiss
            if (isNotificationActive()) {
                dismissNotification();
                notify("Notification dismissed", 1500);
            } else {
                notify("No notification to dismiss", 2000);
            }
        }
        else if (action & BUTTON_MENU) {
            // Exit
            return nullptr; // Return to previous screen
        }

        return this; // Stay on this screen
    }
};
```

**Key Features Demonstrated:**

- **Success Messages**: Confirming save operations
- **Memory-Efficient Notifications**: Using `notifyF()` with FlashString
- **Warning Messages**: Reset confirmation with longer duration
- **Manual Control**: Dismissing notifications with button press
- **Status Checking**: Using `isNotificationActive()` to adapt UI
- **Automatic Expiration**: Different durations for different message types
