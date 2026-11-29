# SimpleMenu Example

A menu of five items that set the color of the LED: the least a `MenuScreen` needs.

## What You'll Learn

- How to derive a class from `MenuScreen`
- How to set its items from strings held in flash with `setMenuItemsF()`
- How to act on a selection in `_getSelectedMenuItemScreen()`
- How to show a short message with `notify()`

## What It Does

- Shows the menu "Simple Menu" with the items "Red LED", "Green LED", "Blue LED", "Cycle LED" and "LED Off". The LED starts red.
- The first three items and the last one set the LED to that color or switch it off. "Cycle LED" steps on through red, green, blue, yellow, magenta, cyan, white and off.
- After a selection the notification "Selected: " with the name of the item is shown for 1.5 seconds, and the new color is printed to Serial.
- The menu stays open: `_getSelectedMenuItemScreen()` returns `nullptr`.

## Controls

The sketch calls `M1Shield.activateJoystick()`, so the joystick works like the buttons. The menu shows the hints in its footer.

| Hint | Input | Action |
| --- | --- | --- |
| `[^v] Move` | UP, DOWN | Select the previous or next item, wrapping at the ends |
| `[S] Select` | SELECT, joystick press, LEFT, RIGHT | Activate the selected item |
| | MENU | Nothing: this menu is the only screen and has no back screen |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `SimpleMenu.ino`
- Serial Monitor at 115200 baud, if you want to see the color names

## The Code

`setMenuItemsF()` copies the text, so the array of flash strings only has to live until the call returns, and `_getMenuItem()` reads the name of an item back for the notification:

```cpp
const __FlashStringHelper *menuItems[] = {F("Red LED"), F("Green LED"), F("Blue LED"), F("Cycle LED"), F("LED Off")};
setMenuItemsF(menuItems, sizeof(menuItems) / sizeof(menuItems[0]));
```

The footer needs no code: a menu shows the hints for its controls there.

## See Also

- [ComprehensiveMenu](../ComprehensiveMenu/README.md): values, disabled items, dialogs and a submenu
- [MenuScreen examples](../README.md)
- [MenuScreen reference](../../../../docs/MenuScreen.md)
