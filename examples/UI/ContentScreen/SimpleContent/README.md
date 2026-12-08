# SimpleContent Example

Two screens derived from `ContentScreen` that lead to each other. Between them they show the three kinds of feedback: an alert, a notification and a confirmation.

## What You'll Learn

- How to derive a class from `ContentScreen` and draw its content area in `_drawContent()`
- How to set the title of the header and the labels of the footer
- How to draw text with `drawTextF()`
- How to use `alertF()`, `notifyF()` and `confirmF()`
- How to switch between two screens

## What It Does

- **Simple Content** shows "Hello ContentScreen" and its two controls. UP opens the alert "Button pressed!", which stays until a button is pressed.
- **Second Screen** shows "Welcome to Screen 2", three lines about screen switching and its three controls. The lines below the title share the rows of the content area, so they stand closer together on the 320x170 panel; a small display leaves the three lines about screen switching out. UP shows the notification "Hello from screen 2" for three seconds. DOWN asks "Sure?" with the answers No and Yes and then shows the answer as a notification.
- MENU on either screen creates the other one.
- Both screens name their controls twice: as text in the content area and as labels in the footer. A small display has no footer and shows the text only.

## Controls

The sketch does not activate the joystick.

| Screen | Hint | Input | Action |
| --- | --- | --- | --- |
| Simple Content | `[^] Alert` | UP | Shows the alert |
| Simple Content | `[M] Screen 2` | MENU | Opens the second screen |
| Second Screen | `[^] Notify` | UP | Shows the notification |
| Second Screen | `[v] Confirm` | DOWN | Asks "Sure?" |
| Second Screen | `[M] Back` | MENU | Opens the first screen |
| Alert | | any button | Dismiss |
| Confirmation | | LEFT, MENU | No |
| Confirmation | | RIGHT, SELECT, joystick press | Yes |

While "Sure?" is up, MENU answers No and does not go back to the first screen.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `SimpleContent.ino`

## The Code

The footer labels are set in the constructor. The strings are copied, so the array can be a local:

```cpp
const __FlashStringHelper *buttons[] = {F("[M] Screen 2"), F("[^] Alert")};
setButtonItemsF(buttons, 2);
```

`drawTextF()` takes a position inside the content area, the text, a raw RGB565 color and a text size. The color is not passed through `M1Shield.convertColor()`: the screen converts it.

```cpp
drawTextF(x, small ? 2 : 10, F("Hello ContentScreen"), 0xFFFF, small ? 1 : 2);
```

`confirmF()` returns when the user has answered:

```cpp
ConfirmResult result = confirmF(F("Sure?"), F("No"), F("Yes"));
if (result == CONFIRM_RIGHT)
{
    notifyF(F("You chose Yes!"));
}
else
{
    notifyF(F("You chose No!"));
}
```

## See Also

- [ComprehensiveContent](../ComprehensiveContent/README.md): graphics, a second content area and the progress bar
- [ContentScreen examples](../README.md)
- [ContentScreen reference](../../../../docs/ContentScreen.md)
