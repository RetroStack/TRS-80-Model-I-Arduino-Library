# Screen Examples

Two sketches for the `Screen` class: one small screen, and three screens that lead to each other.

## What You'll Learn

- What a screen has to implement: `_drawScreen()`, `loop()` and `actionTaken()`
- How buttons and the joystick arrive as bits of `ActionTaken`
- How one screen hands over to the next

## What It Does

| Sketch | What it does |
| --- | --- |
| [SimpleScreen](SimpleScreen/README.md) | One screen that counts button presses and steps the LED through its colors. |
| [ComprehensiveScreen](ComprehensiveScreen/README.md) | A list of two demos, one that shows every input as it arrives and one that animates a ball in `loop()`. |

`Screen` is the base class of every screen of the M1Shield UI. A class derived from it draws the whole display itself in `_drawScreen()`, is called continuously through `loop()` and receives every button and joystick input in `actionTaken()`. It has no header, footer or dialogs: those come with [ContentScreen](../ContentScreen/README.md).

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays

## See Also

- [Screen reference](../../../docs/Screen.md)
- [UI examples](../README.md)
