# TRS-80 Model1

**NOTE**: This library is under active development and breaking changes still happen from one release to the next. See the [changelog](CHANGELOG.md) for what each release changed; its Breaking sections list the changes that can stop a sketch from compiling or make it behave differently, and say what to change where a sketch has to. [Migration](docs/Migration.md) goes through it for a sketch written for 1.3.2 or a later version.

TRS-80 Model1 is an Arduino library for interfacing with TRS-80 Model I hardware via the 40-pin edge connector. Control memory, video, keyboard, and bus signals to create ROM dumpers ([ROMDumper](examples/Model1/ROM/ROMDumper/README.md) writes the ROMs to an SD card), RAM testers, and custom peripherals.

**Hardware Required:** An Arduino Mega 2560. The library supports no other board.

![Overview](Images/Overview.png)

## Quick Start

### Basic Usage

```cpp
#include <M1Shield.h>
#include <Display_ST7789_320x240.h>  // Choose your display

Display_ST7789_320x240 displayProvider;

void setup() {
    M1Shield.begin(displayProvider);
}

void loop() {
    M1Shield.loop();
}
```

### Read & Write

```cpp
#include <Model1.h>

void setup()
{
    // Runs at reset: switch the Arduino on, then the Model I, and press reset once the Model I runs (docs/PinMapping.md#power-order)
    Model1.begin();
    if (!Model1.activateTestSignal())
    {
        return; // Refused: a logger says why (docs/Troubleshooting.md#attach-a-logger-first)
    }

    uint8_t data = Model1.readMemory(0x0000);  // Read ROM
    Model1.writeMemory(0x3C00, 0x41);          // Write to video RAM

    Model1.deactivateTestSignal();
}

void loop()
{
}
```

### UI Framework with String Support

```cpp
#include <new>
#include <ContentScreen.h>
#include <Display_ST7789_320x240.h>  // Choose your display
#include <M1Shield.h>

Display_ST7789_320x240 displayProvider;

class MyScreen : public ContentScreen {
public:
    MyScreen() : ContentScreen() {
        int score = 42;

        // Three ways to set titles/text - choose what fits your needs:
        setTitle("Static Title");                    // Simple C-string
        setTitle(String("Score: ") + String(score)); // Dynamic Arduino String
        setTitleF(F("Memory Efficient"));            // Flash string (F-macro)
    }

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        return nullptr;  // Stay on this screen
    }

protected:
    void _drawContent() override {
        // Colors are raw RGB565 values; the screen converts them for the panel
        String playerName = "Alice";
        drawText(10, 10, String("Player: ") + playerName, 0xFFFF);  // White
        drawTextF(10, 30, F("Static text"), 0xFFE0);                // Yellow; saves RAM
    }
};

void setup() {
    M1Shield.begin(displayProvider);

    // Screens are created with new, never as globals
    M1Shield.setScreen(new (std::nothrow) MyScreen());
}

void loop() {
    M1Shield.loop();
}
```

## Key Features

