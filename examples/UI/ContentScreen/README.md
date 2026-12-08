# ContentScreen Examples

Two sketches for the `ContentScreen` class: two small screens with feedback, and one screen that draws six modes.

## What You'll Learn

- How to draw the content area of a screen and leave the rest to the class
- How to show notifications, alerts and confirmations
- How to use the footer labels, the progress bar and a second content area

## What It Does

| Sketch | What it does |
| --- | --- |
| [SimpleContent](SimpleContent/README.md) | Two screens that lead to each other and show an alert, a notification and a confirmation. |
| [ComprehensiveContent](ComprehensiveContent/README.md) | One screen with six modes: two option lists, simulated data as bars and as a chart, system figures and a circle to move, with a second content area and the progress bar. |

`ContentScreen` lays a screen out in regions: a header with the title, a content area, a footer and a progress bar. A class derived from it draws only the content area, in `_drawContent()`, and handles its input in `actionTaken()`. `MenuScreen`, `ButtonScreen`, `ConsoleScreen` and the file screens are all built on it.

What it gives a screen:

- `drawText()` and `drawTextF()` for text at a position inside the content area. Their color is a raw RGB565 value, which the screen converts for the display.
- `setButtonItems()` for labels in the footer, and `setProgressValue()` for the bar.
- `notify()`: a message that takes the place of the footer for a time and does not wait.
- `alert()` and `confirm()`: dialogs that wait for a button. A message that is longer than one line is wrapped.
- An optional second content area below the first one.
- `setBackScreen()`: where the MENU button leads, for the classes that offer a way back.

A small display (128 pixels or less in either dimension) has a header of one line and no footer, except the bar of a `ButtonScreen`. Notifications and dialogs use the bottom of the content area there, and the bar under a `ButtonScreen`.

## Controls

`ContentScreen` leaves the buttons to the class derived from it. Only its dialogs have controls of their own:

| Dialog | Input | Action |
| --- | --- | --- |
| Alert | any button, the joystick press among them | Dismiss |
| Confirmation | LEFT, MENU | The left label ("Cancel" unless set) |
| Confirmation | RIGHT, SELECT, joystick press | The right label ("OK" unless set) |
| Confirmation | the stick pushed to the left or the right, once the sketch has called `M1Shield.activateJoystick()` | The label on that side |

No direction of the stick dismisses an alert, and up and down do not answer a confirmation.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays

## See Also

- [ContentScreen reference](../../../docs/ContentScreen.md)
- [Screen examples](../Screen/README.md): the base class, without regions
- [UI examples](../README.md)
