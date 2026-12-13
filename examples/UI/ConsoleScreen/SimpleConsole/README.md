# SimpleConsole Example

A console that prints a status line every three seconds and answers each button with a line of its own.

## What You'll Learn

- How to derive a class from `ConsoleScreen` and write to it with `print()` and `println()`
- Why the first output belongs in `_executeOnce()` and not in the constructor
- How to color text with `setTextColor()`
- What a console does when its page is full
- How to give the buttons jobs of your own and still let the console turn its pages

## What It Does

- Shortly after it opens, the console clears itself and prints a welcome text with the list of controls.
- Three seconds after the last status it prints the next one: a timestamp and one of four lines in turn, `[INFO] Demo running`, `[WARN] Free: 5432 B` with the free memory, `[DBUG] Message #12` with the message number and `[ERR ] Made-up error`. The tags take the colors `LoggerScreen` gives these levels, from `UITheme.h`. A second line shows a made-up temperature, marked "(sim)", and the uptime. On a small display, 128 pixels or less in either dimension, a status is the tagged line alone, without the timestamp and the second line, so that it fits one row of 21 columns.
- When the page is full, a prompt takes the place of the footer, or of the bottom of the content area on a small display, which has no footer: it counts five seconds down and shows the hints `[<] Pause` and `[>] Next`. After that time, or sooner on a button, the page is cleared and the output goes on at the top.
- On a small display a page that waits holds five lines, or thirteen on 160x128, and only the welcome text waits there. It leaves out its blank lines, and once it is written the status and button lines use `PAGING_AUTO_CLEAR`: a full page stays until the next line comes, which clears it, so the buttons do their jobs at once. Every fixed text fits 21 columns.

## Controls

The sketch does not activate the joystick. Its footer shows the labels `[M] Clear`, `[^v] Info`, `[<] Help` and `[>] Test`.

| Hint | Input | Action |
| --- | --- | --- |
| `[M] Clear` | MENU | Clears the console, prints the welcome text and starts counting messages again |
| `[^v] Info` | UP | Prints the number of messages, and the uptime on the line under it |
| `[^v] Info` | DOWN | Prints the free memory |
| `[<] Help` | LEFT | Prints the welcome text again |
| `[>] Test` | RIGHT | Prints a test message |

While a page waits to be turned, a press belongs to the page: LEFT holds the countdown, every other button turns the page, and none of them does its own job.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `SimpleConsole.ino`

## The Code

The constructor only sets the title and the footer labels. Everything that draws waits for `_executeOnce()`, which the console calls once the screen is open:

```cpp
setConsoleBackground(0x0000); // Black background
setTextColor(0xFFFF);         // White text
setTextSize(1);
setTabSize(4);

// It's the proper place for initial display operations
cls();
_showWelcomeMessage();
```

The colors are raw RGB565 values. The console converts them for the display when it draws, so they are not passed through `M1Shield.convertColor()`.

`actionTaken()` asks the parent first, so that a waiting page gets the press:

```cpp
const bool pageWaited = isWaitingForPaging();
Screen *backScreen = ConsoleScreen::actionTaken(action, offsetX, offsetY);
if (backScreen != nullptr || pageWaited)
{
    return backScreen;
}
```

## See Also

- [ComprehensiveConsole](../ComprehensiveConsole/README.md): paging modes, tabs and auto-forward
- [ConsoleScreen examples](../README.md)
- [ConsoleScreen reference](../../../../docs/ConsoleScreen.md)
