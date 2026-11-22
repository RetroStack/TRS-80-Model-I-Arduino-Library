# SimpleButtonScreen Example

A bar of six buttons in the footer, each with a value under its label, and a second screen that names the button that was activated.

## What You'll Learn

- How to derive a class from `ButtonScreen` and set its buttons with `setButtonItemsF()`
- How to draw the content area above the bar with `drawTextF()`
- How to show a value under a label with `_getButtonItemConfigValueF()`
- How to disable a button with `_isButtonItemEnabled()`
- How to open another screen from `_getSelectedButtonItemScreen()` and come back from it

## What It Does

- Shows the screen "Button Screen Demo" with the buttons Audio (HIGH), Video (1024x768), System (INFO), Debug (OFF), Network (WIFI) and Reset (READY). The values are fixed texts.
- The bar holds three buttons on a display 320 pixels wide and moves on with the selection.
- Reset is disabled: it is drawn in gray and the selection skips it.
- Activating a button opens `SelectionDisplay`, a `ConsoleScreen` titled "Selection Result" that prints "You selected:" and what the button stands for.
- MENU on that screen creates a new `SimpleButtonScreen`, so the selection is on Audio again.

## Controls

The sketch calls `M1Shield.activateJoystick()`, so the joystick works like the buttons. The hints are text the sketch draws in the content area and, on the result screen, sets as the footer label.

| Screen | Hint | Input | Action |
| --- | --- | --- | --- |
| Buttons | `[<>] Move` | LEFT, RIGHT | Select the previous or next enabled button, wrapping at the ends |
| Buttons | `[S] Select` | SELECT, joystick press, UP, DOWN | Open the result screen for the selected button |
| Buttons | | MENU | Nothing: there is no screen to go back to |
| Result | `[M] Back` | MENU | Back to the buttons |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `SimpleButtonScreen.ino`

## The Code

The labels are copied, so the array can be a local of the constructor:

```cpp
const __FlashStringHelper *buttonItems[] = {
    F("Audio"), F("Video"), F("System"), F("Debug"), F("Network"), F("Reset")};
setButtonItemsF(buttonItems, 6);
```

`drawTextF()` takes a position inside the content area and a raw RGB565 color; it converts the color for the display itself:

```cpp
drawTextF(10, textY, F("[<>] Move"), 0xFFFF);
drawTextF(10, textY + 12, F("[S] Select"), 0xFFFF);
```

## See Also

- [ComprehensiveButtonScreen](../ComprehensiveButtonScreen/README.md): values that change and buttons that depend on settings
- [ButtonScreen examples](../README.md)
- [ButtonScreen reference](../../../../docs/ButtonScreen.md)
