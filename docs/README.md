# TRS-80 Model1 Documentation

This documentation covers the TRS-80 Model1 library, which lets an Arduino Mega 2560 interface with and control a vintage TRS-80 Model I computer through its 40-pin edge connector.

![Overview](../Images/Overview.png)

## Overview

The TRS-80 Model1 library transforms your Arduino Mega 2560 into a powerful peripheral controller for the TRS-80 Model I. By connecting to the computer's edge connector, the Arduino can:

- **Read and write memory**: read the ROM, and read and write RAM and video memory
- **Monitor and control** all bus signals and hardware states
- **Drive the cassette port** with raw bits and tones, and switch the cassette remote and the video mode
- **Provide modern interfaces** with displays, buttons, and logging
- **Inspect the machine**: take the bus with TEST* and read its memory and its screen, or read every bus line at one moment with `Model1.getState()`; nothing samples the bus while the Z80 runs

This library is ideal for:

- **Vintage computer enthusiasts** wanting to extend TRS-80 capabilities
- **Hardware developers** creating modern peripherals for classic systems
- **Researchers and educators** studying 1970s computer architecture
- **Preservation projects** backing up and analyzing vintage software

## Hardware Requirements

- **Arduino Mega 2560** (required for sufficient GPIO pins)
- **TRS-80 Model I**; the revisions differ at edge pin 39, see [Compatibility](Compatibility.md#model-i)
- **Connection method**:
  - **Recommended**: TRS-80 Model I Arduino Shield (M1Shield), which routes every line and spares wiring errors; it adds no electrical protection (see [Safety & Best Practices](#safety--best-practices)). Its ribbon cable has no key at the Model I end: the red side goes to the "1" marked on each board ([The Shield's Cable](PinMapping.md#the-shields-cable))
  - **Advanced**: Direct wiring using our comprehensive pin mapping guide

## Getting Started

1. **Choose your connection method** - M1Shield (recommended) or direct wiring
2. **Review safety guidelines** in our hardware documentation: the [Pin Mapping](PinMapping.md) and the [TEST Signal Modification](TESTMod.md)
3. **Start with basic examples** using the Model1 and Video classes
4. **Explore advanced features** with logging, screen management, and low-level control

## Library Architecture

The library is organized into several key areas:

### Core TRS-80 Interface

- [**Model1**](Model1.md) - High-level interface for memory access, bus control, and system management. Start here for most applications.
- [**Model1LowLevel**](Model1LowLevel.md) - Direct hardware control for advanced users requiring precise signal timing (WARNING: Expert level).
- [**Cassette**](Cassette.md) - The cassette port: motor relay, tones and songs on the output, bits from the input, and the 32/64-character video mode.
- [**Keyboard**](Keyboard.md) - Matrix keyboard reading with change detection and key mapping.
- [**KeyboardChangeIterator**](KeyboardChangeIterator.md) - Walks the differences between two keyboard snapshots, one changed key at a time.
- [**Video**](Video.md) - Video memory manipulation, text display, and character encoding with viewport support.
- [**ROM**](ROM.md) - ROM analysis tools including reading, checksumming, and automatic identification of known ROM versions.

### Hardware Integration

- [**Pin Mapping**](PinMapping.md) - Complete wiring guide for direct Arduino-to-TRS-80 connections with safety procedures and testing.
- [**TEST Signal Modification**](TESTMod.md) - A change to the main board that keeps the Model I from crashing when a sketch takes its bus; needed where the Model I has to carry on with its program afterwards.
- [**Compatibility**](Compatibility.md) - The board and the versions the library is built with, the display providers with their driver libraries, and which shield goes with which version of the library.

### Help

- [**Troubleshooting**](Troubleshooting.md) - What to check when a display stays blank, nothing is logged, a sketch hangs or restarts, or the SD card or the Model I does not answer, and how to ask for help.

### Development & Debugging

- [**ILogger**](ILogger.md) - Unified logging interface supporting multiple output formats and destinations.
- [**FormatLogger**](ILogger.md#formatlogger) - The base of the three loggers below, declared in `ILogger.h`: it formats a line once and hands it to `_logFormatted()`, and a logger of your own can be built on it.
- [**SerialLogger**](SerialLogger.md) - Serial port logging with formatted output and mute/unmute control.
- [**SDCardLogger**](SDCardLogger.md) - Persistent logging to a file on the SD card, surviving resets and power cycles.
- [**CompositeLogger**](CompositeLogger.md) - Multi-destination logging for simultaneous output to serial, display, and file systems.
- **`int freeMemory()`** - Bytes of SRAM free between the heap and the stack at the moment of the call, from `utils.h`, which a sketch includes for it: `Model1.h` does not bring it in. What `Model1.h` brings in are the [text helpers](Model1.md#text-helpers), such as `uint8ToHex()`. The Mega has 8 KB of SRAM for variables, heap and stack together; a number near zero means that the stack is about to run into the heap. See [Free Memory](#free-memory). A sketch that defines an `int freeMemory()` of its own, or uses a library that does, keeps it: the one of `utils.h` is a weak symbol and gives way.

### M1Shield Support

![M1Shield](../Images/M1Shield.png)

The M1Shield routes every line of the bus for you and adds a display and controls. It has no protection parts (see [Safety & Best Practices](#safety--best-practices)). The classes for it:

- [**M1Shield**](M1Shield.md) - Main shield interface for display, input controls, LED indicators, screen management, and cassette interface (WARNING: Advanced).
- [**RenderTarget**](RenderTarget.md) - The interface for a destination that screens can be drawn to.
- [**RenderManager**](RenderManager.md) - The registry of render targets and the render pass that drives them.
- [**DisplayRenderTarget**](DisplayRenderTarget.md) - The built-in render target backed by a display panel.
- [**DisplayProvider**](DisplayProvider.md) - Adaptive display system supporting multiple controller types: ST7789, ST7735, ST7796, ILI9341, HX8357, SSD1306, SH1106 and ILI9325, whose driver is not in the Library Manager ([Compatibility](Compatibility.md#display-providers)).
- [**SDCard**](SDCard.md) - The SD card slot: mounts the card once, notices a swapped card, and opens files for the rest of the library.

### User Interface Framework

A complete screen management system for building interactive applications:

- [**Screen**](Screen.md) - Abstract base class providing lifecycle management, input handling, and navigation for all UI screens.
- [**ContentScreen**](ContentScreen.md) - Structured layout template with header, content area, footer, and progress indicators for organized displays.
- [**ButtonScreen**](ButtonScreen.md) - Horizontal button navigation interface with directional selection and flexible content rendering.
- [**ConsoleScreen**](ConsoleScreen.md) - Terminal-style text interface that writes line by line and turns a full page, ideal for debugging, logging, and command-line applications.
- [**LoggerScreen**](LoggerScreen.md) - Visual logging destination with color-coded messages, timestamps, and ILogger compatibility.
- [**MenuScreen**](MenuScreen.md) - Intelligent menu system with automatic pagination, navigation, and selection handling.

### File Management (SD Card)

Comprehensive SD card file operations with integrated browsing and viewing capabilities:

- [**FileBrowser**](FileBrowser.md) - SD card file and directory browser that opens each file in the text or hex viewer by its extension.
- [**TextFileViewer**](TextFileViewer.md) - Paged text file viewer with horizontal scrolling and optional auto-paging for displaying SD card text files.
- [**BinaryFileViewer**](BinaryFileViewer.md) - Hexadecimal binary file viewer with ASCII representation for examining SD card binary files.

## Quick Start Guide

### Basic Memory Access

```cpp
#include <Model1.h>

void setup()
{
    // Runs at reset: switch the Arduino on, then the Model I, and press reset once the Model I runs (PinMapping.md#power-order)
    Model1.begin();
    if (!Model1.activateTestSignal())
    {
        return; // Refused: a logger says why (Troubleshooting.md#attach-a-logger-first)
    }

    uint8_t data = Model1.readMemory(0x0000);  // Read ROM
    Model1.writeMemory(0x3C00, 0x41);          // Write 'A' to video memory

    Model1.deactivateTestSignal();
}

void loop()
{
}
```

### Free Memory

```cpp
#include <utils.h>

void setup() {
  Serial.begin(115200);

  Serial.print(F("Free memory: "));
  Serial.println(freeMemory());
}

void loop() {
}
```

`freeMemory()` measures the gap between the end of the heap and the stack pointer. Memory that was freed inside the heap is not counted, and the answer is smaller when the call comes from deep inside nested functions, because their stack frames are in use at that moment. It is 0 or negative when the stack has reached the heap.

### Using the M1Shield

```cpp
#include <new>                       // std::nothrow
#include <M1Shield.h>
#include <Display_ST7789_320x240.h>  // Or your preferred display
#include "MyMenu.h"                  // Your MenuScreen subclass

Display_ST7789_320x240 displayProvider;

void setup() {
  M1Shield.begin(displayProvider);

  // Screens are created with new, never as globals: a global constructor runs
  // before begin(), so the screen would be built before there is a display to
  // measure. MenuScreen is abstract -- subclass it and implement
  // _getSelectedMenuItemScreen(). With std::nothrow, new returns null when
  // memory is short, and setScreen() refuses a null.
  M1Shield.setScreen(new (std::nothrow) MyMenu());
}

void loop() {
  M1Shield.loop();  // Handles input, screen updates, and rendering
}
```

## Safety & Best Practices

- **Connect the cable only while both machines are off**, and follow the [power order](PinMapping.md#power-order): the Arduino on first, the Model I right after it, and the Model I off first
- **Use the M1Shield** for its routed connections. It adds no protection: the bus lines run straight to the Mega, with no series resistors, fuses or ESD parts
- **Follow the pin mapping guide carefully** if direct wiring
- **Review the TEST signal modification** for stable operation
- **Start with high-level classes** (Model1, Video) before using low-level access

## Documentation Structure

Each class documentation includes:

- **Complete API reference** with all methods and parameters
- **Usage examples** demonstrating common patterns
- **Implementation notes** for understanding behavior
- **Safety considerations** and best practices
- **Cross-references** to related classes and concepts

The documentation is designed to support users from beginner to expert level, with clear progression paths and appropriate warnings for advanced features.

## See Also

- [**Examples**](../examples/README.md) - The example sketches, by topic, each with a README of its own.
- [**Code Structure**](../Code-Structure.md) - Every file, class and public name of the library in one index.
- [**Changelog**](../CHANGELOG.md) - What each release changed, and what a sketch has to change with it.
- [**Migration**](Migration.md) - What a sketch written for 1.3.2 or a later version has to change, from the compiler messages on.
- [**Shield**](../Shield/README.md) and [**Case**](../Case/README.md) - The design files of the M1Shield and the parts of its printed case.
