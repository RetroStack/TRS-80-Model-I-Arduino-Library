# TRS-80 Model I Arduino Library

**NOTE**: This library is under active development and breaking changes still happen between major versions. See the [changelog](CHANGELOG.md) for what changed in the current release, including the migration notes for 2.0.0.

Arduino library for interfacing with TRS-80 Model I hardware via the 40-pin edge connector. Control memory, video, keyboard, and bus signals to create ROM dumpers, RAM testers, and custom peripherals.

**Hardware Required:** Arduino Mega 2560 (only board with sufficient GPIO pins)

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

void setup() {
    Model1.begin();
    Model1.activateTestSignal();

    uint8_t data = Model1.readMemory(0x0000);  // Read ROM
    Model1.writeMemory(0x3C00, 0x41);          // Write to video RAM

    Model1.deactivateTestSignal();
}
```

### UI Framework with String Support

```cpp
#include <ContentScreen.h>

class MyScreen : public ContentScreen {
public:
    MyScreen() {
        // Three ways to set titles/text - choose what fits your needs:
        setTitle("Static Title");                    // Simple C-string
        setTitle(String("Score: ") + String(score)); // Dynamic Arduino String
        setTitleF(F("Memory Efficient"));            // Flash string (F-macro)
    }

protected:
    void _drawContent() override {
        // Draw dynamic content easily
        String playerName = "Alice";
        drawText(10, 10, String("Player: ") + playerName, WHITE);
        drawTextF(10, 30, F("Static text"), YELLOW);  // Saves RAM
    }
};
```

## Key Features

- **Complete TRS-80 Bus Control** - Read/write memory, control signals, interrupts
- **High-Level Classes** - Model1, Video, Keyboard, ROM, Cassette for easy access
- **Low-Level Access** - Model1LowLevel for advanced users requiring precise control
- **M1Shield Support** - Hardware abstraction for Arduino shield with display/input
- **UI Framework** - Screen management system for building interactive applications
- **Flexible String Support** - All text functions support C-strings, Arduino Strings, and F-strings
- **Multiple Display Support** - ST7789, ILI9341, ST7796, SSD1306, and more
- **Arduino Compatible** - Standard Print interface, familiar patterns

## Installation

The library is not in the index of the Arduino Library Manager, and the versions after 1.3.2 have no release tag. Install it from this repository:

1. **Get the library**, in one of two ways:
   - Download the repository as a ZIP file (Code > Download ZIP on its GitHub page) and add it in the Arduino IDE with Sketch > Include Library > Add .ZIP Library.
   - Or clone it into the `libraries` folder of your sketchbook: `git clone https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library.git`
2. **Install what it depends on** with the Library Manager. A ZIP or a clone does not bring these along:
   - **Adafruit GFX Library**, **Adafruit BusIO** and **SD**. Every sketch needs them, also one without a display.
   - The driver of your display. **Adafruit ST7735 and ST7789 Library** has the ST7789, ST7735 and ST7796 drivers, and every example with a display uses it. The other panels need **Adafruit ILI9341**, **Adafruit HX8357 Library**, **Adafruit SSD1306** or **Adafruit SH110X**.
3. **Select the board** Arduino Mega or Mega 2560. The library builds for no other board.
4. **Connect** the Arduino Mega 2560 to the Model I, with the M1Shield or by direct wiring. See [Connection Options](#connection-options).
5. **Try an example**: `examples/M1Shield/SimpleM1Shield` or `examples/Model1/Model1/SimpleModel1`.

[Compatibility](docs/Compatibility.md) has the versions the library is built with and says which shield goes with which version. [Troubleshooting](docs/Troubleshooting.md) says what to check when something does not work.

## Examples

**[Complete Examples Guide](examples/)** - Comprehensive examples with progressive learning paths

The examples folder contains 35 examples organized by functionality:

- **[M1Shield Examples](examples/M1Shield/)** - Hardware platform and display examples
- **[Model1 Examples](examples/Model1/)** - TRS-80 hardware interface (ROM, RAM, Video, Keyboard, etc.)
- **[UI Examples](examples/UI/)** - User interface framework and screen management
- **[Logger Examples](examples/Logger/)** - Debugging and monitoring system

All examples follow a Simple/Comprehensive pattern for progressive learning, with complete documentation and integration guidance.

## Connection Options

**M1Shield (Recommended):** Clean, safe connection with built-in display and controls  
**Direct Wiring:** Connect via jumper wires using our [pin mapping guide](docs/PinMapping.md)

**WARNING:** **See [TEST Signal Fix](docs/TESTMod.md)** for hardware reliability improvement

## Documentation

**[Complete Documentation](docs/)** - Detailed API reference and guides

- **[Troubleshooting](docs/Troubleshooting.md)** - What to check when a display stays blank, nothing is logged, or the SD card or the Model I does not answer, and how to ask for help
- **[Compatibility](docs/Compatibility.md)** - The board, the versions the library is built with, the display providers with their driver libraries, and the shield revisions
- **[Releasing](RELEASING.md)** - The release checklist, and the steps to register with the Arduino Library Manager

Questions and bug reports go to the [issue tracker](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues).

## Main TRS-80 Model 1 Repository

For additional resources related to the TRS-80 Model 1, be sure to check out the [central page for the TRS-80 Model 1](https://www.github.com/RetroStack/TRS-80-Model-I) on [RetroStack](https://www.github.com/RetroStack).

## Support this Project

RetroStack is passionate about exploring and preserving the legacy of older computer systems. My work involves creating detailed documentation and videos to share the knowledge. I am also dedicated to reviving these classic systems by reimplementing them and offering replacement parts at no cost. If you're keen on supporting this unique project, I invite you to visit my [Patreon page](https://www.patreon.com/RetroStack). Your support would be immensely valuable and greatly appreciated!

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
