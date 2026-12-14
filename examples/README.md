# Examples

41 sketches for the TRS-80 Model1 library, in four folders. Most classes have a Simple sketch for the first steps and a Comprehensive one that goes through what the class offers. Every sketch folder has a README that says what the sketch does, what it needs and how it is controlled.

## What You'll Learn

- How to start the M1Shield and use its display, buttons, joystick and LED
- How to take the Model I bus and read and write memory, the ROMs, the keyboard, the screen and the cassette port
- How to build a user interface from the screen classes of the library
- How to log to the Serial Monitor, to the display and to the SD card

## What It Does

### [M1Shield](M1Shield/README.md)

The shield itself, without a screen class. Only SupportReport asks for the Model I, and it drives none of its lines.

| Sketch | What it does |
| --- | --- |
| [SimpleM1Shield](M1Shield/SimpleM1Shield/README.md) | Reports every button and joystick input on Serial, sets the LED and draws on the display. |
| [ComprehensiveM1Shield](M1Shield/ComprehensiveM1Shield/README.md) | Keeps input statistics, shows three display pages and prints diagnostics on Serial at intervals. |
| [SupportReport](M1Shield/SupportReport/README.md) | Prints what a bug report asks for: versions, clock and board entry, chip signature, free memory, display, SD card, inputs and Model I state. |

### [Model1](Model1/README.md)

The Model I through its 40-pin edge connector. These sketches need a Model I that is switched on.

| Folder | Sketch | What it does |
| --- | --- | --- |
| [Model1](Model1/Model1/README.md) | [SimpleModel1](Model1/Model1/SimpleModel1/README.md) | Reads, writes, fills and copies Model I memory. |
| | [ComprehensiveModel1](Model1/Model1/ComprehensiveModel1/README.md) | Probes memory regions, requests interrupts, switches bus control signals, prints the state of the lines and times access. |
| [RAM](Model1/RAM/README.md) | [SimpleRAM](Model1/RAM/SimpleRAM/README.md) | Reads and writes RAM, keeps it refreshed while the TEST signal is active and runs a small memory test. |
| | [ComprehensiveRAM](Model1/RAM/ComprehensiveRAM/README.md) | Runs pattern tests, dumps regions, times access and runs a stability test of the RAM. |
| [ROM](Model1/ROM/README.md) | [SimpleROM](Model1/ROM/SimpleROM/README.md) | Identifies the ROM set and prints its checksums. |
| | [ComprehensiveROM](Model1/ROM/ComprehensiveROM/README.md) | Prints the checksums, a dump of the content and the addresses of the ROMs, sums ROM A through a function of the sketch, and checks that the checksums stay the same. |
| | [ROMDumper](Model1/ROM/ROMDumper/README.md) | Writes the ROMs to the SD card, all four in one file and each in a file of its own, and the video memory to a sixth. |
| [Keyboard](Model1/Keyboard/README.md) | [SimpleKeyboard](Model1/Keyboard/SimpleKeyboard/README.md) | Reads key presses in two ways and reports them on Serial. |
| | [ComprehensiveKeyboard](Model1/Keyboard/ComprehensiveKeyboard/README.md) | Reports key press statistics, key combinations, a typing analysis and the key matrix on Serial. |
| [Video](Model1/Video/README.md) | [SimpleVideo](Model1/Video/SimpleVideo/README.md) | Clears the Model I screen, prints text, positions the cursor and scrolls. |
| | [ComprehensiveVideo](Model1/Video/ComprehensiveVideo/README.md) | Converts characters, dumps video memory, queries the viewport, switches the character mode and draws the graphics characters. |
| [ViewPort](Model1/ViewPort/README.md) | [SimpleViewPort](Model1/ViewPort/SimpleViewPort/README.md) | Keeps video output inside one rectangular area of the screen. |
| | [ComprehensiveViewPort](Model1/ViewPort/ComprehensiveViewPort/README.md) | Uses several viewports, translates coordinates, reads viewport memory and tries edge cases. |
| [Cassette](Model1/Cassette/README.md) | [SimpleCassette](Model1/Cassette/SimpleCassette/README.md) | Switches the character mode, plays a scale and single tones and switches the cassette remote. |
| | [ComprehensiveCassette](Model1/Cassette/ComprehensiveCassette/README.md) | Times mode switches and plays tones, a melody from flash and generated melodies, and polls the cassette input. |

### [UI](UI/README.md)

The screen classes, on the display of the shield. None of these sketches needs a Model I.

