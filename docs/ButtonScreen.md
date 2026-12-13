# ButtonScreen

`ButtonScreen` is a [ContentScreen](ContentScreen.md) whose footer is a bar of buttons side by side. LEFT and RIGHT move a selection along the bar, and the selected button is activated; the content area above the bar is the subclass's to draw. It is abstract: a sketch derives a class from it, sets the buttons in the constructor, draws the content in `_drawContent()` and says in [`_getSelectedButtonItemScreen()`](#virtual-screen-_getselectedbuttonitemscreenint-index--0) what a button does. The screen is created with `new (std::nothrow)` and handed to `M1Shield.setScreen()`, which owns it from then on. What it inherits, the title, the notifications and dialogs, the progress bar and `setBackScreen()`, is described with [ContentScreen](ContentScreen.md) and [Screen](Screen.md).

The hooks have names of their own, `_getSelectedButtonItemScreen()`, `_getButtonItemConfigValue()` and `_isButtonItemEnabled()`. They are not the hooks of [MenuScreen](MenuScreen.md), although they do the same work.

## Table of Contents

- [Constructor](#constructor)
- [Buttons](#buttons)
  - [Setting the Buttons](#setting-the-buttons)
  - [What an Entry Becomes](#what-an-entry-becomes)
  - [The Selection When the Buttons Change](#the-selection-when-the-buttons-change)
  - [void refreshButtons()](#void-refreshbuttons)
- [Selection and Input](#selection-and-input)
- [Hooks](#hooks)
  - [void \_drawContent() override = 0](#void-_drawcontent-override--0)
  - [virtual Screen \*\_getSelectedButtonItemScreen(int index) = 0](#virtual-screen-_getselectedbuttonitemscreenint-index--0)
  - [Config Values](#config-values)
  - [virtual bool \_isButtonItemEnabled(uint8_t index) const](#virtual-bool-_isbuttonitemenableduint8_t-index-const)
- [The Bar](#the-bar)
  - [Buttons Visible at Once](#buttons-visible-at-once)
  - [Buttons Beyond the Bar](#buttons-beyond-the-bar)
  - [Footer Height](#footer-height)
- [Protected Members](#protected-members)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
ButtonScreen();
~ButtonScreen() override;
```

The constructor makes a screen without buttons, with the selection on the first position. A class derived from `ButtonScreen` calls it in its own constructor, sets its buttons and its title there, and implements the two pure virtual hooks, `_drawContent()` and `_getSelectedButtonItemScreen()`. Without them the class is abstract and cannot be created.

```cpp
bool open() override;
```

`M1Shield.setScreen()` calls `open()`. It settles the selection before the first frame is drawn: a selection made before the screen opened is kept when its button can be selected, and otherwise the next button that can be selected takes its place, which on a new screen is the first one. The result is that of `ContentScreen::open()`.

## Buttons

### Setting the Buttons

The buttons are the button items of [ContentScreen](ContentScreen.md), set with the methods a `ButtonScreen` inherits: `setButtonItems()` for an array of C-strings or of `String` objects, `setButtonItemsF()` for an array of `F()` strings, and `clearButtonItems()`. Each takes the array and the number of its entries.

On other screens these set the labels of the footer. On a `ButtonScreen` each entry is a button, and its index is the one the hooks receive. The three forms behave the same.

- **Copies.** The screen copies every label to the heap, an `F()` label straight from flash, so the array and its strings can go when the call returns.
- **Redraw.** On an open screen the bar is drawn again at once.
- **No buttons.** A null array, `nullptr`, a count of 0 and `clearButtonItems()` leave the bar empty. Nothing is selected then and nothing can be activated. `restoreFooterHints()` of [ContentScreen](ContentScreen.md#labels), which gives other screens their hints back, empties the bar as `clearButtonItems()` does: a `ButtonScreen` has no hints.
- **At most 255 buttons.** The count and every index are a `uint8_t`.

The statements below stand in the constructor of a button screen or in one of its methods:

```cpp
// C-strings
const char *names[] = {"Play", "Stop", "Rewind"};
setButtonItems(names, 3);

// String objects, for labels that are built at run time
String entries[] = {String("Tape ") + 1, String("Tape ") + 2};
setButtonItems(entries, 2);

// F() strings: the labels are never held in SRAM as literals
const __FlashStringHelper *labels[] = {F("Play"), F("Stop"), F("Rewind")};
setButtonItemsF(labels, 3);
```

### What an Entry Becomes

Every entry is a button and keeps the index it has in the array.

| Entry                                                          | Button                    | Can be selected                   |
| -------------------------------------------------------------- | ------------------------- | --------------------------------- |
| A text                                                         | The text as its label     | Yes, unless the class disables it |
| `nullptr`, an empty string, or a `String` without a text       | A button without a label  | Yes, unless the class disables it |
| A text for whose copy there is no memory                       | A button without a label  | Yes, unless the class disables it |

The copies that fail are logged as an error, in one line for the call. The `String` form logs one error for a call that has a `String` without text, as `setTitle()` does: `ContentScreen[...]: setButtonItems(): a String argument has no text, as when it found no memory`. When there is no memory for the list itself, the screen has no buttons. A button without a label still shows its [config value](#config-values).

### The Selection When the Buttons Change

The buttons can be set again while the screen is open. The screen looks at the selection the next time it draws the bar or takes an input:

- A selection whose position is still there stays, so that labels can change under it.
- When the list has become shorter than the selected position, the last button is selected or, if that one is disabled, the next one that can be selected, searched on from the first button. When none can be selected it is the last button.
- With no buttons nothing is selected. The position is kept, and buttons that are set later find it as it was.

### `void refreshButtons()`

Draws the bar again on every display. Call it when something a [hook](#hooks) returns has changed: a config value, or whether a button is enabled. A notification is shown where the bar is: while one is showing it stays, and the bar is drawn when it goes. Nothing happens while the screen is not open.

## Selection and Input

```cpp
Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
void loop() override;
```

`M1Shield.loop()` calls both. `actionTaken()` reads the input as follows:

| Input                                 | What it does                                                                                       |
| ------------------------------------- | -------------------------------------------------------------------------------------------------- |
| LEFT                                  | Selects the button before the selected one, and from the first button the last                     |
| RIGHT                                 | Selects the button after the selected one, and from the last button the first                      |
| UP, DOWN, SELECT, the joystick press  | Activates the selected button: calls `_getSelectedButtonItemScreen()` with its index               |
| MENU                                  | Goes to the back screen where one is set; otherwise calls `_getSelectedButtonItemScreen(-1)`       |

- **Only buttons that can be selected.** LEFT and RIGHT pass over a button for which `_isButtonItemEnabled()` returns `false`, and the wrap-around does too. Where no button can be selected, they and the activating inputs do nothing.
- **A notification gives way.** A move of the selection dismisses a notification that is showing, because it covers the bar.
- **Directions.** LEFT, RIGHT, UP and DOWN are the direction buttons, and the joystick once the sketch has called `M1Shield.activateJoystick()`. They repeat while held; see [Input Timing](M1Shield.md#input-timing). A button that stays on its screen when it is activated is therefore activated again in that rhythm while UP or DOWN, or the stick up or down, is held, while SELECT and the joystick press activate it once per press. A diagonal of the stick counts for the axis the stick is further out on, and for neither when it is equally far out on both. One push of the stick moves the selection once: a push that leans a little off an axis and turns to the diagonal beside its direction, or back, on its way out or in, takes no second step, while a direction held on repeats. The joystick press, too, reaches `actionTaken()` only once the joystick is active (see [Joystick Input](M1Shield.md#joystick-input)).
- **Several inputs at once.** Activating comes first, then MENU, then LEFT, then RIGHT.
- **Back screen.** `setBackScreen()` is inherited; see [Back Navigation](ContentScreen.md#back-navigation).

`loop()` runs the loop of `ContentScreen`, which ends a notification when its time is up. A subclass that overrides `loop()`, `open()` or `actionTaken()` calls the `ButtonScreen` method first.

## Hooks

A subclass overrides these. They are protected, and the signatures are the ones of the header: an override with another name or parameter type, or without the `const`, does not compile with `override`.

### `void _drawContent() override = 0`

Draws the content area, the part of the screen between the header and the bar. It is the `_drawContent()` of [ContentScreen](ContentScreen.md), which `ButtonScreen` leaves to its subclass. It runs once for every display, inside a drawing pass, so it asks for the size of the area with `_getContentWidth()` and `_getContentHeight()` each time and paints over what it drew before.

### `virtual Screen *_getSelectedButtonItemScreen(int index) = 0`

Called when the selected button is activated, with the index the button has in the array that was set. It is only called for a button that is enabled.

- Return a screen created with `new (std::nothrow)` to go there. `M1Shield` takes ownership of it, and closes and deletes the button screen as soon as its `actionTaken()` has returned. Never return a screen that something else owns, such as a global or a member.
- Return `nullptr` to stay. That is also what a failed `new (std::nothrow)` returns.

**Index -1**, which has the name `ITEM_INDEX_BACK`, means that MENU was pressed on a screen that has no back screen. Return a screen to leave, or `nullptr` to do nothing. With a back screen set, MENU never reaches the hook. Every implementation has to deal with -1 before it uses the index.

### Config Values

```cpp
virtual const char *_getButtonItemConfigValue(uint8_t index);
virtual const __FlashStringHelper *_getButtonItemConfigValueF(uint8_t index);
```

A config value is a second row of text in a button, below its label and in text of size 1: the state of the setting the button changes. Both hooks return `nullptr` unless overridden, which stands for "no value".

- The screen asks each time it draws a button. It asks the `F` form first, and the C-string form only when the `F` form returned `nullptr`.
- A C-string has to stay valid after the hook has returned: a literal or a buffer that is a member, not a local array.
- An `F()` value is measured and drawn where it lies in flash. Nothing is copied to the heap.
- Label and value are each centered in the button, and cut with `...` where they are wider than it.

After a value has changed, call [`refreshButtons()`](#void-refreshbuttons).

### `virtual bool _isButtonItemEnabled(uint8_t index) const`

Whether a button can be selected and activated. The default returns `true` for every button. The screen only asks about buttons it has, and it asks for every button it draws and for every move of the selection. Keep it short.

A disabled button is drawn in gray, is passed over by LEFT and RIGHT and cannot be activated. A 1-bit panel cannot show gray: there a disabled button looks like any other, and the selection passing it over is the only cue.

The selection does not move by itself when the hook starts to return `false` for the selected button. After `refreshButtons()` the button is drawn as a disabled one, and the activating inputs do nothing until LEFT or RIGHT is pressed.

## The Bar

A button has two rows: its label, in text of size 2 (size 1 on a [small display](RenderTarget.md#small-displays)), and below it the config value in text of size 1. The selected button is black on yellow. The others are white on black with their value in light gray, and disabled ones gray on dark gray, their value as well. A 1-bit panel shows white on black and inverts the selected button. A thin line stands between two buttons, except on small displays. The colors are those of `src/UITheme.h` and cannot be set per screen.

The footer holds the buttons themselves, so a `ButtonScreen` shows no control hints there.

### Buttons Visible at Once

The bar has one cell for every 100 pixels of display width, and at least one. The cells share the width equally, and the buttons fill them from the left.

| Display width                              | Cells | Width of a cell |
| ------------------------------------------ | ----- | --------------- |
| 128 (SSD1306, SH1106) and 160 (ST7735)     | 1     | 128 and 160     |
| 240                                        | 2     | 120             |
| 320                                        | 3     | 106             |
| 480 (ST7796)                               | 4     | 120             |

With more buttons than cells, the bar shows a window of them that always holds the selected one. The window moves only as far as it has to: a selection that passes its right end brings the next button in at the right, and one that wraps from the last button to the first brings the window back to the start. Where the buttons after the window are all disabled, so that the selection never takes the window there, the window slides towards the end as far as the selected button stays in it, so that those buttons show: in a bar of three with six buttons of which the last is disabled, the fifth button brings the sixth in at the right. With more than one display attached, each shows the window that fits its own width, so two displays of different widths can show different parts of the bar.

### Buttons Beyond the Bar

When buttons lie beyond an end of the window, the button at that end carries a small filled triangle at its outer edge that points out of the bar: at the left edge while buttons come before the first one shown, at the right edge while buttons follow the last one shown. A bar of one cell, which cannot slide, has no mark at the right edge where every button after it is disabled, since RIGHT never reaches them.

- **Size.** 6 pixels wide and 11 high; 4 by 7 on small displays. It is centered on the height of the bar.
- **Color.** That of the label of the button it stands in, so it shows on the selected button as on the others.
- **Text.** The label and the config value of that button keep clear of the mark, and are cut a little earlier where they have to be.

A bar of one cell that has more than one button also says which of them it shows, as `n/N`, for example `3/6`. It stands in the second row, where the button has no config value and the text fits whole. A button with a config value shows the value, and the marks alone say that there are more.

### Footer Height

The bar is 26 pixels high, and 20 pixels on a small display. That is more than the 20 pixels of the footer of other screens, and unlike those a `ButtonScreen` has its footer on a small display as well. The content area is lower by the difference: 164 pixels on a 320 x 240 display, and 32 on a 128 x 64 one. The heights are computed from the constants in `src/ButtonScreen.cpp` and `src/UITheme.h`.

## Protected Members

For subclasses, next to the [hooks](#hooks):

```cpp
void _setSelectedButtonItemIndex(uint8_t index);
uint8_t _getSelectedButtonItemIndex() const;
void _drawFooter() override;
uint16_t _getFooterHeight() const override;
```

- **`_setSelectedButtonItemIndex()`** selects the button at an index and moves the window to it, as `_setSelectedMenuItemIndex()` does in a menu. An index past the end stands for the last button, and a button that cannot be selected for the next one that can, searched towards the end and on from the first button. Nothing changes when no button can be selected. On an open screen it draws the buttons once; a notification that covers them is dismissed instead, which brings them back. Called in the constructor, after the buttons are set, it chooses the button the screen opens with.
- **`_getSelectedButtonItemIndex()`** returns the index of the selected button. While there are no buttons it is the position that was selected last.
- **`_drawFooter()`** draws the bar on the display being drawn.
- **`_getFooterHeight()`** returns the [height of the bar](#footer-height) on the display being drawn.

`_getButtonItemCount()` and `_getButtonItem()` of [ContentScreen](ContentScreen.md) return the number of buttons and the label of one.

## Notes

- **Memory of the buttons.** Each button with a label takes the length of the label plus 1 byte on the heap, and the 2 bytes the allocator of the AVR C library adds to a block. The list takes 2 bytes per entry. Counted from the allocations in `src/ContentScreen.cpp`.
- **Memory of the object.** A `ButtonScreen` is 48 bytes, as the compiler counts them for the Mega 2560; the members of the subclass come on top.
- **Logging.** With a logger set, every activation writes a debug line with the title of the screen, the index of the button and its label, empty for a button without one, and every move of the selection, by LEFT or RIGHT or by `_setSelectedButtonItemIndex()`, a debug line with the index. The selection that `open()` settles, or that follows when the buttons change, is not logged.
- **No position in the header.** Only a bar of one cell says which button it shows. The header is the title alone.

## Example

A screen for the RGB LED of the shield. The content area names the color that is on, the "Dim" button shows its state as a config value, and "Off" is disabled while the LED is off. On a 320 pixel wide display the bar shows three of the five buttons.

```cpp
#include <new>
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>
#include <ButtonScreen.h>

Display_ST7789_320x240 displayProvider;

class LedButtons : public ButtonScreen {
private:
    LEDColor _color;
    bool _isDimmed;

protected:
    void _drawContent() override {
        // Paint over what was drawn before, then the text; drawTextF() takes
        // positions relative to the content area
        M1Shield.getGFX().fillRect(_getContentLeft(), _getContentTop(), _getContentWidth(), _getContentHeight(),
                                   M1Shield.convertColor(0x0000));

        const __FlashStringHelper *name = F("LED is off");
        if (_color == COLOR_RED) {
            name = F("Red");
        } else if (_color == COLOR_GREEN) {
            name = F("Green");
        } else if (_color == COLOR_BLUE) {
            name = F("Blue");
        }
        drawTextF(4, 4, name, 0xFFFF, isSmallDisplay() ? 1 : 2);
    }

    Screen *_getSelectedButtonItemScreen(int index) override {
        switch (index) {
        case 0:
            _color = COLOR_RED;
            break;
        case 1:
            _color = COLOR_GREEN;
            break;
        case 2:
            _color = COLOR_BLUE;
            break;
        case 3:
            _isDimmed = !_isDimmed;
            break;
        case 4:
            _color = COLOR_OFF;
            break;
        default:
            return nullptr; // -1: MENU on a screen without a back screen
        }

        M1Shield.setLEDColor(_color, _isDimmed ? 64 : 255);
        if (index == 4) {
            _setSelectedButtonItemIndex(0); // "Off" is disabled now
        }
        _refreshContent(); // The name of the color
        refreshButtons();  // The selection, the config value and the disabled button
        return nullptr;    // Stay on this screen
    }

    const __FlashStringHelper *_getButtonItemConfigValueF(uint8_t index) override {
        if (index == 3) {
            return _isDimmed ? F("On") : F("Off");
        }
        return nullptr;
    }

    bool _isButtonItemEnabled(uint8_t index) const override {
        return index != 4 || _color != COLOR_OFF;
    }

public:
    LedButtons() : ButtonScreen(), _color(COLOR_OFF), _isDimmed(false) {
        const __FlashStringHelper *items[] = {F("Red"), F("Green"), F("Blue"), F("Dim"), F("Off")};
        setButtonItemsF(items, 5);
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
    if (!M1Shield.setScreen(new (std::nothrow) LedButtons())) {
        Serial.println(F("Screen failed to open"));
    }
}

void loop() {
    M1Shield.loop();
}
```

## See Also

- [ContentScreen](ContentScreen.md) - the base class: `setButtonItems()`, the content area, notifications, dialogs and the back screen
- [Screen](Screen.md) - the title, the logger, `open()` and `close()`, and the `ActionTaken` flags
- [M1Shield](M1Shield.md#screen-management) - `setScreen()`, who owns a screen, and how the inputs repeat
- [MenuScreen](MenuScreen.md) - the same idea with the items one below the other in the content area
- [ButtonScreen examples](../examples/UI/ButtonScreen/README.md) - two sketches for the class
