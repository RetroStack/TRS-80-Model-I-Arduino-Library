# ComprehensiveScreen Example

Three screens derived from `Screen`: a list of demos, a demo that shows every input as it arrives, and a demo that animates a ball in `loop()`.

## What You'll Learn

- How one screen leads to another: `actionTaken()` returns the next screen, created with `new`
- What `actionTaken()` is given: the bits of `ActionTaken` and the joystick offsets
- How to override `open()` and `close()` and call the base class from them, first in `open()`
- How to log in the form of the library's own lines with `ILogger::logInfoF()`
- How to redraw a part of the display on every render target with `M1Shield.renderAll()`, over the old picture instead of clearing it first
- How to lay a screen out differently with `isSmallDisplay()`

## What It Does

- **List of demos** (`ComprehensiveScreen`): shows "Input Demo" and "Animation Demo" with the selected one between `>>` and `<<`. A move draws only the two rows again, with `M1Shield.renderAll()`, over the old ones: each row has the background color behind its text and is as wide as `>> Animation Demo <<`, so the old markers are covered without clearing the screen. `open()` and `close()` log the activation and how long the screen was open to the `SerialLogger` the sketch gives to `M1Shield`, and the list logs the demo it launches and a press of LEFT, RIGHT or the stick. The lines have the form of the library's own, the class, the title of the screen and the function, for example `[INFO] ComprehensiveScreen[Comprehensive Screen Demo]: open(): activation 1`. The "Activations" line shows how often the list was opened since the start, 1 at first and one more after every return from a demo, the same number as the log line. Every return creates a new list, so the counter is a static member that all of them share, and `open()` counts before `Screen::open()` draws the first frame.
- **Input demo** (`InputDemoScreen`): draws the six buttons and the joystick. A pressed button lights up in its color and stays lit until a second has passed without an input, the dot in the joystick circle follows the stick, and the status lines show the number of inputs and the time between the last two, as "Since previous: N ms", the first input timed from the opening of the demo and `--` before it. Every input is also printed to Serial with its action bits and offsets. A small display shows the name of the last input, the first letters of the lit buttons and the joystick offsets as text.
- **Animation demo** (`AnimationDemoScreen`): shows the title and the speed, `Speed 1/5` to `Speed 5/5`, on its top line, a small display the speed alone. Below it a ball bounces off the edges and changes color with every bounce. The line of statistics shows the frames per second, measured every 500 ms, and the highest and the lowest rate so far; each shows `--` until the first measurement. `close()` prints the final numbers to Serial.

## Controls

The sketch calls `M1Shield.activateJoystick()`. The list moves with the buttons and with the stick, which it reads through `UP_ANY` and `DOWN_ANY`, and opens a demo with SELECT, as the library's menus do, or with MENU. The animation demo acts on the buttons and the joystick press; the stick itself is shown by the input demo. Each screen draws its hints itself.

| Screen | Hint | Input | Action |
| --- | --- | --- | --- |
| List | `[^v] Move` | UP, DOWN, on the buttons or the stick | Select the other demo |
| List | `[S] Launch demo` | SELECT or MENU | Open the selected demo |
| Input demo | `[S] twice: Back` | SELECT, again while it is still lit | Back to the list |
| Input demo | | every other input | Shown and counted |
| Animation demo | `[^v] Speed` | UP, DOWN | Speed 1 to 5 |
| Animation demo | `[<] Stats` | LEFT | Show or hide the line of statistics |
| Animation demo | `[>] Reset` | RIGHT | Ball back to the center, statistics cleared |
| Animation demo | `[Joy] Pause` | joystick press | Pause or resume |
| Animation demo | `[M] Back` | MENU | Back to the list |

A small display shows only `[M]Back [Joy]Pause` in the animation demo; the other controls work all the same.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveScreen.ino`
- Serial Monitor at 115200 baud for the log lines and the list of controls

## The Code

A screen never keeps or deletes another screen. It returns a new one, and `M1Shield` closes and deletes the screen that returned it. When there is no memory for the demo, the list returns `nullptr`, stays, and logs an error with `_logAllocFailure()` in place of the launch:

```cpp
switch (_currentDemo)
{
case 0:
    demo = new (std::nothrow) InputDemoScreen();
    break;
case 1:
    demo = new (std::nothrow) AnimationDemoScreen();
    break;
default: // _currentDemo stays below DEMO_COUNT
    break;
}

// Without the memory for the demo M1Shield gets nullptr and the list
// stays. _logAllocFailure() says so, and logs nothing without a logger.
if (!demo)
{
    _logAllocFailure(F("ComprehensiveScreen[%s]: _launchSelectedDemo(): cannot allocate the demo screen; the list stays"));
    return nullptr;
}
```

The demos go back the same way, with `return new (std::nothrow) ComprehensiveScreen();`.

## See Also

- [SimpleScreen](../SimpleScreen/README.md): the same base class in one small screen
- [Screen examples](../README.md)
- [Screen reference](../../../../docs/Screen.md)
- [M1Shield reference](../../../../docs/M1Shield.md): `setScreen()`, `renderAll()` and the joystick