- **TRS-80 Bus Control** - Read and write memory and I/O ports, take the bus with TEST*, hold the CPU with WAIT*, request interrupts (an interrupt has not yet been seen to be acknowledged on a real Model I, see [docs/Model1.md](docs/Model1.md#known-limitation-of-triggerinterrupt))
- **High-Level Classes** - Model1, Video, Keyboard, ROM, Cassette for easy access
- **Low-Level Access** - Model1LowLevel for advanced users requiring precise control
- **M1Shield Support** - Hardware abstraction for the Arduino shield: display, buttons, joystick, LEDs, buzzer and SD card
- **UI Framework** - Screen management system for building interactive applications: menus, button bars, a console, a log view, a file browser and file viewers
- **Several Panels at Once** - A screen can be drawn to more than one display at the same time
- **SD Card Tools** - File browser, text and hex viewers, a logger that writes to a file, and memory dumps, ROM dumps and screen captures to a file
- **Flexible String Support** - Titles, drawn text, notifications, dialogs, menu and button labels and log lines take C-strings, Arduino Strings, and F-strings
- **Multiple Display Support** - ST7789, ST7735, ST7796, ILI9341, HX8357, SSD1306, SH1106 and ILI9325, whose driver is not in the Library Manager; [Compatibility](docs/Compatibility.md#display-providers) lists the providers
- **Arduino Compatible** - The console and the loggers are `Print` objects, with familiar patterns

## Installation

The library is not in the index of the Arduino Library Manager. The newest tag is `2.5.0`, with a [GitHub Release](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/releases/tag/2.5.0) whose notes list what may break a sketch since `1.3.2`. Before it `0.92-alpha`, `1.3.2` and `2.2.1` are tagged - `2.2.1` because the [TRS-80 Model I Test Harness](https://github.com/RetroStack/TRS-80-Model-I-Test-Harness) is built against it; the other versions from 1.4.0 to 2.4.1 have no tag. Between releases `main` keeps the number of the last release, and the `## Unreleased` entry at the top of [CHANGELOG.md](CHANGELOG.md) lists what it adds. Install it from this repository:

1. **Remove an older copy.** If the `libraries` folder of your sketchbook already holds this library, as `TRS-80-Model-I-Arduino-Library` from a clone or `TRS-80-Model-I-Arduino-Library-main` from a ZIP, delete that folder or replace it with the new copy. With two copies in the folder the build picks one of them, and a clone into a folder that exists fails.
2. **Get the library**, in one of two ways:
   - Download the repository as a ZIP file (Code > Download ZIP on its GitHub page) and add it in the Arduino IDE with Sketch > Include Library > Add .ZIP Library.
   - Or clone it into the `libraries` folder of your sketchbook: `git clone https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library.git`
3. **Install what it depends on** with the Library Manager. A ZIP or a clone does not bring these along:
   - **Adafruit GFX Library** and **Adafruit BusIO**, which a sketch with `M1Shield.h`, a screen or a display provider compiles, and **SD**, which a sketch that uses the SD card compiles. A sketch that only talks to the Model I compiles none of them, but they are dependencies of the library: install them once.
   - The driver of your display. **Adafruit ST7735 and ST7789 Library** has the ST7789, ST7735 and ST7796 drivers, and every example with a display uses it. The other panels need **Adafruit ILI9341**, **Adafruit HX8357 Library**, **Adafruit SSD1306** or **Adafruit SH110X**.
4. **Select the board** Arduino Mega or Mega 2560. The library supports no other board.
5. **Connect** the Arduino Mega 2560 to the Model I while both are switched off, with the M1Shield or by direct wiring. See [Connection Options](#connection-options). With the shield, the red side of its ribbon cable goes to the "1" marked on each board ([The Shield's Cable](docs/PinMapping.md#the-shields-cable)). The shield has to have the pin map of this library: revision 1.5, or a board checked as [Checking a Board](docs/Compatibility.md#checking-a-board) shows, before you press any of its buttons.
6. **Try an example**: `examples/M1Shield/SimpleM1Shield` or `examples/Model1/Model1/SimpleModel1`. The Arduino IDE lists the library, and its examples, as **TRS-80 Model1**. With verbose output of the compiler switched on, the line `Using library TRS-80 Model1 at version ... in folder: ...` names the copy that was built; when it is not the new one, see [The Sketch Builds Another Copy of the Library](docs/Troubleshooting.md#the-sketch-builds-another-copy-of-the-library).

[Compatibility](docs/Compatibility.md) has the versions the library is built with and says which shield goes with which version. [Troubleshooting](docs/Troubleshooting.md) says what to check when something does not work.

## Examples

**[Complete Examples Guide](examples/)** - Comprehensive examples with progressive learning paths

The examples folder contains 41 examples organized by functionality:

- **[M1Shield Examples](examples/M1Shield/)** - Hardware platform and display examples
- **[Model1 Examples](examples/Model1/)** - TRS-80 hardware interface (ROM, RAM, Video, Keyboard, etc.)
- **[UI Examples](examples/UI/)** - User interface framework and screen management
- **[Logger Examples](examples/Logger/)** - Debugging and monitoring system

Most examples come as a Simple and a Comprehensive sketch for progressive learning; the three logger examples, SupportReport and ROMDumper are one sketch each. Every sketch has a README of its own.

## Connection Options

**M1Shield (Recommended):** A clean connection with built-in display and controls. Its design files are in [Shield/](Shield/), and a case to print for it in [Case/](Case/)  
**Direct Wiring:** Connect via jumper wires using our [pin mapping guide](docs/PinMapping.md)

**The shield's cable:** a 40-pin ribbon cable whose connector goes onto J1 only one way. Its edge connector on the Model I has no key: put the red side of the ribbon at the "1" marked on the board of the Model I ([The Shield's Cable](docs/PinMapping.md#the-shields-cable))

**WARNING:** **See [TEST Signal Fix](docs/TESTMod.md)** for hardware reliability improvement

**WARNING:** Plug and unplug the cable only while both machines are off, and switch them on and off in the [power order](docs/PinMapping.md#power-order): the Arduino on first, the Model I right after it, and the Model I off first

## Documentation

**[Complete Documentation](docs/)** - Detailed API reference and guides

- **[Troubleshooting](docs/Troubleshooting.md)** - What to check when a display stays blank, nothing is logged, a sketch hangs or restarts, or the SD card or the Model I does not answer, and how to ask for help
- **[Compatibility](docs/Compatibility.md)** - The board, the versions the library is built with, the display providers with their driver libraries, and the shield revisions
- **[Releasing](RELEASING.md)** - The release checklist, and the steps to register with the Arduino Library Manager
- **[Contributing](CONTRIBUTING.md)** - How to build, test and check a change, and what a pull request needs
- **[Security](SECURITY.md)** - How to report a defect that can damage a Model I or the shield, or that corrupts memory

Questions and bug reports go to the [issue tracker](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues). A defect that can damage hardware or corrupt memory goes through [SECURITY.md](SECURITY.md) instead.

## Main TRS-80 Model I Repository

For additional resources related to the TRS-80 Model I, be sure to check out the [central page for the TRS-80 Model I](https://www.github.com/RetroStack/TRS-80-Model-I) on [RetroStack](https://www.github.com/RetroStack).

## Support this Project

RetroStack is passionate about exploring and preserving the legacy of older computer systems. My work involves creating detailed documentation and videos to share the knowledge. I am also dedicated to reviving these classic systems by reimplementing them and offering replacement parts at no cost. If you're keen on supporting this unique project, I invite you to visit my [Patreon page](https://www.patreon.com/RetroStack). Your support would be immensely valuable and greatly appreciated!

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