| Folder | Sketch | What it does |
| --- | --- | --- |
| [Screen](UI/Screen/README.md) | [SimpleScreen](UI/Screen/SimpleScreen/README.md) | Counts button presses and steps the LED through its colors. |
| | [ComprehensiveScreen](UI/Screen/ComprehensiveScreen/README.md) | Lists two demos: one shows every input as it arrives, the other animates a ball. |
| [ContentScreen](UI/ContentScreen/README.md) | [SimpleContent](UI/ContentScreen/SimpleContent/README.md) | Two screens that lead to each other and show an alert, a notification and a confirmation. |
| | [ComprehensiveContent](UI/ContentScreen/ComprehensiveContent/README.md) | One screen that draws six modes: option lists, bars, a chart and a circle to move. |
| [MenuScreen](UI/MenuScreen/README.md) | [SimpleMenu](UI/MenuScreen/SimpleMenu/README.md) | A menu of five items that set the color of the LED. |
| | [ComprehensiveMenu](UI/MenuScreen/ComprehensiveMenu/README.md) | A settings menu with values, disabled items, dialogs and a submenu. |
| [ButtonScreen](UI/ButtonScreen/README.md) | [SimpleButtonScreen](UI/ButtonScreen/SimpleButtonScreen/README.md) | A bar of six buttons with values, one of them disabled, and a screen for the button that was activated. |
| | [ComprehensiveButtonScreen](UI/ButtonScreen/ComprehensiveButtonScreen/README.md) | Two bars over shared settings, with values that change and buttons that other settings disable. |
| [ConsoleScreen](UI/ConsoleScreen/README.md) | [SimpleConsole](UI/ConsoleScreen/SimpleConsole/README.md) | Prints a status line every three seconds and a line for each button. |
| | [ComprehensiveConsole](UI/ConsoleScreen/ComprehensiveConsole/README.md) | Seven modes of output with all four paging modes, tabs, background colors and auto-forward. |
| [LoggerScreen](UI/LoggerScreen/README.md) | [SimpleLoggerScreen](UI/LoggerScreen/SimpleLoggerScreen/README.md) | Logs one line at each of the four levels to the display. |
| | [ComprehensiveLoggerScreen](UI/LoggerScreen/ComprehensiveLoggerScreen/README.md) | Fills a buffer of log lines before the screen is shown and prints it when the screen opens. |
| [TextFileViewer](UI/TextFileViewer/README.md) | [SimpleTextFileViewer](UI/TextFileViewer/SimpleTextFileViewer/README.md) | Shows `readme.txt` from the SD card a page at a time. |
| | [ComprehensiveTextFileViewer](UI/TextFileViewer/ComprehensiveTextFileViewer/README.md) | A menu of four text files; the log opens in a viewer that follows the file. |
| [BinaryFileViewer](UI/BinaryFileViewer/README.md) | [SimpleBinaryFileViewer](UI/BinaryFileViewer/SimpleBinaryFileViewer/README.md) | Shows `firmware.bin` from the SD card as a hex dump. |
| | [ComprehensiveBinaryFileViewer](UI/BinaryFileViewer/ComprehensiveBinaryFileViewer/README.md) | A menu of three files that open in a hex viewer with a jump and a position report. |
| [FileBrowser](UI/FileBrowser/README.md) | [SimpleFileBrowser](UI/FileBrowser/SimpleFileBrowser/README.md) | Browses the SD card and opens each file in the viewer for its type. |
| | [ComprehensiveFileBrowser](UI/FileBrowser/ComprehensiveFileBrowser/README.md) | A menu of six browsers: confined to a folder, with a file selected, with other text extensions, and a subclass that filters the listing. |
| [RenderTargets](UI/RenderTargets/README.md) | [SimpleRenderTargets](UI/RenderTargets/SimpleRenderTargets/README.md) | Draws a console to the panel and to a second target that prints it to Serial. |
| | [ComprehensiveRenderTargets](UI/RenderTargets/ComprehensiveRenderTargets/README.md) | Lists the render targets and switches them on and off; holds the code for a second panel. |

### [Logger](Logger/README.md)

The loggers of the library.

| Sketch | What it does |
| --- | --- |
| [SerialLogger](Logger/SerialLogger/README.md) | Logs messages of the sketch and of `Model1` on the Serial Monitor. |
| [SDCardLogger](Logger/SDCardLogger/README.md) | Logs to a file on the SD card and to the Serial Monitor at once. |
| [CompositeLogger](Logger/CompositeLogger/README.md) | Writes one log call to the Serial Monitor and to a `LoggerScreen` on the display. |

### Where to Start

- With the shield alone: [SimpleM1Shield](M1Shield/SimpleM1Shield/README.md), then [SimpleScreen](UI/Screen/SimpleScreen/README.md) and [SimpleMenu](UI/MenuScreen/SimpleMenu/README.md).
- With a Model I connected: [SimpleModel1](Model1/Model1/SimpleModel1/README.md), then [SimpleROM](Model1/ROM/SimpleROM/README.md) and [SimpleVideo](Model1/Video/SimpleVideo/README.md).
- When something does not work: [Troubleshooting](../docs/Troubleshooting.md) goes through the usual causes, [SerialLogger](Logger/SerialLogger/README.md) shows how the library says why it refused a call, and [SupportReport](M1Shield/SupportReport/README.md) prints what a bug report asks for.

## Hardware Requirements

- Arduino Mega 2560. The library supports no other board.
- The M1Shield with one of the [supported displays](../docs/Compatibility.md#display-providers), for the M1Shield and UI sketches and for those that log to the display: revision 1.5, or a board checked as [Checking a Board](../docs/Compatibility.md#checking-a-board) shows. On a board wired for the map before 1.4.0 the buttons go unread, and a press of MENU shorts a driven output.
- A TRS-80 Model I that is switched on, for the Model1 sketches, connected through the M1Shield or wired as in the [Pin Mapping](../docs/PinMapping.md).
- An SD card (FAT16 or FAT32, see [SD Cards](../docs/Compatibility.md#sd-cards)) for the file viewer, file browser, SDCardLogger and ROMDumper sketches. The files of [`extras/workbench/cards/files/`](../extras/workbench/README.md#the-cards), copied with their folders to the root folder of the card, are the card the viewer and browser sketches expect.
- Serial Monitor at 115200 baud. Every sketch that prints uses this rate.
- Without the hardware: every sketch folder has a bench for Patchbay, a simulator that is not published yet, with the display, the joystick, an SD card and, where the sketch needs one, a Model I. See [Patchbay Benches](../extras/workbench/README.md).

## See Also

- [Library documentation](../docs/README.md): one page for each class
- [Pin Mapping](../docs/PinMapping.md): how the Mega is wired to the Model I and what the shield uses
- [Troubleshooting](../docs/Troubleshooting.md): what to check when something does not work
- [Compatibility](../docs/Compatibility.md): the versions the library is built with, and the supported displays
- [Main README](../README.md)
