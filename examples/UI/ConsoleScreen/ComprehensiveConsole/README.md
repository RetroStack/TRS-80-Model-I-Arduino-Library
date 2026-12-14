# ComprehensiveConsole Example

One console with seven modes of output, after an intro that moves on to it by itself. It uses all four paging modes, tab stops, a background color, text on a background of its own and auto-forward.

## What You'll Learn

- How to choose what a full page does with `setPagingMode()`
- How long a full page waits with `PAGING_WAIT_TIMEOUT` and `setPagingTimeout()`
- How to line up columns with tabs and `setTabSize()`
- How to set a console background with `setConsoleBackground()`
- How to give text a background color of its own with `setTextColor(foreground, background)`
- How a console moves on by itself with `setAutoForward()` and `setBackScreen()`
- How to combine your own button handling with the paging of the console

## What It Does

The sketch opens `IntroConsole`, which says what follows. Its back screen is the demo console, and auto-forward goes there five seconds after the intro is written: the progress bar fills, then the demo opens. MENU opens it at once. Any other input before then stops the countdown for good, and MENU is left to move on.

The demo console has a very dark blue background and a tab size of 8. Shortly after it opens it prints an introduction and starts the first mode. Every mode starts on a fresh page, prints a heading and then a line at its own pace:

| Mode | Every | Output |
| --- | --- | --- |
| Welcome | 2 s | The list of modes when entered, then a counter and whether auto-mode is on |
| System Log | 1.5 s | Four made-up log lines in turn, as `[INFO]`, `[WARN]`, `[DBUG]` and `[ERR ]` in the colors `LoggerScreen` gives these levels |
| Data Stream | 0.8 s | Five simulated sensor values in columns that tabs line up, from the first column and without a timestamp, so that all five fit one line of a 320x240 display |
| Interactive | 3 s | A waiting line, and every third time the uptime, message count and mode number |
| Paging Demo | 1 s | The list of paging modes when entered; then it switches to `PAGING_WAIT_BUTTON` and counts steps, `Step 3 of 20`, up to 10, then to `PAGING_WAIT_TIMEOUT` with a timeout of 3 seconds and counts on to 20, switches back and starts over |
| Performance | 2 s | Messages per second and the total |
| Color Demo | 1.2 s | Seven colors on two lines and a text in black on yellow when entered, then one line per color with its RGB565 value, `#3 RGB565 0x841F` |

- The intro, and the heading and first text of every mode, are written under `PAGING_WAIT_BOTH`, the default: a page they fill waits five seconds or for a button, so that they can be read on a small display too.
- The lines that follow use `PAGING_AUTO_CLEAR`: a full page stays until the next line arrives and is then cleared. In the paging demo a full page waits with the prompt `[Any] Next` up to step 10, and from step 11 for three seconds with a countdown. The paging demo shortens the timeout; every mode sets the five seconds again for its first text.
- With auto-mode on, the console moves to the next mode every 15 seconds.
- Every fixed text, the first text, the headings, the lists and the lines about the controls, fits the 21 columns of a 128x64 display. There the first text leaves out its blank lines and takes three pages of five lines, and the palette puts two colors on a row. The running lines of the modes are longer and take two or three rows there; they are written under `PAGING_AUTO_CLEAR` and never wait.

## Controls

The sketch activates the joystick, and the demo console treats its directions like the buttons. The intro shows the label `[M] Start`; the demo console shows `[M] Status`, `[^v] Mode`, `[<] Clear` and `[>] Auto`.

| Screen | Hint | Input | Action |
| --- | --- | --- | --- |
| Intro | `[M] Start` | MENU | Opens the demo at once |
| Intro | | any other input | Stops the countdown to the demo |
| Demo | `[^v] Mode` | UP, DOWN, joystick up and down | Previous or next mode, wrapping at the ends |
| Demo | `[<] Clear` | LEFT, joystick left | Clears the console |
| Demo | `[>] Auto` | RIGHT, joystick right | Switches auto-mode on or off |
| Demo | `[M] Status` | MENU | Prints the uptime, message count and mode number |
| Both | `[<] Pause` | LEFT, joystick left | Holds the countdown of a page of first text that waits |
| Both | `[>] Next` | RIGHT, joystick right, any other button | Turns that page |
| Demo | `[Any] Next` | any button, joystick left or right | Turns a page that waits in the paging demo, up to step 10 |
| Demo | `[<] Pause` | LEFT, joystick left | Holds the countdown of a page that waits in the paging demo from step 11 |
| Demo | `[>] Next` | RIGHT, joystick right | Turns that page at once; the other buttons do not |

While a page waits to be turned, a press belongs to the page and does nothing else.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveConsole.ino`

## The Code

The intro gets its way forward in its constructor. MENU and the auto-forward both lead to the back screen:

```cpp
setBackScreen(startDemo);
setAutoForward(true, 5000);
```

The constructor of the demo console configures it; none of this draws:

```cpp
setTitleF(F("Console Demo"));
setConsoleBackground(0x0008); // Very dark blue
setTextColor(0xFFFF);         // White text
setTextSize(1);
setTabSize(8);
```

Once a mode's first text has been read, its lines must not be held up by a waiting page:

```cpp
if (_currentMode != MODE_PAGING_DEMO && !isWaitingForPaging())
{
    setPagingMode(PAGING_AUTO_CLEAR);
}
```

## See Also

- [SimpleConsole](../SimpleConsole/README.md): the default paging and a handful of colors
- [ConsoleScreen examples](../README.md)
- [ConsoleScreen reference](../../../../docs/ConsoleScreen.md)
