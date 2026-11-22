# ROM Class

The `ROM` class provides high-level utilities for interacting with TRS-80 Model I ROM memory regions.

## Table of Contents

- [Overview](#overview)
- [Constructor](#constructor)
- [Configuration Methods](#configuration-methods)
  - [setLogger](#void-setloggerilogger-logger)
  - [getLogger](#ilogger-getlogger)
- [ROM Information Methods](#rom-information-methods)
  - [getROMStartAddress](#uint16_t-getromstartaddressuint8_t-rom-const)
  - [getROMLength](#uint16_t-getromlengthuint8_t-rom-const)
  - [getChecksum](#uint32_t-getchecksumuint8_t-rom)
  - [identifyROM](#const-__flashstringhelper-identifyrom)
- [Content Methods](#content-methods)
  - [printROMContents](#bool-printromcontentsuint8_t-rom-print_style-style--both-bool-relative--true-uint16_t-bytesperline--32)
  - [printROMContents (output)](#bool-printromcontentsprint-output-uint8_t-rom-print_style-style--both-bool-relative--true-uint16_t-bytesperline--32)
- [Constants](#constants)
- [Notes](#notes)
- [Example](#example)

## Overview

The ROM class enables interaction with the TRS-80 Model I's ROM memory regions (A, B, C, D). It provides methods to query ROM information, calculate checksums, identify known ROM versions, and display ROM contents in various formats.

## Constructor

```cpp
ROM()
```

Creates a new ROM instance. No parameters required.

## Configuration Methods

### `void setLogger(ILogger &logger)`

Sets the logger used for errors and warnings.

**Parameters:**

- `logger`: Reference to an ILogger implementation

_This is often useful for debugging as it tells what went wrong._

Without a logger of its own, a ROM logs to the logger of `Model1`, so `Model1.setLogger()` alone is enough to see its errors.

### `ILogger* getLogger()`

Returns the logger in use: the one set with `setLogger()`, else the one of `Model1`.

**Returns:** The logger, or `nullptr` when neither has one

## ROM Information Methods

### `uint16_t getROMStartAddress(uint8_t rom) const`

Returns the start address of the selected ROM.

**Parameters:**

- `rom`: ROM index (0-3 for ROMs A-D)

**Returns:** Start address of the ROM region

| ROM index | ROM | Start Address | Length        | Last Address |
| --------- | --- | ------------- | ------------- | ------------ |
| 0         | A   | 0x0000        | 4096 (0x1000) | 0x0FFF       |
| 1         | B   | 0x1000        | 4096 (0x1000) | 0x1FFF       |
| 2         | C   | 0x2000        | 4096 (0x1000) | 0x2FFF       |
| 3         | D   | 0x3000        | 1024 (0x0400) | 0x33FF       |

The numbers come from the memory map constants `M1_ROM_START`, `M1_ROM_LENGTH`, `M1_ROM_D_START` and `M1_ROM_D_LENGTH` (see [Memory Map Constants](Model1.md#memory-map-constants)).

**ROM D is optional.** Not every Model I has a ROM at 0x3000-0x33FF. This class reads the range as ROM 3 whether a ROM is fitted or not; where none is, what it reads there is not ROM content. `Model1.isROMAddress()` covers ROM A to C only (0x0000-0x2FFF); the addresses of ROM D lie in the range `Model1.isUnusedAddress()` reports.

### `uint16_t getROMLength(uint8_t rom) const`

Returns the length in bytes of the selected ROM.

**Parameters:**

- `rom`: ROM index (0-3 for ROMs A-D)

**Returns:** Length of the ROM in bytes

### `uint32_t getChecksum(uint8_t rom)`

Calculates a 16-bit checksum over the ROM data.

**Parameters:**

- `rom`: ROM index (0-3 for ROMs A-D)

**Returns:** 32-bit checksum value; 0, after one error in the log, when the ROM index is invalid or the bus is not mutable

### `const __FlashStringHelper* identifyROM()`

Tries to identify the ROM based on known checksums. Returns a string with the ROM name or `nullptr` if unknown.

The checksums of ROM A and B have to match an entry of the table. For ROM C and D an entry may leave the checksum open, and of the entries that match, the one that names more of them is reported: System-80 ROM-4 and ROM-5 differ in ROM D alone, which only the ROM-4 entry names.

System-80 ROM-1 and ROM-2 carry the same four checksums in the table and cannot be told apart. Both are reported as "System-80-ROM-2 Black Label".

**Returns:**

- ROM identification string if known
- `nullptr` if ROM is unrecognized, or, after one error in the log, when the bus is not mutable

## Content Methods

### `bool printROMContents(uint8_t rom, PRINT_STYLE style = BOTH, bool relative = true, uint16_t bytesPerLine = 32)`

Logs a human-readable hexdump of the ROM contents in hex and ASCII.

**Parameters:**

- `rom`: ROM index (0-3 for ROMs A-D)
- `style`: Display style (ASCII, HEXADECIMAL, or BOTH)
- `relative`: If true, shows relative addresses; if false, shows absolute addresses
- `bytesPerLine`: Number of bytes to display per line (default: 32)

**Returns:** `false` when nothing was printed: there is no logger, the ROM index is invalid or the bus is not mutable

_This form prints through the logger in use and nowhere else: the logger of the ROM or, without one, the logger of `Model1`. With neither it prints nothing and returns `false`; it does not fall back to `Serial`._

### `bool printROMContents(Print &output, uint8_t rom, PRINT_STYLE style = BOTH, bool relative = true, uint16_t bytesPerLine = 32)`

Prints the same hexdump to any `Print`: `Serial`, an open SD card file, a console screen or a logger. No logger is needed.

**Parameters:**

- `output`: Where the dump is printed
- `rom`, `style`, `relative`, `bytesPerLine`: As above

**Returns:** `false` when nothing was printed: the ROM index is invalid or the bus is not mutable

```cpp
rom.printROMContents(Serial, 0);                        // ROM A to the serial port
rom.printROMContents(Serial, 3, HEXADECIMAL, true, 16); // ROM D, hex only, 16 bytes per line
```

## Constants

**PRINT_STYLE enum values:**

- `ASCII`: Display only ASCII representation
- `HEXADECIMAL`: Display only hexadecimal values
- `BOTH`: Display both hex and ASCII (default)

## Notes

- Valid ROM indices are 0-3 (corresponding to ROMs A, B, C, D)
- ROM D (index 3, 0x3000-0x33FF) is optional and lies in the range `Model1.isUnusedAddress()` reports, not in the one `Model1.isROMAddress()` reports
- Always call `Model1.activateTestSignal()` before using these methods
- Remember to call `Model1.deactivateTestSignal()` when finished
- ROM identification is based on a database of known ROM checksums
- The checksum calculation covers the entire ROM content
- `printROMContents(rom)` requires a logger, set via `setLogger()` here or on `Model1`; `printROMContents(output, rom)` does not

## Example

```cpp
#include <Model1.h>
#include <ROM.h>
#include <SerialLogger.h>

ROM rom;
SerialLogger logger;

void setup() {
  Serial.begin(115200);

  // Set up logger
  logger.begin();
  rom.setLogger(logger);

  Model1.begin();

  // Take control of the bus
  Model1.activateTestSignal();

  // Get information about ROM A (index 0)
  uint16_t startAddr = rom.getROMStartAddress(0);
  uint16_t length = rom.getROMLength(0);
  uint32_t checksum = rom.getChecksum(0);

  // Print ROM information
  Serial.print("ROM A Start Address: 0x");
  Serial.println(startAddr, HEX);
  Serial.print("ROM A Length: ");
  Serial.println(length);
  Serial.print("ROM A Checksum: 0x");
  Serial.println(checksum, HEX);

  // Try to identify the ROM
  const __FlashStringHelper* romName = rom.identifyROM();
  if (romName) {
    Serial.print("ROM Identified as: ");
    Serial.println(romName);
  } else {
    Serial.println("ROM not recognized");
  }

  // Print ROM contents (first 256 bytes in both hex and ASCII)
  Serial.println("\nROM A Contents:");
  rom.printROMContents(0, BOTH, true, 16);

  // Release control
  Model1.deactivateTestSignal();
}

void loop() {
}
```

## Dumping ROMs to SD Card

```cpp
bool dumpROMToSD(uint8_t rom, const char *filename);                 // One ROM, as raw binary
bool dumpROMToSD(uint8_t rom, String filename);                      // ... named by an Arduino String
bool dumpROMToSDF(uint8_t rom, const __FlashStringHelper *filename); // ... named by a FlashString
bool dumpAllROMsToSD(const char *filename);                          // All ROMs, concatenated
bool dumpAllROMsToSD(String filename);                               // ... named by an Arduino String
bool dumpAllROMsToSDF(const __FlashStringHelper *filename);          // ... named by a FlashString
```

Both require the TEST* signal to be active. A file that already exists is
replaced, so the file always holds exactly one image. Both return `false` if
the bus is not mutable, the card cannot be initialised, the file cannot be
replaced or opened, or a write is short. The bus is checked first: a dump that
is refused because the bus is not mutable logs one error and leaves an existing
file as it is. The card is mounted through [`SDCard`](SDCard.md).

The file name is taken as a C-string, as an Arduino `String` or, with the
`...F()` forms, as a FlashString: `ROM.dumpROMToSDF(0, F("rom0.bin"))`. The SD
library needs the name in RAM, so the FlashString forms copy it to the heap for
the length of the call.

```cpp
Model1.activateTestSignal();

if (!ROM.dumpROMToSD(0, "rom0.bin")) {
    logger.errF(F("ROM 0 dump failed"));
}

ROM.dumpAllROMsToSD("roms.bin");

Model1.deactivateTestSignal();
```
