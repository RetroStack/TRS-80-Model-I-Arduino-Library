# Screen Examples

`Screen` is the base class of every screen of the M1Shield UI. A class derived from it draws the whole display itself in `_drawScreen()`, is called continuously through `loop()` and receives every button and joystick input in `actionTaken()`. It has no header, footer or dialogs: those come with [ContentScreen](../ContentScreen/README.md).

## Sketches

| Sketch | What it shows |
| --- | --- |
| [SimpleScreen](SimpleScreen/README.md) | One screen that counts button presses and steps the LED through its colors. |
| [ComprehensiveScreen](ComprehensiveScreen/README.md) | A list of two demos, one that shows every input as it arrives and one that animates a ball in `loop()`. |

## See Also

- [Screen reference](../../../docs/Screen.md)
- [UI examples](../README.md)
