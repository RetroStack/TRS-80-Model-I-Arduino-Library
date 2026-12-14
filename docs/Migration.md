# Migration

What a sketch written for an earlier version of the library has to change. Which versions have a tag is in the [Installation](../README.md#installation) section of the README; a sketch may also have been written against the source of a version without one. Each section below covers one step and starts with the compiler messages that step causes, quoted as avr-gcc 7.3 prints them, followed by what changes without a message. [CHANGELOG.md](../CHANGELOG.md) has every change of every step.

## Table of Contents

- [Where to Start](#where-to-start)
- [1.4.0: Wiring and Controls](#140-wiring-and-controls)
- [2.0.0](#200)
- [2.1.0](#210)
- [2.2.0](#220)
- [2.3.0](#230)
- [2.4.0](#240)
- [Unreleased](#unreleased)
- [See Also](#see-also)

## Where to Start

| The sketch was written for | Read                                              |
| -------------------------- | ------------------------------------------------- |
| 1.3.2, the tag             | Every section from [1.4.0](#140-wiring-and-controls) on |
| 1.4.0                      | [2.0.0](#200), [2.1.0](#210), [2.2.0](#220), [2.3.0](#230), [2.4.0](#240) and [Unreleased](#unreleased) |
| 2.0.0                      | [2.1.0](#210), [2.2.0](#220), [2.3.0](#230), [2.4.0](#240) and [Unreleased](#unreleased) |
| 2.1.0                      | [2.2.0](#220), [2.3.0](#230), [2.4.0](#240) and [Unreleased](#unreleased) |
| 2.2.0 or 2.2.1             | [2.3.0](#230), [2.4.0](#240) and [Unreleased](#unreleased) |
| 2.3.0                      | [2.4.0](#240) and [Unreleased](#unreleased)       |
| 2.4.0 or 2.4.1             | [Unreleased](#unreleased)                         |

Before anything else, check that the new copy of the library is the one that is built: [The Sketch Builds Another Copy of the Library](Troubleshooting.md#the-sketch-builds-another-copy-of-the-library) says how. A copy of 1.4.0 left in the libraries folder keeps compiling and gives none of the messages below.

## 1.4.0: Wiring and Controls

> **Warning:** 1.4.0 moved the pins of the bus and of the shield. OUT*, WR* and MUX went from Mega pins 38, 40 and 49 to 14, 15 and 16, and in the new map pins 38 and 49 are outputs of the shield: the display reset and the SD card select. A board wired for 1.3.2 that runs 1.4.0 or later drives lines of the Model I bus, and pins of its buttons as well, with or without a Model I: a press of MENU or UP shorts an output to ground. Compare the board with [Checking a Board](Compatibility.md#checking-a-board) before you run anything on it.

The 1.4.0 entry removes or renames no function a 1.3.2 sketch calls, so this step gives no compiler message. What changes:

- **Controls.** A `MenuScreen` also activates an item with SELECT, beside LEFT, RIGHT and the push of the joystick, and a `ButtonScreen` its button with SELECT, beside UP, DOWN and the push: the keys a 1.3.2 sketch relied on still work. The 1.4.0 entry of the changelog says that SELECT took their place; that held for the commit of the entry, and 1.4.0 as merged has them back beside SELECT. A `ConsoleScreen` is left with MENU only; LEFT no longer leaves it.
- **Dependencies.** `library.properties` names the libraries the code needs. An install from a ZIP or a clone brings none of them: install them with the Library Manager, as the [README](../README.md#installation) says.

## 2.0.0

| Compiler message | What changed | Write instead |
| ---------------- | ------------ | ------------- |
| `'class Display_ST7789_320x240' has no member named 'name'`, and the same for `width` and `height` | `DisplayProvider` renamed them | `getName()`, `getScreenWidth()`, `getScreenHeight()`; a provider of your own renames its overrides |
| `no matching function for call to 'SerialLogger::info(String, int&)'` | The `String` forms of the loggers take a message, not a format | `logger.info("x %d", n)` or `logger.infoF(F("x %d"), n)` |
| `'M1Shield' was not declared in this scope` | `Model1.h` and `FileBrowser.h` no longer include `M1Shield.h`, and neither do `Video.h`, `ROM.h`, `Keyboard.h` and `Cassette.h` through it | `#include <M1Shield.h>` |
| `'FileEntry' was not declared in this scope` | `FileEntry` is private to `FileBrowser` | Nothing outside the browser can use it |

Without a message:

- `ConsoleScreen::refresh()` and `FileBrowser::refresh()` are gone, so a call compiles to `Screen::refresh()`, which draws the screen again. Call `clearScreen()` to clear a console and `reloadDirectory()` to list a folder again.
- The include guards of `FileBrowser.h`, `TextFileViewer.h`, `BinaryFileViewer.h` and `Model1LowLevel.h` have other names. A sketch that tests one of them with `#ifdef` has to rename.
- `ConsoleScreen::isPagingWaiting()` and the two-argument `asmWait()` were removed in 2.0.0 and are back in 2.2.0: a call to either needs no change.

## 2.1.0

| Compiler message | What changed | Write instead |
| ---------------- | ------------ | ------------- |
| `conversion from 'const char [6]' to non-scalar type 'SDCardLogger' requested` | The constructors of `SDCardLogger`, `Display_SH1106` and `Display_SSD1306` are `explicit` | `SDCardLogger log("X.LOG");` |
| `use of deleted function 'Display_SH1106::Display_SH1106(const Display_SH1106&)'` | A display provider cannot be copied | `Display_SH1106 p(true);` |
| `converting to 'TextFileViewer' from initializer list would use explicit constructor 'TextFileViewer::TextFileViewer(const char*)'` | So are the constructors of `LoggerScreen`, `FileBrowser`, `TextFileViewer` and `BinaryFileViewer` | `new (std::nothrow) TextFileViewer("/BOOT.LOG")` |
| `call of overloaded 'LoggerScreen(std::nullptr_t)' is ambiguous` | The constructors of `LoggerScreen`, `TextFileViewer` and `BinaryFileViewer` also take a `String` and an `F()` string; so does the protected `_setErrorState()`. Up to 2.3.0 `FileBrowser` takes a `String` only, which cannot be made from `nullptr` either; from 2.4.0 on `FileBrowser(nullptr)` compiles, and from 2.5.0 on so do the other three constructors, `_setErrorState(nullptr)`, `setMenuItems(nullptr, n)` and `setButtonItems(nullptr, n)` | `(const char *)nullptr`, or `nullptr` from 2.5.0 on |
| `'INFO' is not a member of 'ILogger'`, and the same for `WARN`, `ERR` and `DEBUG` (2.0.0 names) | The levels are `LOGGER_LEVEL_DEBUG`, `LOGGER_LEVEL_INFO`, `LOGGER_LEVEL_WARN` and `LOGGER_LEVEL_ERROR`, in that order | `ILogger::LOGGER_LEVEL_INFO`; check every comparison of levels, `DEBUG` was last |
| `'class LoggerScreen' has no member named '_levelLabel'` (2.0.0) | The screen takes its labels from the table the loggers share | There is no public replacement |
| `'M1Shield' was not declared in this scope` | `SDCardLogger.h` no longer includes `M1Shield.h` | `#include <M1Shield.h>` |
| ``multiple definition of `saturatingSubtract(unsigned int, unsigned int)'`` from the linker | `utils.h` gained free functions with plain names, and a function of the sketch with the same name and parameters collides | Rename the function of the sketch |

One change gives no error: a 2.0.0 back-screen factory that takes a `String` compiles with a warning only, `invalid conversion from 'Screen* (*)(String)' to 'ContentScreen::BackScreenFactory {aka Screen* (*)(void*)}' [-fpermissive]`, because the Arduino build passes `-fpermissive`. It then fails at run time. The factory takes a `void *` context, and `setBackScreen(factory, context, freeContext)` takes the function that releases a context no factory received.

Without a message, among the changes the 2.1.0 entry lists under Breaking:

- **Buttons.** A press counts for 40 ms, where it did for 250 ms. UP, DOWN, LEFT and RIGHT repeat while held, after 400 ms and then every 120 ms, through `actionTaken()`; `actionTaken()` is never called with `NONE`. A button held while a screen takes over is silent on the new screen until it is let go.
- **Screens.** `M1Shield.setScreen()` from inside the current screen takes effect when that screen's call returns. A waiting `ConsoleScreen` page consumes the press that turns it; an overriding `actionTaken()` calls `ConsoleScreen::actionTaken()`. `LoggerScreen` starts in `PAGING_AUTO_CLEAR`. `alert()` is dismissed by any button. The footers show hints such as "[M] Back" where the control does something.
- **Files.** `dumpMemoryToSD()`, `dumpROMToSD()` and `dumpAllROMsToSD()` replace an existing file where they appended. `SDCardLogger::begin()` fails for a name that is not 8.3 or a path over 31 characters. `isFileOpen()` of `BinaryFileViewer` says whether the file could be opened the last time a page was read, where it said whether a file was open.
- **The bus.** `triggerInterrupt()` counts polls of INT_ACK* and refuses while TEST* is active. `activateTestSignal()` refuses before `begin()`, and `begin()` runs `end()` first.
- **Displays.** `Display_ST7735` reports 160x128 and is named `ST7735 160x128`. The OLED providers name their size and bus, as in "SSD1306 128x64 I2C".
- **Text.** The log lines of the library have the form `<Class>: <function>(): <what is wrong>`, most with another text and some at another level. The screens write `<Class>[<title>]:` in front of the function, and the lines `SDCardLogger` writes on `Serial` when a line cannot be written after `begin()` name no function, and neither do the state lines of `Model1.logState()`, `Model1: State: ...`. `LoggerScreen` writes `HH:MM:SS [INFO] message`. `identifyROM()` names are 21 characters at most.

## 2.2.0

| Compiler message | What changed | Write instead |
| ---------------- | ------------ | ------------- |
| `call of overloaded 'write(float)' is ambiguous`, also for a `double` or a 64-bit number | The loggers, the console screens and `Video` keep the `write()` forms of `Print`, as `Serial` has them | `print(x)` for the number, or a cast to `uint8_t` for one byte |
| `use of deleted function 'bool ROM::printROMContents(Print&) const'` | Without the ROM number the call took the `Print` for a number | `rom.printROMContents(Serial, 0)` |
| `use of deleted function 'bool Model1Class::printMemoryContents(Print&, uint16_t)'` | Without the length the call took the `Print` for a number | `Model1.printMemoryContents(Serial, 0x3C00, 1024)` |
| `'freeMemory' was not declared in this scope` | `Model1.h` and the headers that include it no longer bring in `utils.h` | `#include <utils.h>` |
| `invalid initialization of reference of type 'DisplayProviderTFT<Adafruit_ST7789>&' from expression of type 'Display_ST7789_320x240'` | The seven color providers other than `Display_ILI9325` derive from `DisplayProviderTFTCore` | `DisplayProviderTFTCore<Adafruit_ST7789> &` |

Without a message:

- **`write("text")`** on a logger, a console or `Video` writes the text. It wrote one byte, the low byte of the address of the text. A logger of your own that overrides the two `write()` methods adds `using ILogger::write;`.
- **TEST*, WAIT* and INT*** are never driven high. `Model1LowLevel::writeTEST(LOW)` after `Model1.begin()` only switches the pull-up off and no longer asserts TEST*: follow it with `configWriteTEST(OUTPUT)`, and release with `configWriteTEST(INPUT)` before `writeTEST(HIGH)`. The same holds for WAIT* and INT*. `activateTestSignal()` releases TEST* again and takes no bus when the line does not read low after 5 microseconds.
- **`confirm()`** takes MENU as the left choice, `CONFIRM_LEFT`, which is the safe one, and the push of the joystick as SELECT. A MENU press during a confirmation is its answer and no longer reaches `actionTaken()`.
- **`freeMemory()`** of a sketch links again: the one in `utils.h` is weak, and the definition of the sketch is the one that runs. The link break 2.1.0 announced no longer applies to it; it still applies to the other helpers.

## 2.3.0

2.3.0 makes sketches smaller: the library compiles its SD code only into a sketch that brings the SD library in, its display code only into a sketch with `M1Shield.h`, a screen or a display provider, and its log lines only into a sketch that makes a logger. The messages it can cause come from the linker, not the compiler:

| Linker message | What changed | Write instead |
| -------------- | ------------ | ------------- |
| ``undefined reference to `sketch_needs_include_SDCard_h_for_the_SD_card()'`` | The SD code is compiled only into a sketch that includes `SDCard.h` or another header that brings the SD library in. `Model1.dumpMemoryToSD()`, the ROM dumps, `Video::captureToSD()`, `M1Shield.isSDCardInserted()` and `M1Shield.getSDCardStatus()` need it | `#include <SDCard.h>` in the sketch ([The SD Library in a Build](SDCard.md#the-sd-library-in-a-build)) |
| ``undefined reference to `ROM::ROM()'``, or to another name of this library, in a file of another library | The library is linked from an archive. A library of another author that is built on this one, and found after it in the build, can use only what the sketch or an earlier library already uses of it ([Compatibility](Compatibility.md#dependencies)) | The header of that library before the headers of this one ([Undefined Reference into This Library from Another Library](Troubleshooting.md#undefined-reference-into-this-library-from-another-library)) |

Without a message:

- **A logger of your own that declares `_format(Level, const char *, va_list, bool)`** hid the formatter of `ILogger` and now overrides it, as `_format()` is virtual. It also receives the lines of the `F()` forms, with the format in flash and `inFlash` true, and takes over the tests of `ILogger::_format()` ([Implementing a Logger](ILogger.md#implementing-a-logger)). Rename it, or handle the flash format.
- **A sketch without a logger object** has no log lines of the library in it, which is what it logged anyway. A sketch with a logger logs as before.

## 2.4.0

2.4.0 comes from the fourth review of the whole library. Most of its changes need nothing of a sketch; [CHANGELOG.md](../CHANGELOG.md) has them all. What changes for a sketch written for 2.3.0:

Without a message:

- **`Display_SSD1306` on I2C** asks its address once the driver has started the panel. With nothing on J5, or with the panel at another address, `M1Shield.begin(displayProvider)` and `addDisplay()` return `false` where they returned `true`, and log `cannot create the panel`; the sketch then draws on the stand-in that draws nothing, not into a framebuffer that reaches no panel. A sketch whose OLED is optional checks the result, as it does for an SH1106, and one whose panel is strapped to 0x3D gives that address: `Display_SSD1306 displayProvider(false, 0x3D);` ([Display_SSD1306](DisplayProvider.md#display_ssd1306)).
- **`confirm()`** takes the joystick as an answer while the joystick is active: to the left, the diagonals on that side included, `CONFIRM_LEFT`, to the right `CONFIRM_RIGHT`. Up and down still leave the dialog waiting, and so does a stick held to one side as the dialog opens, until it has been at the center. A sketch that activates the joystick and needs a confirmation that only a button answers asks with `M1Shield.deactivateJoystick()` before it and `M1Shield.activateJoystick()` after it; the push of the joystick answers `CONFIRM_RIGHT` also then ([Confirmations](ContentScreen.md#confirmations)).

## Unreleased

What changes for a sketch written for 2.4.0 or 2.4.1. The section collects these changes as they land; the release commit gives it its version.

Without a message:

- **`Model1.activateTestSignal()`** returns `false`, takes no bus and logs `Model1: activateTestSignal(): SYS_RES* is active and the CPU is in reset; call it again once the Model I runs` while pin 17 reads HIGH and SYS_RES* reads LOW, where it took the bus. A sketch that takes the bus right as the Model I is switched on tests the result and tries again once the Model I has started; the Model1 examples wait 2 seconds after pin 17 reads HIGH, by which time the reset has ended. A sketch with direct wiring that brings pin 17 wires SYS_RES* (Mega pin 45) as well ([TEST Signal Control](Model1.md#test-signal-control)).
- **The ROMDumper example** waits up to 10 seconds for pin 17 to read HIGH, and 2 seconds more, where it refused at once while pin 17 read LOW. Under the [Power Order](PinMapping.md#power-order) it now dumps without a reset. A Model I that is still off after the 10 seconds is refused as before, 10 seconds later, with `Pin 17 still reads LOW`; on a Model I without +5V on edge pin 39 `CHECK_POWER = false` skips the wait and the check, as it skipped the check.
- **A `MenuScreen` under an error state** takes no UP, DOWN, SELECT, LEFT, RIGHT or push of the stick, and its footer and the line under the message leave out `[^v] Move` and `[S] Select`: the rows are not shown there. A subclass that relied on such an input reaching `_getSelectedMenuItemScreen()`, or moving the selection, while `_setErrorState()` stood handles that input in its own `actionTaken()` before it calls `MenuScreen::actionTaken()`, as `FileBrowser` handles SELECT. MENU acts as before ([Selection and Input](MenuScreen.md#selection-and-input)).

## See Also

- [CHANGELOG.md](../CHANGELOG.md) - Every change of every version
- [Compatibility](Compatibility.md#checking-a-board) - The pins that changed with 1.4.0, and how to check a board
- [Troubleshooting](Troubleshooting.md) - What to check when something does not work
- [README](README.md) - All documentation pages
