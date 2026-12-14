# UI Examples

Twenty sketches for the screens of the M1Shield UI. Each of the ten folders has a Simple sketch and a Comprehensive one.

## What You'll Learn

- How a sketch starts the shield, creates a screen and hands it to `M1Shield`
- Which class to derive from: a free-form screen, a screen with regions, a menu, a bar of buttons or a console
- How to show log lines, text files, hex dumps and the folders of an SD card
- How one screen leads to the next and back
- How the screens name their controls

## What It Does

| Folder | Sketch | What it does |
| --- | --- | --- |
| [Screen](Screen/README.md) | [SimpleScreen](Screen/SimpleScreen/README.md) | Counts button presses and steps the LED through its colors. |
| | [ComprehensiveScreen](Screen/ComprehensiveScreen/README.md) | Lists two demos: one shows every input as it arrives, the other animates a ball. |
| [ContentScreen](ContentScreen/README.md) | [SimpleContent](ContentScreen/SimpleContent/README.md) | Two screens that lead to each other and show an alert, a notification and a confirmation. |
| | [ComprehensiveContent](ContentScreen/ComprehensiveContent/README.md) | One screen that draws six modes: option lists, bars, a chart and a circle to move. |
| [MenuScreen](MenuScreen/README.md) | [SimpleMenu](MenuScreen/SimpleMenu/README.md) | A menu of five items that set the color of the LED. |
| | [ComprehensiveMenu](MenuScreen/ComprehensiveMenu/README.md) | A settings menu with values, disabled items, dialogs and a submenu. |
| [ButtonScreen](ButtonScreen/README.md) | [SimpleButtonScreen](ButtonScreen/SimpleButtonScreen/README.md) | A bar of six buttons with values, one of them disabled, and a screen for the button that was activated. |
| | [ComprehensiveButtonScreen](ButtonScreen/ComprehensiveButtonScreen/README.md) | Two bars over shared settings, with values that change and buttons that other settings disable. |
| [ConsoleScreen](ConsoleScreen/README.md) | [SimpleConsole](ConsoleScreen/SimpleConsole/README.md) | Prints a status line every three seconds and a line for each button. |
| | [ComprehensiveConsole](ConsoleScreen/ComprehensiveConsole/README.md) | Seven modes of output with all four paging modes, tabs, background colors and auto-forward. |
| [LoggerScreen](LoggerScreen/README.md) | [SimpleLoggerScreen](LoggerScreen/SimpleLoggerScreen/README.md) | Logs one line at each of the four levels to the display. |
| | [ComprehensiveLoggerScreen](LoggerScreen/ComprehensiveLoggerScreen/README.md) | Fills a buffer of log lines before the screen is shown and prints it when the screen opens. |
| [TextFileViewer](TextFileViewer/README.md) | [SimpleTextFileViewer](TextFileViewer/SimpleTextFileViewer/README.md) | Shows `readme.txt` from the SD card a page at a time. |
| | [ComprehensiveTextFileViewer](TextFileViewer/ComprehensiveTextFileViewer/README.md) | A menu of four text files; the log opens in a viewer that follows the file. |
| [BinaryFileViewer](BinaryFileViewer/README.md) | [SimpleBinaryFileViewer](BinaryFileViewer/SimpleBinaryFileViewer/README.md) | Shows `firmware.bin` from the SD card as a hex dump. |
| | [ComprehensiveBinaryFileViewer](BinaryFileViewer/ComprehensiveBinaryFileViewer/README.md) | A menu of three files that open in a hex viewer with a jump and a position report. |
| [FileBrowser](FileBrowser/README.md) | [SimpleFileBrowser](FileBrowser/SimpleFileBrowser/README.md) | Browses the SD card and opens each file in the viewer for its type. |
| | [ComprehensiveFileBrowser](FileBrowser/ComprehensiveFileBrowser/README.md) | A menu of six browsers: confined to a folder, with a file selected, with other text extensions, and a subclass that filters the listing. |
| [RenderTargets](RenderTargets/README.md) | [SimpleRenderTargets](RenderTargets/SimpleRenderTargets/README.md) | Draws a console to the panel and to a second target that prints it to Serial. |
| | [ComprehensiveRenderTargets](RenderTargets/ComprehensiveRenderTargets/README.md) | Lists the render targets and switches them on and off; holds the code for a second panel. |

The classes build on each other:

```
Screen
+-- ContentScreen
    +-- MenuScreen
    |   +-- FileBrowser
    +-- ButtonScreen
    +-- ConsoleScreen
    |   +-- LoggerScreen
    +-- TextFileViewer
    +-- BinaryFileViewer
```

Every sketch has the same frame. One display provider is declared, `M1Shield.begin()` starts the shield with it, a screen is created with `new` and handed to `M1Shield.setScreen()`, and `loop()` calls `M1Shield.loop()`:

```cpp
#include <new>
#include <M1Shield.h>
#include <LoggerScreen.h>
#include <Display_ST7789_320x240.h>

Display_ST7789_320x240 displayProvider;

void setup()
{
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }

    M1Shield.setScreen(new (std::nothrow) LoggerScreen(F("Log")));
}

void loop()
{
    M1Shield.loop();
}
```

