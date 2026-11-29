# ComprehensiveConsole Example

One console with seven modes of output. It uses two paging modes, tab stops, a background color and auto-forward.

## What You'll Learn

- How to choose what a full page does with `setPagingMode()`
- How to line up columns with tabs and `setTabSize()`
- How to set a console background with `setConsoleBackground()`
- What `setAutoForward()` does on a console
- How to combine your own button handling with the paging of the console

## What It Does

The console has a very dark blue background and a tab size of 8. Shortly after it opens it prints an introduction and starts the first mode. Every mode prints a heading when it is entered and then a line at its own pace:

| Mode | Every | Output |
| --- | --- | --- |
| Welcome | 2 s | The list of modes when entered, then a counter and whether auto-mode is on |
| System Log | 1.5 s | Four made-up log lines in turn, as `[INFO]`, `[WARN]`, `[DBUG]` and `[ERR ]` in the colors `LoggerScreen` gives these levels |
| Data Stream | 0.8 s | Five simulated sensor values, separated by tabs |
| Interactive | 3 s | A waiting line, and every third time the uptime, message count and mode number |
| Paging Demo | 1 s | The list of paging modes when entered; then it switches to `PAGING_WAIT_BUTTON`, counts steps up to 10, switches back and starts over |
| Performance | 2 s | Messages per second and the total |
| Color Demo | 1.2 s | Seven colors when entered, then one line per color with its RGB565 value |

- All modes but the paging demo use `PAGING_AUTO_CLEAR`: a full page stays until the next line arrives and is then cleared. In the paging demo a full page waits with the prompt `[Any] Next`.
- With auto-mode on, the console moves to the next mode every 15 seconds.
- Auto-forward is set to five seconds. The sketch has no screen to forward to, so what arrives is a MENU press: the progress bar fills, then the status line is printed once. A button pressed before that cancels it.

## Controls

The sketch activates the joystick, but the console acts on the buttons only. Its footer shows the labels `[M] Status`, `[^v] Mode`, `[<] Clear` and `[>] Auto`.

| Hint | Input | Action |
| --- | --- | --- |
| `[^v] Mode` | UP, DOWN | Previous or next mode, wrapping at the ends |
| `[<] Clear` | LEFT | Clears the console |
| `[>] Auto` | RIGHT | Switches auto-mode on or off |
| `[M] Status` | MENU | Prints the uptime, message count and mode number |
| `[Any] Next` | any button | Turns a page that waits in the paging demo, and does nothing else |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveConsole.ino`

## The Code

The constructor configures the console; none of this draws:

```cpp
setTitleF(F("Comprehensive Console"));
setConsoleBackground(0x0008); // Very dark blue
setTextColor(0xFFFF);         // White text
setTextSize(1);
setTabSize(8);

// Start with PAGING_AUTO_CLEAR mode
setPagingMode(PAGING_AUTO_CLEAR);

// Enable auto-forward with 5 second delay
setAutoForward(true, 5000);
```

A mode that must not be held up by a waiting page sets its paging mode when it is entered:

```cpp
if (newMode != MODE_PAGING_DEMO)
{
    setPagingMode(PAGING_AUTO_CLEAR);
    _pagingDemoActive = false;
    _pagingStep = 0;
}
```

## See Also

- [SimpleConsole](../SimpleConsole/README.md): the default paging and a handful of colors
- [ConsoleScreen examples](../README.md)
- [ConsoleScreen reference](../../../../docs/ConsoleScreen.md)
