# MenuScreen Examples

Two sketches for the `MenuScreen` class: a small menu, and one that uses everything the class offers.

## What You'll Learn

- How to set the items of a menu and act on the one that is activated
- How to show a value beside an item and how to disable items
- How to open a submenu and lead back from it

## What It Does

| Sketch | What it does |
| --- | --- |
| [SimpleMenu](SimpleMenu/README.md) | A menu of five items that set the color of the LED. |
| [ComprehensiveMenu](ComprehensiveMenu/README.md) | A settings menu of ten items with values, disabled items, dialogs and a submenu with a way back. |

`MenuScreen` is a `ContentScreen` that shows a list of items, one row each, and moves a selection through it. A class derived from it sets the items and answers one question: which screen follows when item `index` is activated. It may also give an item a value that is shown at the right end of its row, and disable items.

A menu with more items than a page holds shows the position of the selection in the header as `n/N`. The footer shows the hints for the controls that do something at that moment; a small display (128 pixels or less in either dimension) has no footer and shows hints only under an error message.

## Controls

These are the controls of every `MenuScreen`.

| Hint | Input | Action |
| --- | --- | --- |
| `[^v] Move` | UP, DOWN | Select the previous or next enabled item, wrapping at the ends |
| `[S] Select` | SELECT, joystick press, LEFT, RIGHT | Activate the selected item |
| `[M] Back` | MENU | Go to the back screen. The hint is shown only where one was set with `setBackScreen()`; without one the class is asked with index -1 |

UP and DOWN repeat while they are held. The joystick moves and activates like the buttons once the sketch has called `M1Shield.activateJoystick()`.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays

## See Also

- [MenuScreen reference](../../../docs/MenuScreen.md)
- [ContentScreen examples](../ContentScreen/README.md): the header, footer and dialogs a menu inherits
- [UI examples](../README.md)