Three rules hold for all of them:

- **Screens are created with `new`, never as globals.** `M1Shield` owns the screen it is given: it closes and deletes it when the next one takes over. A screen therefore never keeps a pointer to another screen. It returns a new one from `actionTaken()`, or sets a function that builds one with `setBackScreen()`.
- **Colors are raw RGB565 values.** `drawText()`, `setTextColor()`, `setConsoleBackground()`, `notify()` and the setters of the viewers convert them for the display. Only what a sketch draws through `M1Shield.getGFX()` itself is converted with `M1Shield.convertColor()`.
- **Layout follows the display.** A small display, 128 pixels or less in either dimension, has a header of one line and no footer, except the bar of a `ButtonScreen`.

The library reports what goes wrong, a card that cannot be read or a pin that is taken, to the logger of `M1Shield`. A sketch that wants to see it on Serial adds a `SerialLogger` and calls `M1Shield.setLogger(logger)` before `M1Shield.begin()`, as the simple SD sketches do.

## Controls

The screens of the library name their controls as hints in the footer: a key in brackets and what it does. `[M]` is MENU, `[S]` is SELECT, `[^v]` is UP and DOWN, `[<>]` is LEFT and RIGHT. A footer shows only the hints that do something at that moment. A small display has no footer, except the bar of a `ButtonScreen`: there the hints show only under a message, such as an error, an empty top folder in the browser or an empty file in the hex viewer, and the prompt of a full console page takes the bottom of the content area.

| Screen | Controls |
| --- | --- |
| Menu, file browser | `[^v] Move`. `[S] Select`, or `[S] Open` in the browser: SELECT, the joystick press, LEFT or RIGHT. `[S] Retry` in the browser after a card or folder error, or a shortage of memory, and in an empty top folder. `[M] Up` in a browser without a back screen, where a folder is above: MENU goes there |
| Bar of buttons | LEFT and RIGHT move; SELECT, the joystick press, UP or DOWN activate |
| Text viewer | `[^v] Page`, `[<>] Scroll`, `[S] Auto` for auto-paging. `[^v] Retry` for a file without a page, which UP and DOWN count again |
| Hex viewer | `[^v] Page`, `[<>] Ends` for the first and the last page. `[S] Retry` after an error or for an empty file |
| Console with a full page | `[<] Pause` holds the timeout, `[>] Next` turns the page, `[Any] Next` where the page waits for a button |
| Alert | Any button dismisses it, the joystick press among them |
| Confirmation | LEFT or MENU answers with the left label; RIGHT, SELECT or the joystick press with the right one |
| All of these but the dialogs | MENU goes back, `[M] Back`, only where a back screen was set with `setBackScreen()`; the browser without one as above |

The direction buttons repeat while they are held. The joystick is off until a sketch calls `M1Shield.activateJoystick()`; from then on its directions work like the direction buttons in menus, the file browser, bars of buttons and the viewers, pushed to the left or the right it answers a confirmation with the label on that side, and on a console page that waits it holds the timeout to the left and turns the page to the right. No direction of the stick dismisses an alert. The joystick press answers the dialogs also while the joystick is off.

## Hardware Requirements

- Arduino Mega 2560. The library supports no other board.
- M1Shield with a display. Select its provider at the top of the sketch: uncomment exactly one and comment out the rest.
- A shield with the current pin map: revision 1.5, or a board checked as [Checking a Board](../../docs/Compatibility.md#checking-a-board) shows. On a board wired for the map before 1.4.0 the buttons go unread, and MENU on pin 10 shorts the blue LED output, held HIGH, to ground when pressed.
- An SD card (FAT16 or FAT32, see [SD Cards](../../docs/Compatibility.md#sd-cards)) for the TextFileViewer, BinaryFileViewer and FileBrowser sketches. Files and folders need 8.3 names.
- Serial Monitor at 115200 baud for what the sketches print.

None of these sketches reads or writes the Model I bus, and none needs a Model I to be connected.

## See Also

- Reference pages: [Screen](../../docs/Screen.md), [ContentScreen](../../docs/ContentScreen.md), [MenuScreen](../../docs/MenuScreen.md), [ButtonScreen](../../docs/ButtonScreen.md), [ConsoleScreen](../../docs/ConsoleScreen.md), [LoggerScreen](../../docs/LoggerScreen.md), [TextFileViewer](../../docs/TextFileViewer.md), [BinaryFileViewer](../../docs/BinaryFileViewer.md), [FileBrowser](../../docs/FileBrowser.md), [RenderTarget](../../docs/RenderTarget.md)
- [M1Shield](../../docs/M1Shield.md) and [DisplayProvider](../../docs/DisplayProvider.md): the shield and the panels it supports
- [M1Shield examples](../M1Shield/README.md): the buttons, the LED and the display without a screen class
- [Logger examples](../Logger/README.md): logging to Serial and to the SD card
- [Troubleshooting](../../docs/Troubleshooting.md): what to check when something does not work
- [All examples](../README.md)
