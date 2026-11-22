# ButtonScreen Examples

`ButtonScreen` is a `ContentScreen` whose footer is a bar of buttons side by side. The labels are set with `setButtonItems()`. A class derived from it draws the content area and answers one question: which screen follows when button `index` is activated. It may also show a value under each label, and disable buttons.

The bar holds one button for every 100 pixels of display width: three on a display 320 pixels wide, one on a display 128 pixels wide. A triangle at an end of the bar marks buttons that lie beyond it. The bar takes the whole footer, so a sketch that wants to show hints draws them in the content area.

## Sketches

| Sketch | What it shows |
| --- | --- |
| [SimpleButtonScreen](SimpleButtonScreen/README.md) | A bar of six buttons with fixed values, one of them disabled, and a screen that names the button that was activated. |
| [ComprehensiveButtonScreen](ComprehensiveButtonScreen/README.md) | Two button bars over shared settings: values that change, buttons that are disabled by other settings, and four kinds of screens behind the buttons. |

## Controls

These are the controls of every `ButtonScreen`.

| Hint | Input | Action |
| --- | --- | --- |
| `[<>] Move` | LEFT, RIGHT | Select the previous or next enabled button, wrapping at the ends |
| `[S] Select` | SELECT, joystick press, UP, DOWN | Activate the selected button |
| `[M] Back` | MENU | Go to the back screen where one was set with `setBackScreen()`; without one the class is asked with index -1 |

LEFT and RIGHT repeat while they are held. The joystick moves and activates like the buttons once the sketch has called `M1Shield.activateJoystick()`.

## See Also

- [ButtonScreen reference](../../../docs/ButtonScreen.md)
- [MenuScreen examples](../MenuScreen/README.md): the same idea with rows from top to bottom
- [UI examples](../README.md)
