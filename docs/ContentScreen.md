# ContentScreen

`ContentScreen` is a [Screen](Screen.md) with a fixed layout: a header with the title, a content area that the derived class draws, a footer with labels or control hints, and a progress bar. Over that layout it shows notifications, alerts and confirmations, and it knows where the menu button leads back to. It is abstract: a sketch derives a class from it, implements `_drawContent()` and `actionTaken()`, creates the object with `new (std::nothrow)` and hands it to `M1Shield.setScreen()`. [MenuScreen](MenuScreen.md), [ButtonScreen](ButtonScreen.md), [ConsoleScreen](ConsoleScreen.md), [TextFileViewer](TextFileViewer.md) and [BinaryFileViewer](BinaryFileViewer.md) are built on it.

## Table of Contents

- [Constructor](#constructor)
- [Layout](#layout)
  - [Regions](#regions)
  - [Layout Getters](#layout-getters)
- [Drawing the Content](#drawing-the-content)
  - [virtual void _drawContent() = 0](#virtual-void-_drawcontent--0)
  - [Text](#text)
  - [Clearing](#clearing)
  - [Refreshing](#refreshing)
  - [Text That Has to Fit](#text-that-has-to-fit)
- [Secondary Content Area](#secondary-content-area)
- [Header](#header)
  - [const char *_getHeaderText(char *buffer, uint8_t size) const](#const-char-_getheadertextchar-buffer-uint8_t-size-const)
  - [ListPosition _getListPosition() const](#listposition-_getlistposition-const)
- [Footer](#footer)
  - [Labels](#labels)
  - [Control Hints](#control-hints)
- [Progress Bar](#progress-bar)
- [Notifications](#notifications)
- [Alerts and Confirmations](#alerts-and-confirmations)
  - [Alerts](#alerts)
  - [Confirmations](#confirmations)
  - [What Both Have in Common](#what-both-have-in-common)
- [Overlay Band](#overlay-band)
- [Error State](#error-state)
- [Back Navigation](#back-navigation)
- [Loop and Input](#loop-and-input)
- [Item Selection Helpers](#item-selection-helpers)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
ContentScreen();
~ContentScreen() override;
```

The constructor calls `Screen()` and starts the screen without labels, without a notification, without a back screen and with a progress value of 0. The destructor frees the labels, the text of a notification and of an error state, and hands a back context that no factory received to its free function (see [Back Navigation](#back-navigation)). It draws nothing, also for a screen that is deleted while it is open.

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
| 320x480 | 318 x 410            | 1, 36               |
| 320x240 | 318 x 170            | 1, 36               |
| 240x240 | 238 x 170            | 1, 36               |
| 320x170 | 318 x 114            | 1, 22               |
| 160x128 | 158 x 116            | 1, 10               |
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
- `_getHeaderTop()` is 0. `_getFooterHeight()` is 0 on a display without a footer. `ButtonScreen` overrides `_getFooterHeight()` for its higher footer, and `_getFooterTop()` follows from it. Every footer path asks `_getFooterHeight()`: a class that overrides it gets the footer of that height drawn, also on a small display, and with 0 a large display has no footer.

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
- Text whose position lies outside its area is not drawn, and nothing is drawn while the screen is not active. `drawText()` cannot reach the secondary area. The `drawSecondary...` forms draw nothing on a screen, or a display, without a secondary area. No text and an empty text draw nothing either, and leave the color, the size and the cursor of the display as they were.
- Only the position is tested. Text that starts inside the area and is longer than the rest of its row runs over the border and off the display. [`_drawTruncatedText()`](#text-that-has-to-fit) cuts text to a width.
- The text is one line. A line feed, `\n`, does not start the next line of the area: the driver goes on at the left edge of the panel, a line of the text size further down, over the border and, at the bottom, out of the area. `\r` is skipped. Draw text of several lines with one call per line.
- Only the pixels of the characters are drawn. Text that replaces other text needs the area cleared first.
- `drawTextF()` and `drawSecondaryTextF()` have the display read the text from flash. Nothing is copied to the heap.

```cpp
static uint16_t _visibleTextColor(uint16_t color, uint16_t background);
```

Protected. The color to draw text of `color` in on `background`, both raw RGB565, on the display being drawn. A 1-bit panel such as the SSD1306 lights a pixel for a color or leaves it dark, so text whose color comes out as the background does would not be seen: there it returns black or white, whichever reads on the background, as `rgb565TextColorOn(background, true)` picks it. Every other combination, and every color panel, gets `color` back. It is for a `_drawContent()` that paints its own background with colors the sketch sets: [TextFileViewer](TextFileViewer.md) passes its text color through it before `drawText()`, and [ConsoleScreen](ConsoleScreen.md) does the same for its text.

### Clearing

```cpp
void clearContentArea();
void clearSecondaryContentArea();
```

Fill the primary or the secondary content area with the background color, black. Inside `_drawContent()`, or any other render pass, they clear the area of the display that is being drawn and push nothing. Called from anywhere else, they clear it on every enabled display and push each one. On a display without a footer, a notification that is showing stands on the bottom of the primary area: `clearContentArea()` draws it again on top. They do nothing while the screen is not active.

```cpp
void _fillContentArea(uint16_t rawColor);
```

Protected. Fills the primary content area of the display being drawn with a color, given as raw RGB565 and converted for that display. It draws nothing else, not even a notification, and pushes nothing: it is for a `_drawContent()` that paints its own background, as the console and the viewers do, and for the methods above.

### Refreshing

```cpp
void _refreshContent();
void _drawMainContent();
void _drawScreen() override;
```

Protected.

- `_refreshContent()` draws both content areas and their borders again on every enabled display and pushes each one. Header, footer and progress bar stay as they are, with one exception: a [list position](#listposition-_getlistposition-const) in the header that is out of date is drawn again in the same pass, and so is the whole header after [`_invalidateHeader()`](#header). It is the call for a change that only affects the content. Nothing is cleared before `_drawContent()` runs. On a display without a footer, a notification that is showing is drawn again on top. Inside a render pass it draws on the display of that pass and pushes nothing.
- `_drawMainContent()` is the part of it that draws one display: the primary content, or the error state in its place, then the secondary content and the borders.
- `_drawScreen()` is `ContentScreen`'s implementation of the hook of [Screen](Screen.md#virtual-void-_drawscreen--0). It fills the display with the background and draws the header, the content areas, the footer or the notification in its place, and the progress bar. A derived class implements `_drawContent()` and leaves `_drawScreen()` alone.

`refresh()` of `Screen` draws everything again, the header with a changed title included.

### Text That Has to Fit

```cpp
void _drawTruncatedText(const char *text, uint16_t x0, uint16_t y, uint16_t availableWidth, uint8_t charWidth, bool centered);
void _drawTruncatedTextF(const __FlashStringHelper *text, uint16_t x0, uint16_t y, uint16_t availableWidth, uint8_t charWidth, bool centered);
void _drawCenteredText(const char *text, uint16_t x0, uint16_t y, uint16_t availableWidth, uint8_t charWidth);
char *_truncateText(const char *text, uint16_t availableWidth, uint8_t charWidth);
```

Protected. The header, the footer and the overlays fit their texts with these.

- `_drawTruncatedText()` draws `text` into a region that is `availableWidth` pixels wide and starts at `x0`, `y`. Unlike `drawText()`, the position is one **on the display**, not relative to the content area, and the color and the size are those set on `M1Shield.getGFX()` before the call. `charWidth` is the width of a character at that size, `uiCharWidth(size)`. Text that fits is drawn whole. Text that does not ends in `...`. With `centered` it is centered in the region, and otherwise it starts at the left edge. Where not even the dots fit, nothing is drawn from the left edge, and centered the characters that fit are drawn. Nothing is allocated. A line feed or a carriage return in the text is drawn as a space and counts as a character, so the text stays on its line; every other character is drawn as it is. The title in the header, the labels and hints of the footer, a notification, the answers of a confirmation, the message of an error state, the rows of a menu and the buttons of a [ButtonScreen](ButtonScreen.md) are drawn this way.
- `_drawTruncatedTextF()` draws a text from flash, `F("...")`, exactly as `_drawTruncatedText()` draws one from RAM. It measures and reads the text where it lies, so it allocates nothing either.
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
void _invalidateHeader();
void _setTitleFromPath(const char *path, const __FlashStringHelper *fallback);
```

The header shows the [title](Screen.md#title-management) of the screen, centered, in black on green. On a 1-bit panel, where the green is lit, the last row of the header stays dark, so that the header does not run into a lit selected row below it; the title keeps its place. `_drawHeader()`, protected, draws it on the display that is being drawn; `ContentScreen` calls it as part of the whole screen. A subclass does not call it to change what its header shows: it calls `_invalidateHeader()` and then `_refreshContent()`. A header drawn with `_drawHeader()` reaches only the display that is being drawn, and `_refreshContent()` does not know of it: it compares with what it drew last and leaves the headers of the other displays as they are.

`_invalidateHeader()`, protected, has the next `_refreshContent()` draw the whole header again on every display, in the same pass and push as the content. It draws nothing itself. A screen whose [`_getHeaderText()`](#const-char-_getheadertextchar-buffer-uint8_t-size-const) gives another text calls it before it refreshes its content, so that the text and a [list position](#listposition-_getlistposition-const) beside it are laid out together.

The title is drawn at the largest text size at which all of it fits the header line, from the size in the [table](#regions) down to 1. Each display decides for its own width, so one title can have size 3 on a 480 pixel wide display and size 2 on a 320 pixel wide one. Only a title that does not fit at size 1 is cut, and ends in `...`. The line is 4 pixels narrower than the display. Without a [list position](#listposition-_getlistposition-const), which takes room from it, it holds:

| Display | Characters at size 3 | At size 2   | At size 1 |
| ------- | -------------------- | ----------- | --------- |
| 480x320 | 26                   | 39          | 79        |
| 320x480 | 17                   | 26          | 52        |
| 320x240 | 17                   | 26          | 52        |
| 240x240 | 13                   | 19          | 39        |
| 320x170 | size 2 at most       | 26          | 52        |
| 160x128 | size 1 only          |             | 26        |
| 128x64  | size 1 only          |             | 20        |

A new title does not appear by itself on an open screen: call `refresh()` after `setTitle()`.

`_setTitleFromPath()`, protected, titles the screen with the name of the file a path names, without the folders that lead to it: `LEVEL2.ROM` for `/ROMS/LEVEL2.ROM`. A path that names no file, such as an empty one or one that ends in a slash, gives the screen the fallback title from flash instead. The two file viewers title themselves with it in their constructors.

### `const char *_getHeaderText(char *buffer, uint8_t size) const`

Protected, virtual. Returns the text the header shows. The default returns the title and does not use the buffer.

Override it in a screen whose header shows something other than its title. Build the text in `buffer` and return `buffer`; `size` is the room in it, the terminator included. That room is what fits the header of the display being drawn at text size 1 beside the [list position](#listposition-_getlistposition-const), where the header shows one, and never more than 80 bytes, so that a text that is too long can be shortened where it matters least. The header then shows the text like a title: at the largest size at which all of it fits, and cut at its end where it does not fit at size 1. Return `nullptr` or an empty text for an empty header. It is called every time a header is drawn, once for each display. `FileBrowser` overrides it to show the folder it is in, and calls `_invalidateHeader()` when it has moved to another one.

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

## Footer

The footer is 20 pixels high and shows text of size 1 in white on black. A small display has no footer: labels and hints are kept, but not shown there, except the hints of an [error state](#error-state), which stand under its message, and those a [FileBrowser](FileBrowser.md) shows under an empty top folder and a [BinaryFileViewer](BinaryFileViewer.md#footer-hints) under the note of an empty file. "Without a footer" means a footer height of 0: that is every small display, unless a class overrides [`_getFooterHeight()`](#layout-getters).

What the footer shows is decided by the first of these that applies:

1. A [notification](#notifications), while one is showing.
2. The labels of the sketch, once `setButtonItems()`, `setButtonItemsF()` or `clearButtonItems()` was called. The footer is the sketch's from then on, also when it has no labels, until `restoreFooterHints()` hands it back.
3. The [control hints](#control-hints) of the screen. `ContentScreen` itself has none, so the footer of a class that sets neither is empty.

### Labels

```cpp
void setButtonItems(const char *const *buttonItems, uint8_t buttonItemCount);
void setButtonItems(const String *buttonItems, uint8_t buttonItemCount);
void setButtonItemsF(const __FlashStringHelper *const *buttonItems, uint8_t buttonItemCount);
void setButtonItems(decltype(nullptr), uint8_t buttonItemCount);
void clearButtonItems();
void restoreFooterHints();

uint8_t _getButtonItemCount() const;
const char *_getButtonItem(uint8_t index) const;
```

- `setButtonItems()` and `setButtonItemsF()` replace the labels with copies of the texts of an array: C-strings, Arduino `String` objects or texts from flash. The array itself is not kept. A `String` without text, one made from `nullptr` or one out of memory, leaves its label empty, as `nullptr` does, and the call logs one error that says a `String` argument has no text. The labels are only text: they say what the buttons of the shield do on this screen, and it is `actionTaken()` that makes them true. [ButtonScreen](ButtonScreen.md) is the class with labels that can be selected.
- A `nullptr` or an empty text in the array leaves its place in the row without a label. An array of `nullptr`, or a count of 0, leaves the footer without labels, and so does `nullptr` in place of the array: the `decltype(nullptr)` form keeps that call from being ambiguous between the array forms.
- `clearButtonItems()` frees the labels and leaves the footer empty.
- `restoreFooterHints()` frees the labels and hands the footer back to the [control hints](#control-hints) of the screen, which it shows from then on as before any label was set, such as `[S] Open` and `[M] Back` on a `FileBrowser`: for a screen that shows labels of its own for a while, during a mode, and its hints after it. On a [ButtonScreen](ButtonScreen.md), which has no hints, it empties the bar, as `clearButtonItems()` does.
- `_getButtonItemCount()` and `_getButtonItem()`, protected, return the number of labels and the text of one of them. `_getButtonItem()` returns `nullptr` for an index without a label.

The labels are spread across the width, each centered at the same distance from its neighbors. Labels that would run into each other or off the display that way share the width in equal slots instead, and a label wider than its slot is cut and ends in `...`. Labels that would stand less than half a character apart take equal slots as well, where each fits its slot whole; where one would not, they stay where they are, whole. Each call draws the footer again on an open screen. A label for which there is no memory is left out, and an error is logged.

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
| `UI_HINT_UP`     | `[M] Up`      | Menu goes to the folder above                       |
| `UI_HINT_MOVE`   | `[^v] Move`   | Up and Down move the selection                      |
| `UI_HINT_PAGE`   | `[^v] Page`   | Up and Down turn the page                           |
| `UI_HINT_REREAD` | `[^v] Retry`  | Up and Down read again a file that has no page      |
| `UI_HINT_SCROLL` | `[<>] Scroll` | Left and Right scroll the text sideways             |
| `UI_HINT_ENDS`   | `[<>] Ends`   | Left goes to the first page and Right to the last   |
| `UI_HINT_SELECT` | `[S] Select`  | Select activates the selected item                  |
| `UI_HINT_OPEN`   | `[S] Open`    | Select opens the selected file or folder            |
| `UI_HINT_RETRY`  | `[S] Retry`   | Select reads the card or the file again             |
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
- `_drawFooterHints()` draws the footer: the labels where the sketch set or cleared them, and otherwise the hints given, in the order of the table and at most `UI_HINT_ROW_COUNT` of them. A display that is `UI_HINT_FULL_WIDTH` pixels wide or wider shows them in full; a narrower one shows the compact form without the space, `[M]Back`. `UI_HINT_ROW_SIZE` is the size of the buffer the row is built in. On a display without a footer it draws the line of hints under the message of an error state again when the hints changed.
- `_syncFooterHints()` draws the footer again on every display, unless these are the hints it was last drawn for. A screen calls it where its state may have changed without the screen being drawn. It leaves a footer with labels of the sketch alone, and one that a notification covers. On a display without a footer it draws the line of hints under the message of an error state again, through `_drawFooter()`, where the hints the screen shows differ from those the line was drawn with. It does so also while the sketch's labels are set or a notification shows, as `_drawFooterHints()` does.
- `_refreshFooter()` draws the footer, or the notification in its place, again on every enabled display and pushes each one. On a display without a footer it draws the line of hints under an error state again where its hints changed, also beside another display and while a notification shows, which it then draws again over the bottom rows.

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

## Progress Bar

```cpp
void setProgressValue(int value);
uint8_t getProgressValue() const;
void _drawProgressBar();
```

The band at the bottom of the display is a progress bar. `setProgressValue()` sets how much of its width is filled, from 0 for nothing to 100 for all of it; a value outside of that range is taken as the nearest end. On an open screen the bar is drawn again at once, on every display. `getProgressValue()` returns the value, and `_drawProgressBar()`, protected, draws the bar on the display that is being drawn.

The filled part is the width of the display times the value, divided by 100 and rounded down, on a display of any width. The band is kept free at every value, 0 included, so nothing moves when a bar appears. It is yellow on black and 10 pixels high. A small display shows a white line of one pixel in a band of 2.

```cpp
void showProgress(ContentScreen &screen, uint32_t done, uint32_t total) {
    screen.setProgressValue(total == 0 ? 0 : (int)(done * 100 / total));
}
```

## Notifications

```cpp
void notify(const char *text, unsigned long durationMs = 3000, uint16_t backgroundColor = UI_COLOR_NOTIFICATION_BG);
void notify(String text, unsigned long durationMs = 3000, uint16_t backgroundColor = UI_COLOR_NOTIFICATION_BG);
void notifyF(const __FlashStringHelper *text, unsigned long durationMs = 3000, uint16_t backgroundColor = UI_COLOR_NOTIFICATION_BG);
bool isNotificationActive() const;
void dismissNotification();
```

A notification is a line of text that takes the place of the footer for a while. The call returns at once and the screen goes on working.

- `text`: one line, centered, on the line where a dialog of one line has its text. It is not wrapped: a text that is wider than the display ends in `...`, and a line feed or a carriage return shows as a space. `nullptr` shows nothing, and so does a `String` without text, as one that found no memory, which logs an error that says so. The screen keeps a copy until the notification ends.
- `durationMs`: how long it stays, 3 seconds by default.
- `backgroundColor`: raw RGB565. The default, `UI_COLOR_NOTIFICATION_BG`, is yellow (`0xFFE0`). The text is black on a light background and white on a dark one, so any color can be passed; on a monochrome display it is whichever of the two the background is not.

How it behaves:

- A new notification replaces the one that is showing. `isNotificationActive()` tells whether one is.
- It ends when `ContentScreen::loop()` finds its time up, which it checks about every 200 ms through [`_expireNotification()`](#overlay-band). **A class that overrides `loop()` has to call `ContentScreen::loop()`**, or its notifications stay forever. `dismissNotification()` ends it at once, and so does an alert or a confirmation.
- When it ends, the footer is drawn again.
- The text has size 2, and size 1 on a small display. On a display without a footer, which is every small display except under a [`ButtonScreen`](ButtonScreen.md), it takes the bottom 10 rows of the content area; when it ends, those rows are drawn again by [`_restoreOverlayContent()`](#overlay-band).
- Every notification that is shown is logged with its text, at the info level, except one that says "Out of memory" while less than 800 bytes are free between the heap and the stack: the library shows that text right after an allocation failed, and its line is skipped then without being counted. Without memory for the copy the new text is not shown, and only an error is logged; a notification that is showing stays, with the time it has left. `notifyF()` reads its text from flash straight into the copy that is kept.

```cpp
void reportSaved(ContentScreen &screen, bool saved) {
    if (saved) {
        screen.notifyF(F("File saved")); // Yellow, 3 seconds
    } else {
        screen.notifyF(F("Card is full"), 5000, 0xF800); // Red, 5 seconds
    }
}
```

## Alerts and Confirmations

### Alerts

```cpp
void alert(const char *text);
void alert(String text);
void alertF(const __FlashStringHelper *text);
```

Show a message in black on cyan and wait until it is acknowledged. The message is centered in the band, with no marker beside it, since no single button is the one to press. **Any of the seven buttons acknowledges it**: Menu, Select, Left, Right, Up, Down and the push button of the joystick. The directions of the joystick do not, so that a nudge of the stick cannot dismiss it unread.

### Confirmations

```cpp
enum ConfirmResult { CONFIRM_LEFT, CONFIRM_RIGHT };

ConfirmResult confirm(const char *text, const char *leftText = "Cancel", const char *rightText = "OK");
ConfirmResult confirm(String text, String leftText = "Cancel", String rightText = "OK");
ConfirmResult confirmF(const __FlashStringHelper *text);
ConfirmResult confirmF(const __FlashStringHelper *text, const __FlashStringHelper *leftText, const __FlashStringHelper *rightText);
```

Show a question in black on magenta with two answers, `<leftText` at the left edge and `rightText>` at the right one, and wait for one of them.

| Button                                                               | Result                 |
| -------------------------------------------------------------------- | ---------------------- |
| Left, Menu, the joystick to the left                                 | `CONFIRM_LEFT`         |
| Right, Select, the push of the joystick, the joystick to the right   | `CONFIRM_RIGHT`        |
| Left or Menu together with Right, Select or the push                 | `CONFIRM_LEFT`         |
| Up, Down, the joystick straight up or down                           | None: the dialog stays |

Menu, the back key, gives the safe answer, and the push of the joystick counts as Select, as it does in a menu and in an alert. The push answers also while the joystick is not active.

The stick answers toward the label it is pushed to, and only while the joystick is active. To the left is any direction on the left side of the center, `UP_LEFT` and `DOWN_LEFT` among them, and to the right likewise. Only a direction the stick newly enters answers, as `M1Shield.wasJoystickMoved()` reads it: one that was held as the dialog opened answers only after the stick has been at the center. One push answers once, also when it turns into the diagonal beside its direction on the way. A push that starts straight up or down answers when it leans into the diagonal beside it, at the lean, by the side it leans to; straight up or down alone does not.

`confirmF()` with the message alone has the answers "Cancel" and "OK", like the other two forms. With answers of its own all three arguments are texts from flash.

A confirmation that cannot be shown returns `CONFIRM_LEFT`, so put the answer that changes nothing on the left.

```cpp
class EraseScreen : public ContentScreen {
protected:
    void _drawContent() override {
        clearContentArea();
        drawTextF(4, 4, F("Select erases the file"), 0xFFFF);
    }

public:
    EraseScreen() : ContentScreen() {
        setTitleF(F("Erase"));
    }

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_SELECT) {
            if (confirmF(F("Erase the file?"), F("Keep"), F("Erase")) == CONFIRM_RIGHT) {
                // Erase it here
                alertF(F("The file was erased"));
            }
        }
        return _handleBackAction(action);
    }
};
```

### What Both Have in Common

- **They block.** The call returns when the dialog is answered. Until then nothing else runs: not `M1Shield.loop()`, not the `loop()` of the screen, no notification ends and no console page is turned. The buttons, and for a confirmation the joystick, are polled every 10 ms.
- **They need an open screen.** On a screen that is not active, and for a `nullptr` text, `alert()` returns at once without showing anything and `confirm()` returns `CONFIRM_LEFT`. So does `confirmF()` for a `nullptr` text, and when there is no memory for the copies of its texts. `alertF()` likewise shows nothing when there is no memory for the copy of its text. A label that is `nullptr` is no label, in `confirmF()` as in `confirm()`: the dialog shows nothing at that end. A `String` without text, as one that found no memory or one made from `nullptr`, which the board cannot tell apart, counts as `nullptr`, for the message and for each label, and one error in the log says that a `String` argument has no text; it is skipped, and counted, while less than 800 bytes are free between the heap and the stack. Do not call them from a constructor.
- **A held button does not answer.** A press counts once: the button that opened the dialog answers it only after it was let go and pressed again. The joystick held to one side as a confirmation opens answers it only after it has been at the center and is pushed again. A button that a confirmation does not listen to, Up or Down, is not polled either; if it is still held when the dialog is answered, the screen gets it in `actionTaken()` afterwards. A Menu press during a confirmation is its answer and does not reach `actionTaken()` afterwards. A button, or a direction of the joystick, that is held as the dialog opens or as it is answered is not repeated afterwards: it sends nothing more until it has been let go, the joystick until it has been at the center, as after a change of screens. A dialog opened from outside `M1Shield.loop()`, as from `setup()`, knows only what the inputs were last read as: a button that went down since then, such as one held while the board resets, answers it ([Input Timing](M1Shield.md#input-timing)).
- **Long messages are wrapped.** The dialog takes the place of the footer. A message breaks at spaces and at `\n`, also at the `\r\n` of a text from a file, and a word longer than a line is split. Every further line makes the dialog higher by a line of text, upward over the content, at most up to the top of the content area. A message that needs more lines than that is drawn in size 1 where the dialog has size 2, and ends in `...` on its last line when it still does not fit. The message of a confirmation stands between the two answers when it fits there on one line; otherwise it has rows of its own above them. Answers that are together wider than the display are cut and end in `...`.
- **What they covered comes back.** A notification that is showing is ended first. When the dialog is answered, the footer is drawn again, and so are the rows of the content area it rose over, by [`_restoreOverlayContent()`](#overlay-band).
- **Size and memory.** The text has size 2, and size 1 on a small display. On a display without a footer, which is every small display except under a `ButtonScreen`, the dialog starts at the bottom of the content area. The C-string forms allocate nothing. The flash forms hold copies of their texts on the heap while the dialog is shown. The `String` forms make no copy of their own: they hold the `String` objects they take by value, whose texts are on the heap, and a `String` variable passed to them is copied for the call.
- **They are logged**, when they are shown and when they are answered, and as an error when they cannot be shown: on a screen that is not open, and for `alertF()` and `confirmF()` when there is no memory for the copies of their texts, a line that is skipped, and counted, while less than 800 bytes are free between the heap and the stack. Such a line says that the text is not shown, and that of `confirm()` and `confirmF()` ends in `; the left choice is answered`, the answer the call returns. A `nullptr` text is not logged. The answer is logged after what the dialog covered has come back, so that a log on the screen itself, a `LoggerScreen` through its adapter, does not print into the dialog.

## Overlay Band

```cpp
uint16_t _getOverlayTop() const;
uint16_t _getOverlayHeight() const;
uint8_t _getOverlayTextSize() const;
void _drawOverlayBand(uint16_t top, uint16_t height, uint16_t backgroundColor, uint16_t textColor, uint8_t textSize);
void _restoreOverlayBand();
void _expireNotification();
virtual void _restoreOverlayContent(uint16_t top, uint16_t height);
uint16_t _pollButtons(uint16_t buttons);
uint16_t _pollStickSide();
```

Protected. Notifications and dialogs draw into the overlay band, and a derived class can show a band of its own with the same helpers, as `ConsoleScreen` does for its paging prompt.

- `_getOverlayTop()` and `_getOverlayHeight()` describe the band on the display that is being drawn. It is the footer. A display without a footer lends it the bottom 10 rows of the primary content area instead.
- `_getOverlayTextSize()` is the text size the band carries: 2, and 1 on a small display.
- `_drawOverlayBand()` fills a band across the full width of the display that is being drawn and sets the color and the size of the text that follows. The colors are raw RGB565 and are converted here. The rectangle is an argument, so a band can be higher than the overlay band. Nothing is pushed.
- `_restoreOverlayBand()` puts back what the overlay band covered, on every enabled display, and pushes each one: the footer, or on a display without one the rows of the content area, which are cleared and then drawn by `_restoreOverlayContent()`. A notification that is showing keeps the band and is drawn again in it. It does nothing while the screen is not active.
- `_expireNotification()` ends a notification whose time is up and puts back what it covered, with `_restoreOverlayBand()`. It looks at most every 200 ms. `loop()` calls it; a screen that waits in a loop of its own calls it there, so that a notification ends on time while it waits. `ConsoleScreen` does so while `print()` waits for a page to be turned.
- `_restoreOverlayContent()` draws again what a band covered of the primary content area. `ContentScreen` calls it inside a render pass after it has cleared those rows, `height` of them from `top` down, across the display. The default draws the primary content, or the error state in its place; the secondary content and the borders follow by themselves. Override it in a screen that cannot draw its content a second time. `ConsoleScreen` does: it keeps no copy of its text, so it only fills the rows it is given.
- `_pollButtons()` polls the buttons named by their `ActionTaken` bits once each and returns the bits of those that were pressed; `BUTTON_ANY` names all seven. A press counts once however long the button is held. A press that is polled here is taken: `M1Shield.loop()` does not send it to `actionTaken()` as well. A wait of a screen's own calls `M1Shield.dropHeldInput()` as it begins and as it ends, as `alert()`, `confirm()` and the console page do, so that a button held through it is not repeated to `actionTaken()` afterwards, see [Input Timing](M1Shield.md#input-timing); one that draws over the band ends a notification that shows first, with `dismissNotification()`.
- `_pollStickSide()` polls the joystick once, as `M1Shield.wasJoystickMoved()` does, and says on which side of the center a direction it has newly entered lies: `JOYSTICK_LEFT` for `LEFT`, `UP_LEFT` and `DOWN_LEFT`, `JOYSTICK_RIGHT` for the three on the right, and 0 for straight up or down, for none, and always while the joystick is not active. A direction with a side is taken, as a polled press is: nothing more comes until the stick has been at the center, and a direction `M1Shield.loop()` has sent already gives none while the stick stays in it. Straight up or down is not taken, so that a push that leans from it into the diagonal beside it gives that side at the lean; `M1Shield.loop()` and `wasJoystickMoved()` take such a direction as taken, so nothing of it reaches the screen afterwards. `confirm()` and the paging prompt of `ConsoleScreen` read the stick through it.

```cpp
class PromptScreen : public ContentScreen
{
private:
    // Shows a band of its own and waits for Select, as alert() does: a
    // notification that shows is ended first, and a button or a direction
    // held as the wait begins or ends is not repeated to the screen afterwards
    void _waitForSelect()
    {
        dismissNotification();

        M1Shield.renderAll([this]
        {
            const uint8_t size = _getOverlayTextSize();
            const uint16_t top = _getOverlayTop();
            const uint16_t height = _getOverlayHeight();

            _drawOverlayBand(top, height, 0x07FF, 0x0000, size);
            _drawCenteredText("Press Select", 4, top + (height - uiCharHeight(size)) / 2,
                              M1Shield.getScreenWidth() - 8, uiCharWidth(size));
            M1Shield.display();
        });

        M1Shield.dropHeldInput();
        while (_pollButtons(BUTTON_SELECT) == 0)
        {
            delay(10);
        }
        M1Shield.dropHeldInput();

        _restoreOverlayBand();
    }

protected:
    void _drawContent() override
    {
        clearContentArea();
    }

public:
    PromptScreen() : ContentScreen() {}

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override
    {
        if (action & BUTTON_DOWN)
        {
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
void _setErrorState(decltype(nullptr));
void _clearErrorState();
bool _hasErrorState() const;
void _drawContentMessage(const char *message);
void _drawContentMessage(const __FlashStringHelper *message);
void _drawContentMessage(decltype(nullptr));
```

Protected. A screen that is open and cannot show its content, because a card is missing or a file cannot be read, shows a message in place of it and stays open.

- `_setErrorState()` shows `message` centered in the primary content area, across and up and down as the dialogs center their text, on one line that is cut with `...` where it is too long, in size 2 (size 1 on a small display). `_drawContent()` is not called while it stands, and the header shows no list position. On a display without a footer, the hints the footer would show, those that leave the error state such as `[S] Retry` and `[M] Back`, stand one line under the message, in their compact form and in size 1, where the area has room for them; they follow when the hints change, on every display and also while a notification shows. A hint is never cut: as many whole hints as the line holds stand on it, and the rest on a second centred line under it, where the area has room, as on 128x64 (rows 52 to 60) and 160x128. Where the lines do not hold them all, as on 128x64 while a notification takes those rows, hints are left out whole, those that help least first: `[S]Auto`, `[<>]Scroll`, `[<>]Ends`, `[S]Select`, `[S]Open`, `[^v]Move`, `[^v]Page`; `[M]Back`, `[M]Up`, `[^v]Retry` and `[S]Retry` are kept to the last. An open screen is drawn again at once, and the log gets one warning with the message that is shown: where there is no memory for the copy of a message from RAM, "Out of memory" takes its place, and an error about the copy comes before the warning. The warning for "Out of memory" is skipped while less than `ALLOC_FAILURE_LOG_STACK` (800) bytes are free between the heap and the stack (see [ILogger](ILogger.md#notes)).
- The flash form keeps the pointer it is given. The C-string and `String` forms keep a copy, so that a message built at run time can be shown; without memory for the copy a fixed message from flash says so instead. `nullptr` clears the error state, as a null C string does, and so does a `String` without text, as one that found no memory or one made from `nullptr`, which logs an error that says so. The `decltype(nullptr)` form keeps a call with `nullptr` from being ambiguous between the three others.
- `_clearErrorState()` brings the content back and frees the copy. `_hasErrorState()` tells whether a message is showing.
- `_drawContentMessage()` clears the primary content area of the display being drawn and draws `message` the way an error is shown: same place, color and size. Call it from `_drawContent()` while the screen has nothing to show that is not an error, such as a list without entries or content that is still being read. It sets no state, and `_hasErrorState()` stays as it is. The flash form draws an `F()` text or a text of `UITexts.h` from where it lies, without a copy on the stack. `nullptr` clears the area and draws no text, as a null C string does; the `decltype(nullptr)` form keeps that call from being ambiguous between the other two. The menu, the file browser and the viewers draw their notes with the flash form.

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

## Back Navigation

```cpp
typedef Screen *(*BackScreenFactory)(void *context);
typedef void (*BackScreenContextFree)(void *context);

void setBackScreen(BackScreenFactory factory, void *context = nullptr, BackScreenContextFree freeContext = nullptr);
bool hasBackScreen() const;

Screen *_handleBackAction(ActionTaken action);
bool _beginAction(ActionTaken action, Screen *&result);
void _releaseBackScreen(BackScreenFactory &factory, void *&context, BackScreenContextFree &freeContext);
```

`ITEM_INDEX_BACK` (-1) is the index with which `MenuScreen` and `ButtonScreen` ask their subclass for a screen when the menu button is pressed and no back screen is set.

A screen can be told where the menu button leads back to. The destination is a function that builds a screen, not a pointer to one: `M1Shield` deletes the screen it leaves, so the screen to go back to no longer exists and has to be built again.

**What Menu does.** `ContentScreen` handles no input itself; `actionTaken()` belongs to the derived class. The screens of the library build the back screen when Menu is pressed and one is set: `MenuScreen`, `ButtonScreen`, `FileBrowser`, `ConsoleScreen`, `LoggerScreen`, `TextFileViewer` and `BinaryFileViewer`. Those that show control hints name `[M] Back` only while one is set. What Menu does without a back screen is on the page of each class. A class of your own returns `_handleBackAction(action)` from its `actionTaken()`.

- `setBackScreen()` sets the function that builds the back screen. `setBackScreen(nullptr)` removes it. The footer is drawn again when that changes whether there is one.
- `hasBackScreen()` returns whether one is set.
- `factory` returns the new screen, or `nullptr` to stay; `new (std::nothrow)` returns that without memory.
- `context` is optional: whatever the factory needs to build the screen as it was. `freeContext` is optional as well and releases a context that no factory received.

**Who owns the context:**

- The screen owns it from the call on.
- When Menu is pressed, the factory receives it and owns it from then on: it uses it up or releases it, also when it returns `nullptr`. The screen forgets a destination that had a context, so a context reaches its factory once. When such a factory returns `nullptr`, the screen has no way back any more: its footer drops the Menu hint, and a notification says "Out of memory", since the factories of the library fail only for want of memory. The failure is logged as an error.
- When the screen is destroyed or given another destination before that, it passes the context to `freeContext`.
- A destination without a context stays set, and its factory runs again on every press. Its `nullptr` keeps the screen without a failure: it is logged at the debug level, `ContentScreen[<title>]: _handleBackAction(): the back screen was not created; this screen stays`, and skipped, not counted, while less than 800 bytes are free between the heap and the stack, as such a factory may have found no memory.

For a derived class, all protected:

- `_handleBackAction()` returns the screen the factory built when `action` has `BUTTON_MENU` and a back screen is set, and `nullptr` otherwise.
- `_beginAction()` begins an `actionTaken()` whose Menu only leads back. It returns `false` when the screen is not active, or when Menu was pressed and the back screen was built; `result` is then what `actionTaken()` has to return. It returns `true` when the input is the screen's to handle, Menu included where no back screen is set or its factory returned `nullptr`.
- `_releaseBackScreen()` hands the destination to the caller and makes the screen forget it; the caller owns the context from then on. `FileBrowser` passes its own destination on to a file viewer with it.

```cpp
Screen *backToOverview(void *context);
Screen *backToOverviewAt(void *context);
void freeSelection(void *context);

class DetailScreen : public ContentScreen {
protected:
    void _drawContent() override {
        clearContentArea();
        drawTextF(4, 4, F("Details"), 0xFFFF);
    }

    void _drawFooter() override {
        _drawFooterHints(backHint(hasBackScreen()));
    }

public:
    DetailScreen() : ContentScreen() {}

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        return _handleBackAction(action); // Menu builds the overview again
    }
};

class OverviewScreen : public ContentScreen {
private:
    uint8_t _selected;

protected:
    void _drawContent() override {
        clearContentArea();
        drawText(4, 4, String(F("Entry ")) + _selected, 0xFFFF);
    }

public:
    explicit OverviewScreen(uint8_t selected = 0) : ContentScreen(), _selected(selected) {}

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & DOWN_ANY) {
            _selected++;
            _refreshContent();
        }

        if (action & BUTTON_SELECT) {
            DetailScreen *detail = new (std::nothrow) DetailScreen();
            if (detail != nullptr) {
                // Menu on the detail screen builds an overview with the same entry
                detail->setBackScreen(backToOverviewAt, new (std::nothrow) uint8_t(_selected), freeSelection);
            }
            return detail;
        }

        if (action & BUTTON_RIGHT) {
            DetailScreen *detail = new (std::nothrow) DetailScreen();
            if (detail != nullptr) {
                detail->setBackScreen(backToOverview); // No context: a fresh overview
            }
            return detail;
        }

        return nullptr;
    }
};

Screen *backToOverview(void *context) {
    return new (std::nothrow) OverviewScreen();
}

// The factory owns the context once it is called, so it releases it
Screen *backToOverviewAt(void *context) {
    uint8_t *selected = static_cast<uint8_t *>(context);
    Screen *overview = new (std::nothrow) OverviewScreen(selected != nullptr ? *selected : 0);

    delete selected;
    return overview;
}

// Called instead when the detail screen goes away without Menu having been pressed
void freeSelection(void *context) {
    delete static_cast<uint8_t *>(context);
}
```

## Loop and Input

```cpp
void loop() override;
Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override = 0;
```

- `loop()` ends a notification whose time is up, and notes the return of the joystick to the center, which ends a push for [`_itemStepOf()`](#item-selection-helpers). A class that overrides it calls `ContentScreen::loop()` first.
- `actionTaken()` stays pure virtual: every derived class implements it, as described for [Screen](Screen.md#input).

```cpp
class BlinkScreen : public ContentScreen {
private:
    unsigned long _lastBlink;
    bool _lit;

protected:
    void _drawContent() override {
        clearContentArea();
        drawTextF(4, 4, _lit ? F("On") : F("Off"), 0xFFFF);
    }

public:
    BlinkScreen() : ContentScreen(), _lastBlink(0), _lit(false) {}

    void loop() override {
        ContentScreen::loop(); // Parent first: it ends notifications

        if (millis() - _lastBlink >= 500) {
            _lastBlink = millis();
            _lit = !_lit;
            _refreshContent();
        }
    }

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        return _handleBackAction(action);
    }
};
```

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

struct ItemStep
{
    ItemAction action;
    uint8_t index;
};
ItemStep _itemStepOf(ActionTaken action, int8_t offsetX, int8_t offsetY, bool vertical, uint8_t selected, uint8_t itemCount) const;

static bool _confirmAnswerOf(uint16_t pressed, ConfirmResult &result);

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
- `_itemStepOf()` is `_itemActionOf()` checked against a list of `itemCount` items whose selected item is `selected`, and says which item the input concerns. `ITEM_ACTION_ACTIVATE` comes only for a selected item that can be selected, with its index. `ITEM_ACTION_PREVIOUS` and `ITEM_ACTION_NEXT` carry the item the selection steps to, as `_stepEnabledItem()` finds it. An activation or a move that has no item to go to is `ITEM_ACTION_NONE`, and `ITEM_ACTION_BACK` comes as it is, with the selected index. A push of the joystick that leans a little off an axis turns from a straight direction to the diagonal beside it, or back, and `M1Shield.loop()` sends each turn: within one push such a turn counts as no input, so that one push moves the selection once. A direction held on, which repeats, counts, and so does every push that follows the return of the stick to the center, which `loop()` notes. `actionTaken()` of `MenuScreen` and of `ButtonScreen` is a switch over it.
- `_confirmAnswerOf()` says what the buttons pressed in one poll, by their bits of `ActionTaken`, answer a confirmation, as `confirm()` reads them: `CONFIRM_LEFT` for Left or Menu, also with another button; else `CONFIRM_RIGHT` for Right, Select or the push of the joystick. It returns `false`, with `result` untouched, when none of them is among the bits.
- `_flashTextOrLog()` returns `copy`, the copy that was made of a text from flash. When there was no memory for it and `copy` is `nullptr`, it logs `failureFormat` as an error; that format has one `%s`, for the title of the screen. A screen logs the first such failure and no later one, because a draw path comes back with every frame.

## Notes

- **Colors**: The drawing methods of this class take raw RGB565 and convert it themselves. Only code that draws through `M1Shield.getGFX()` directly calls `M1Shield.convertColor()`.
- **Blocking**: `alert()` and `confirm()` hold the sketch until a button is pressed. Only interrupts run in between.
- **Memory**: A `ContentScreen` object by itself takes 46 bytes, as the compiler counts them. The title, each label, the text of a notification and the copy of an error message are on the heap, each with its length plus one byte; the labels take two bytes more each for their list. `alertF()` and `confirmF()` copy their texts to the heap for the time of the call. Drawing takes nothing from the heap: `drawTextF()`, an error message from flash and the flash forms of the menu and the buttons are read where they lie.
- **Stack**: Drawing the header takes a buffer of 80 bytes on the stack for the text a subclass may build, and drawing the footer one of 40 for the hints. Both are read from the code, not measured.
- **Several displays**: Every method that draws from outside a render pass draws on every enabled display. The layout is worked out for each display, so a 128x64 OLED beside a 320x240 panel shows the same screen with a lower header, and without a footer, which every small display lacks except under a `ButtonScreen`.
- **Small displays**: Without a footer there are no labels and no hints, but for the hints under the message of an error state, and under an empty top folder of a `FileBrowser` and the empty-file note of a `BinaryFileViewer`, and notifications and dialogs cover the bottom of the content.

## Example

A screen that reads a value once a second, with a status line in a secondary content area. Select asks before it resets the count, and Menu is announced in the footer only when it leads back.

```cpp
#include <new>
#include <M1Shield.h>
#include <ContentScreen.h>
#include <utils.h> // backHint()

// The provider of your panel; DisplayProvider.md lists them all
#include <Display_ST7789_320x240.h>
Display_ST7789_320x240 displayProvider;
// #include <Display_SSD1306.h>
// Display_SSD1306 displayProvider;

class SampleScreen : public ContentScreen {
private:
    uint16_t _samples;
    uint16_t _value;
    unsigned long _lastSample;

protected:
    void _drawContent() override {
        clearContentArea();
        drawTextF(4, 4, F("Cassette output"), 0xFFFF);
        drawText(4, 18, String(_value), 0xFFE0, isSmallDisplay() ? 2 : 3);
    }

    void _drawSecondaryContent() override {
        clearSecondaryContentArea();
        drawSecondaryText(4, 4, String(F("Samples: ")) + _samples, 0x07FF);
    }

    uint16_t _getSecondaryContentHeight() const override {
        return 16;
    }

    void _drawFooter() override {
        _drawFooterHints(backHint(hasBackScreen()) | uiHintBit(UI_HINT_SELECT));
    }

public:
    SampleScreen() : ContentScreen(), _samples(0), _value(0), _lastSample(0) {
        setTitleF(F("Sampler"));
    }

    void loop() override {
        ContentScreen::loop(); // Parent first: it ends notifications

        if (millis() - _lastSample >= 1000) {
            _lastSample = millis();
            _value = M1Shield.readCassetteOut();
            _samples++;
            setProgressValue(_samples % 101);
            _refreshContent();
        }
    }

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_SELECT) {
            if (confirmF(F("Reset the count?"), F("Keep"), F("Reset")) == CONFIRM_RIGHT) {
                _samples = 0;
                _refreshContent();
                notifyF(F("Count reset"), 2000, 0x07E0);
            }
        }
        return _handleBackAction(action);
    }
};

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }

    if (!M1Shield.setScreen(new (std::nothrow) SampleScreen())) {
        Serial.println(F("Screen failed to open"));
    }
}

void loop() {
    M1Shield.loop();
}
```

## See Also

- [Screen](Screen.md) - the lifecycle, the input flags and the title
- [M1Shield](M1Shield.md) - `setScreen()`, `renderAll()` and the buttons
- [MenuScreen](MenuScreen.md) - a list of items built on this class
- [ButtonScreen](ButtonScreen.md) - a footer of buttons that can be selected
- [ConsoleScreen](ConsoleScreen.md) - text output in the content area
- [FileBrowser](FileBrowser.md) - uses the header text and the back navigation of this class
- [RenderTarget](RenderTarget.md) - the displays a screen is drawn to
