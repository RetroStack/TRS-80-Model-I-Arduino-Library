# MenuScreen

`MenuScreen` is a [ContentScreen](ContentScreen.md) that shows a list of items, one row each, moves a selection through them and activates the selected one. It is abstract: a sketch derives a class from it, sets the items in the constructor and says in [`_getSelectedMenuItemScreen()`](#virtual-screen-_getselectedmenuitemscreenint-index--0) what an item does. The menu is created with `new (std::nothrow)` and handed to `M1Shield.setScreen()`, which owns it from then on. What a menu inherits, the title, the notifications and dialogs, the progress bar and `setBackScreen()`, is described with [ContentScreen](ContentScreen.md) and [Screen](Screen.md).

## Table of Contents

- [Constructor](#constructor)
- [Menu Items](#menu-items)
  - [Setting the Items](#setting-the-items)
  - [What an Entry Becomes](#what-an-entry-becomes)
  - [void clearMenuItems()](#void-clearmenuitems)
  - [void refreshMenu()](#void-refreshmenu)
- [Selection and Input](#selection-and-input)
- [Hooks](#hooks)
  - [virtual Screen \*\_getSelectedMenuItemScreen(int index) = 0](#virtual-screen-_getselectedmenuitemscreenint-index--0)
  - [Config Values](#config-values)
  - [virtual bool \_isMenuItemEnabled(uint8_t index) const](#virtual-bool-_ismenuitemenableduint8_t-index-const)
- [Pages](#pages)
  - [Position in the Header](#position-in-the-header)
- [Footer Hints](#footer-hints)
- [Protected Members](#protected-members)
- [Notes](#notes)
- [Example](#example)
  - [A Submenu and the Way Back](#a-submenu-and-the-way-back)
- [See Also](#see-also)

## Constructor

```cpp
MenuScreen();
~MenuScreen() override;
```

The constructor makes a menu without items, and the destructor frees the items without drawing anything. A class derived from `MenuScreen` calls the constructor in its own, sets its items and its title there, and implements `_getSelectedMenuItemScreen()`. Without that method the class is abstract and cannot be created.

```cpp
#include <MenuScreen.h>

class ToolsMenu : public MenuScreen {
protected:
    Screen *_getSelectedMenuItemScreen(int index) override {
        (void)index;
        return nullptr; // Stay on the menu
    }

public:
    ToolsMenu() : MenuScreen() {
        const __FlashStringHelper *items[] = {F("Dump ROM"), F("Test RAM"), F("About")};
        setMenuItemsF(items, 3);
        setTitleF(F("Tools"));
    }
};
```

## Menu Items

### Setting the Items

```cpp
void setMenuItems(const char *const *menuItems, uint8_t menuItemCount);
void setMenuItems(const String *menuItems, uint8_t menuItemCount);
void setMenuItemsF(const __FlashStringHelper *const *menuItems, uint8_t menuItemCount);
void setMenuItems(decltype(nullptr), uint8_t menuItemCount);
```

Replace the items of the menu with the texts of an array: C-strings, Arduino `String` objects, or `F()` strings. The three forms behave the same.

- **Copies.** The menu copies every text to the heap, an `F()` text straight from flash, so the array and its strings can go when the call returns. The items the menu had are freed before the new ones are copied, so the two lists are never on the heap together. A text that points into one of the items the menu has, as the texts `_getMenuItem()` returns do, is copied before those items are freed.
- **Selection.** The first item that can be selected becomes the selected one.
- **Redraw.** On an open screen the rows are drawn again at once, with the position in the header and the footer hints. Before the screen is open nothing is drawn, which is why the constructor is the place for the call.
- **No items.** A null array or a count of 0 empties the menu, as `clearMenuItems()` does. So does `nullptr`: the `decltype(nullptr)` form keeps that call from being ambiguous between the array forms.
- **At most 255 items.** The count and every index are a `uint8_t`.

The statements below stand in the constructor of a menu or in one of its methods:

```cpp
// C-strings
const char *names[] = {"Start", "Options", "About"};
setMenuItems(names, 3);

// String objects, for texts that are built at run time
String entries[] = {String("Slot ") + 1, String("Slot ") + 2};
setMenuItems(entries, 2);

// F() strings: the texts are never held in SRAM as literals
const __FlashStringHelper *labels[] = {F("Start"), F("Options"), F("About")};
setMenuItemsF(labels, 3);
```

### What an Entry Becomes

Every entry keeps the index it has in the array, whatever it holds, because the hooks tell the items apart by index.

| Entry                                                                               | Row                   | Can be selected                   |
| ----------------------------------------------------------------------------------- | --------------------- | --------------------------------- |
| A text                                                                              | The text              | Yes, unless the class disables it |
| An empty string, `""`, `F("")`, `String("")` or `String()`                          | A row without a label | Yes, unless the class disables it |
| `nullptr`, or a `String` without text, one made from `nullptr` or one out of memory | An empty row          | No                                |
| A text for whose copy there is no memory                                            | An empty row          | No                                |

A `String()` is no spacer: the selection stops on it. To keep a row from being selected, give `nullptr` in an array of `const char *`, or return `false` from [`_isMenuItemEnabled()`](#virtual-bool-_ismenuitemenableduint8_t-index-const) for its index.

The copies that fail are logged as an error, in one line for the call, and the rest of the items are still set. The `String` form logs one error for a call that has a `String` without text, as `setTitle()` does: `MenuScreen[Menu]: setMenuItems(): a String argument has no text, as when it found no memory`. On the board a `String` made from `nullptr` cannot be told from one out of memory, so it is logged as well; a row is kept from being selected without a line by `nullptr` in an array of `const char *`. When there is no memory for the list itself, the menu has no items and says "Out of memory" in place of its rows, until items are set again or `clearMenuItems()` is called. [`_getStoredMenuItemCount()`](#protected-members) tells a subclass how many items arrived with a text.

### `void clearMenuItems()`

Frees all items and redraws. A menu without items shows "No items" in place of the rows, the text of `UI_TEXT_NO_ITEMS` in `UITexts.h`, has no selection, and nothing on it can be activated.

### `void refreshMenu()`

Draws the rows again on every display, the position in the header where it has changed, and the footer when its hints are no longer the ones it shows. Call it when something a [hook](#hooks) returns has changed: a config value, or whether an item is enabled. It does nothing while the screen is not open, and it leaves a notification in place.

## Selection and Input

```cpp
Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
void loop() override;
```

`M1Shield.loop()` calls both. `actionTaken()` reads the input as follows:

| Input                                  | What it does                                                                                                   |
| -------------------------------------- | -------------------------------------------------------------------------------------------------------------- |
| UP                                     | Selects the item before the selected one, and from the first item the last                                      |
| DOWN                                   | Selects the item after the selected one, and from the last item the first                                       |
| SELECT, the joystick press, LEFT, RIGHT | Activates the selected item: calls `_getSelectedMenuItemScreen()` with its index                                |
| MENU                                   | Goes to the back screen where one is set; otherwise calls `_getSelectedMenuItemScreen(-1)`                      |

- **Only items that can be selected.** An item can be selected when it has a text and `_isMenuItemEnabled()` returns `true` for it. UP and DOWN pass over the others, and the wrap-around does too.
- **Nothing to select.** In a menu without items, and in one where no item can be selected, UP, DOWN and the activating inputs do nothing. MENU works as always.
- **Not under an error.** While an [error state](ContentScreen.md#error-state) stands, its message takes the place of the rows: UP, DOWN and the activating inputs do nothing, and the selection stays where it was. MENU works as always. A subclass that offers an input there, as [FileBrowser](FileBrowser.md) offers SELECT to read the card again, handles it in its own `actionTaken()` before it calls `MenuScreen::actionTaken()`.
- **Directions.** UP, DOWN, LEFT and RIGHT are the direction buttons, and the joystick once the sketch has called `M1Shield.activateJoystick()`. They repeat while held; see [Input Timing](M1Shield.md#input-timing). An item that stays on its screen when it is activated is therefore activated again in that rhythm while LEFT or RIGHT, or the stick to either side, is held, while SELECT and the joystick press activate it once per press. A diagonal of the stick counts for the axis the stick is further out on, and for neither when it is equally far out on both. One push of the stick moves the selection once: a push that leans a little off an axis and turns to the diagonal beside its direction, or back, on its way out or in, takes no second step, while a direction held on repeats. The joystick press, too, reaches `actionTaken()` only once the joystick is active (see [Joystick Input](M1Shield.md#joystick-input)).
- **Several inputs at once.** Activating comes first, then MENU, then UP, then DOWN.
- **A notification gives way.** On a display without a footer a [notification](ContentScreen.md#notifications) stands on the bottom rows of the menu. UP or DOWN onto a row it covers dismisses it first, so that the selected row shows.
- **No page keys.** No input moves the selection by a page. UP and DOWN take it through the [pages](#pages) one item at a time.
- **Back screen.** `setBackScreen()` is inherited; see [Back Navigation](ContentScreen.md#back-navigation).

`loop()` runs the loop of `ContentScreen`, which ends a notification when its time is up. A subclass that overrides `loop()` or `actionTaken()` calls the `MenuScreen` method first.

## Hooks

A subclass overrides these. They are protected, and the signatures are the ones of the header: an override with another parameter type, or without the `const`, does not compile with `override`.

### `virtual Screen *_getSelectedMenuItemScreen(int index) = 0`

Called when the selected item is activated, with the index the item has in the array that was set. It is only called for an item that can be selected.

- Return a screen created with `new (std::nothrow)` to go there. `M1Shield` takes ownership of it, and closes and deletes the menu as soon as the menu's `actionTaken()` has returned. Never return a screen that something else owns, such as a global or a member of the menu.
- Return `nullptr` to stay on the menu. That is also what a failed `new (std::nothrow)` returns, so the menu stays when there is no memory for the next screen.

**Index -1**, which has the name `ITEM_INDEX_BACK`, means that MENU was pressed on a menu that has no back screen. Return a screen to leave the menu, or `nullptr` to do nothing. With a back screen set, MENU never reaches the hook. Every implementation has to deal with -1 before it uses the index, as the [Example](#example) does: an array access with it reads outside the array.

### Config Values

```cpp
virtual const char *_getMenuItemConfigValue(uint8_t index);
virtual const __FlashStringHelper *_getMenuItemConfigValueF(uint8_t index);
```

A config value is a short text at the right end of the row of an item, such as the state of the setting the item changes. Both hooks return `nullptr` unless overridden, which stands for "no value".

- The menu asks each time it draws a row that has a text. It asks the `F` form first, and the C-string form only when the `F` form returned `nullptr`.
- A C-string has to stay valid after the hook has returned: a literal or a buffer that is a member, not a local array.
- An `F()` value is measured and drawn where it lies in flash. Nothing is copied to the heap.
- The value is drawn whole where it fits beside the label. Where the two do not fit, the label keeps its own width up to half of the row behind the selector, the value is cut with `...` to what is left, and the label is cut with `...` where even that half is not enough. A value can therefore never push the label out of its row.
- The value of a row that is neither selected nor disabled is light gray beside the white label, as the value of a [button](ButtonScreen.md) is. On the selected row and on a disabled one it has the color of the label.

After a value has changed, call [`refreshMenu()`](#void-refreshmenu).

```cpp
#include <MenuScreen.h>

class SoundMenu : public MenuScreen {
private:
    bool _isSoundOn;
    uint8_t _volume;
    char _volumeText[5]; // "100%" and its terminator

protected:
    Screen *_getSelectedMenuItemScreen(int index) override {
        if (index == 0) {
            _isSoundOn = !_isSoundOn;
        } else if (index == 1) {
            _volume = (_volume >= 100) ? 0 : _volume + 25;
        }
        refreshMenu(); // The values have changed
        return nullptr;
    }

    const __FlashStringHelper *_getMenuItemConfigValueF(uint8_t index) override {
        if (index == 0) {
            return _isSoundOn ? F("On") : F("Off");
        }
        return nullptr; // Ask the C-string form
    }

    const char *_getMenuItemConfigValue(uint8_t index) override {
        if (index == 1) {
            snprintf_P(_volumeText, sizeof(_volumeText), PSTR("%u%%"), _volume);
            return _volumeText;
        }
        return nullptr; // No value
    }

public:
    SoundMenu() : MenuScreen(), _isSoundOn(true), _volume(50) {
        const __FlashStringHelper *items[] = {F("Sound"), F("Volume")};
        setMenuItemsF(items, 2);
        setTitleF(F("Sound"));
    }
};
```

### `virtual bool _isMenuItemEnabled(uint8_t index) const`

Whether an item can be selected. The default returns `true` for every item. The menu only asks about items it has and that have a text, and it asks often: for every row it draws and for every move of the selection. Keep it short.

A disabled item is drawn in gray, is passed over by UP and DOWN and cannot be activated. A 1-bit panel cannot show gray: there a disabled row carries `-` in its selector column, where an enabled row has a blank.

The selection does not move by itself when the hook starts to return `false` for the selected item. After `refreshMenu()` no row is highlighted, and the activating inputs do nothing until UP or DOWN is pressed. To move the selection right away, call `_setSelectedMenuItemIndex()`, as the [Example](#example) does for its "Off" item; it settles on an item that can be selected and redraws.

## Pages

A menu with more items than the content area has rows is shown a page at a time. The pages are fixed: the first page holds the first rows of items, the second the next ones, and the page shown is the one that holds the selected item. The selection reaches the next page by DOWN from the last row of a page, and the page before by UP from the first row.

A row is 26 pixels high with text of size 2, and 10 pixels high with text of size 1 on a [small display](RenderTarget.md#small-displays). The rows a page holds follow from the height of the content area, which is that of a `ContentScreen` without a secondary content area:

| Display                              | Rows on a page |
| ------------------------------------ | -------------- |
| 128 x 64 (SSD1306, SH1106)           | 5              |
| 160 x 128 (ST7735)                   | 11             |
| 240 x 240 and 320 x 240              | 6              |
| 320 x 170                            | 4              |
| 480 x 320 (ST7796)                   | 9              |
| 320 x 480 (HX8357)                   | 15             |

The numbers are computed from the layout constants in `src/UITheme.h` and `src/MenuScreen.cpp`. A subclass that takes a secondary content area gets fewer rows.

With more than one display attached, each one pages the menu for the rows it has, and each shows the page with the selected item.

A step with UP or DOWN that stays on the page a display shows draws only the row it leaves and the row it selects there, with the position in the header. A step onto another page draws that page whole, and so do `refreshMenu()`, the selection setter and every call that sets or clears the items. With more than one display the rule holds for each: a step can draw two rows on one and the whole page on another.

Three dots below the last row say that a further page follows. They are drawn where 5 pixels or more are left below the rows, which is every display of the table but the 128 x 64 ones. A content area lower than one row still shows one row, filled down to the end of the area, and no dots. Nothing marks that a page comes before the one shown; the position in the header is the cue that is always there.

### Position in the Header

A menu with more items than one page holds shows where the selection stands at the right end of the header, as `n/N`: `3/12` is the third of twelve items.

- **Counted by index.** `n` is the index of the selected item plus one, and `N` the number of entries that were set. Rows without a text and disabled items count as well.
- **Per display.** A display whose page holds the whole menu shows no position. With a 320 x 240 panel and a 128 x 64 OLED attached, a menu of six items shows `3/6` on the OLED and none on the panel.
- **Not with an error.** While an error message stands in place of the rows, no position is shown.
- **Beside the title.** How the header shares its line between the title and the position is described with [`_getListPosition()`](ContentScreen.md#listposition-_getlistposition-const) of `ContentScreen`.

The menu reports the position through its override of `_getListPosition()`; see [Protected Members](#protected-members).

## Footer Hints

The footer of a menu shows the control hints of [`UIHints.h`](../Code-Structure.md#ui-hints-uihintsh) for the items as they are at that moment:

| Hint         | Shown when                                                                                |
| ------------ | ----------------------------------------------------------------------------------------- |
| `[M] Back`   | A back screen is set with `setBackScreen()`                                               |
| `[M] ...`    | No back screen is set, and a subclass named the hint for MENU with `_setMenuButtonHint()` |
| `[^v] Move`  | An item other than the selected one can be selected                                       |
| `[S] Select` | The selected item can be activated                                                        |

- A menu without items, without a back screen and without a hint set with `_setMenuButtonHint()` shows no hint.
- While an [error state](ContentScreen.md#error-state) stands, `[^v] Move` and `[S] Select` are not shown, as the rows they act on are not: only the hint for MENU, which leaves it.
- The library cannot know what `_getSelectedMenuItemScreen(-1)` does, so a menu that handles MENU there gets no `[M] Back`. Its subclass names what MENU does with `_setMenuButtonHint()`, as [FileBrowser](FileBrowser.md) names `[M] Up` where a folder is above.
- A display narrower than 264 pixels shows the compact form, `[M]Back`. A small display has no footer. It shows hints only under the message of an [error state](ContentScreen.md#error-state), compact; a [FileBrowser](FileBrowser.md) also under the row of an empty top folder.
- Labels of the sketch take the place of the hints: after `setButtonItems()` the footer shows those labels, and after `clearButtonItems()` it is empty, until `restoreFooterHints()` brings the hints back. All three are methods of [ContentScreen](ContentScreen.md).

## Protected Members

For subclasses, next to the [hooks](#hooks):

```cpp
void _setSelectedMenuItemIndex(uint8_t index);
void _setMenuItems(const char *const *menuItems, uint8_t menuItemCount, uint8_t selected);
void _setMenuItems(const __FlashStringHelper *const *menuItems, uint8_t menuItemCount, uint8_t selected);
void _setMenuItems(decltype(nullptr), uint8_t menuItemCount, uint8_t selected);
uint8_t _getSelectedMenuItemIndex() const;
uint8_t _getStoredMenuItemCount() const;
const char *_getMenuItem(uint8_t index) const;
void _freeMenuItems();
UIHintSet _getMenuHints() const;
void _setActivateHint(UIHint hint);
void _setMenuButtonHint(UIHint hint);
ListPosition _getListPosition() const override;
void _drawContent() override;
void _drawFooter() override;
static const uint16_t ROW_SMALL_HEIGHT = 10;
```

- **`_setSelectedMenuItemIndex()`** selects the item at an index and draws the page again, every row of it. An index past the end stands for the last item, and an item that cannot be selected for the next one that can, searched towards the end and on from the first item. Nothing changes when no item can be selected.
- **`_setMenuItems()`** sets the items as `setMenuItems()` does, with the item at `selected` selected in place of the first one that can be, or the next one after it that can, by the rule of `_setSelectedMenuItemIndex()`. The menu is drawn once, where `setMenuItems()` followed by `_setSelectedMenuItemIndex()` draws it twice. [FileBrowser](FileBrowser.md) sets its rows this way, with the entry it is to select. `setMenuItems()` itself keeps selecting the first item that can be selected. An array of `F()` texts, as `setMenuItemsF()` takes it, is copied straight from flash. `nullptr` empties the menu, as a null array does; the `decltype(nullptr)` form keeps that call from being ambiguous between the other two.
- **`_getSelectedMenuItemIndex()`** returns the index of the selected item. It is 0 when nothing can be selected, so 0 alone does not say that the first item is selected.
- **`_getStoredMenuItemCount()`** returns the number of items that hold a text. A subclass that set every item with a text compares it with the number it set, to find out whether memory ran out while they were copied.
- **`_getMenuItem()`** returns the text of the item at an index, from the copy that `setMenuItems()` or `setMenuItemsF()` made, so a sketch that names the selected item needs no list of its own. It is `nullptr` past the last item, for an item set without a text and for one that could not be copied. The menu owns the text: it is freed when the items are set again or cleared. The texts may be passed back to `setMenuItems()` or `_setMenuItems()`, whole or from a character within them, as a subclass does that rebuilds its list with one item changed.
- **`_freeMenuItems()`** frees the items and resets the selection without redrawing, for a subclass that needs the memory before it sets new items. `clearMenuItems()` is the same with a redraw.
- **`_getMenuHints()`** returns the hints of the [table above](#footer-hints) as a set. A subclass that draws a footer of its own for some state uses it for the others.
- **`_setActivateHint()`** sets the hint that the footer shows for activating the selected item. It is `UI_HINT_SELECT` unless set; [FileBrowser](FileBrowser.md) sets `UI_HINT_OPEN`. It draws nothing, so set it in the constructor.
- **`_setMenuButtonHint()`** sets the hint that the footer shows for MENU while no back screen is set, such as `UI_HINT_UP`. It is none unless set, and `UI_HINT_COUNT` stands for none; a back screen shows `[M] Back` in its place. It draws nothing: the footer follows when the menu is drawn next, so set it before the items or the selection change, as FileBrowser does before it sets the rows of a folder.
- **`_getListPosition()`** returns the index of the selected item, the number of items and the rows a page holds on the display being drawn. Override it to report another position, or `{0, 0, 0}` for none.
- **`_drawContent()`** draws the rows of the page shown. A subclass that shows something else in their place for a time overrides it and calls `MenuScreen::_drawContent()` otherwise.
- **`_drawFooter()`** draws the footer with the hints of `_getMenuHints()`.
- **`ROW_SMALL_HEIGHT`** is the height of a row on a small display, 10 pixels, for a subclass that draws by the rows: [FileBrowser](FileBrowser.md) puts the hints of an empty top folder on the line of the second row.

## Notes

- **Colors.** A selected row is black on yellow and starts with `>`. The other rows are white on two shades of dark gray that alternate, and disabled rows gray on two darker shades. The rows of a page after its last item have the black of the content area. A 1-bit panel shows white on black and inverts the selected row; there a disabled row, which cannot be grayed out, carries `-` in place of the blank in its selector column. The colors are those of `src/UITheme.h` and cannot be set per menu.
- **Memory of the items.** Each item with a text takes the length of the text plus 1 byte on the heap, and the 2 bytes the allocator of the AVR C library adds to a block. The list takes 2 bytes per entry. The `String` form also takes 2 bytes per entry for the length of the call. Counted from the allocations in `src/MenuScreen.cpp`.
- **Memory of the object.** A `MenuScreen` is 55 bytes, as the compiler counts them for the Mega 2560; the members of the subclass come on top. The screen lives on the heap for as long as it is the current one.
- **Drawing takes no heap**, also for an `F()` config value.
- **Logging.** With a logger set, every activation writes a debug line with the title of the menu, the index of the item and its text.
- **One menu at a time.** `M1Shield` deletes the menu when another screen takes over. State that has to outlast it belongs in the sketch, not in the menu.

## Example

A menu for the RGB LED of the shield. The item for the brightness shows its state as a config value, and "Off" is disabled while the LED is off.

```cpp
#include <new>
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>
#include <MenuScreen.h>

Display_ST7789_320x240 displayProvider;

class LedMenu : public MenuScreen {
private:
    LEDColor _color;
    bool _isDimmed;

    void _apply() {
        M1Shield.setLEDColor(_color, _isDimmed ? 64 : 255);
        refreshMenu(); // The config value and the disabled item follow the state
    }

protected:
    Screen *_getSelectedMenuItemScreen(int index) override {
        if (index < 0) {
            return nullptr; // -1: MENU on a menu without a back screen
        }

        static const LEDColor colors[] = {COLOR_RED, COLOR_GREEN, COLOR_BLUE};
        if (index <= 2) {
            _color = colors[index];
        } else if (index == 3) {
            _isDimmed = !_isDimmed;
        } else {
            _color = COLOR_OFF;
        }

        _apply();
        if (index == 4) {
            _setSelectedMenuItemIndex(0); // "Off" is disabled now
        }
        return nullptr; // Stay on the menu
    }

    const __FlashStringHelper *_getMenuItemConfigValueF(uint8_t index) override {
        if (index == 3) {
            return _isDimmed ? F("Dim") : F("Bright");
        }
        return nullptr;
    }

    bool _isMenuItemEnabled(uint8_t index) const override {
        return index != 4 || _color != COLOR_OFF;
    }

public:
    LedMenu() : MenuScreen(), _color(COLOR_OFF), _isDimmed(false) {
        const __FlashStringHelper *items[] = {F("Red"), F("Green"), F("Blue"), F("Brightness"), F("Off")};
        setMenuItemsF(items, 5);
        setTitleF(F("LED"));
    }
};

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }
    M1Shield.activateJoystick(); // The stick moves and activates like the buttons

    // Created here, not as a global: M1Shield owns the screen from now on
    if (!M1Shield.setScreen(new (std::nothrow) LedMenu())) {
        Serial.println(F("Menu failed to open"));
    }
}

void loop() {
    M1Shield.loop();
}
```

### A Submenu and the Way Back

A menu cannot keep a pointer to the menu it came from, because that one is deleted when this one opens. The way back is a function that builds the first menu again, set with `setBackScreen()`. The submenu then shows `[M] Back` and MENU leads back without reaching its hook; the main menu has no back screen and gets MENU as index -1.

```cpp
#include <new>
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>
#include <MenuScreen.h>

Display_ST7789_320x240 displayProvider;

Screen *createMainMenu(void *context);

class BuzzerMenu : public MenuScreen {
protected:
    Screen *_getSelectedMenuItemScreen(int index) override {
        if (index == 0) {
            M1Shield.buzz(50);
        } else if (index == 1) {
            M1Shield.buzz(200);
        }
        return nullptr; // MENU does not arrive here: a back screen is set
    }

public:
    BuzzerMenu() : MenuScreen() {
        const __FlashStringHelper *items[] = {F("Short Beep"), F("Long Beep")};
        setMenuItemsF(items, 2);
        setTitleF(F("Buzzer"));
    }
};

class MainMenu : public MenuScreen {
protected:
    Screen *_getSelectedMenuItemScreen(int index) override {
        if (index == 0) {
            BuzzerMenu *submenu = new (std::nothrow) BuzzerMenu();
            if (submenu != nullptr) {
                submenu->setBackScreen(createMainMenu);
            }
            return submenu; // nullptr without memory: the main menu stays
        }
        return nullptr; // "About", and -1 for MENU
    }

public:
    MainMenu() : MenuScreen() {
        const __FlashStringHelper *items[] = {F("Buzzer"), F("About")};
        setMenuItemsF(items, 2);
        setTitleF(F("Main Menu"));
    }
};

Screen *createMainMenu(void *context) {
    (void)context;
    return new (std::nothrow) MainMenu();
}

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }

    if (!M1Shield.setScreen(new (std::nothrow) MainMenu())) {
        Serial.println(F("Menu failed to open"));
    }
}

void loop() {
    M1Shield.loop();
}
```

## See Also

- [ContentScreen](ContentScreen.md) - the base class: header, footer, progress bar, notifications, dialogs and the back screen
- [Screen](Screen.md) - the title, the logger, `open()` and `close()`, and the `ActionTaken` flags
- [M1Shield](M1Shield.md#screen-management) - `setScreen()`, who owns a screen, and how the inputs repeat
- [ButtonScreen](ButtonScreen.md) - the same idea with the items side by side in the footer
- [FileBrowser](FileBrowser.md) - a menu of the files and folders of the SD card
- [MenuScreen examples](../examples/UI/MenuScreen/README.md) - two sketches for the class
