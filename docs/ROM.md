# ROM

The `ROM` class provides high-level utilities for interacting with the TRS-80 Model I's ROM memory regions (A, B, C, D). It provides methods to query ROM information, calculate checksums, identify known ROM versions, display ROM contents in various formats and dump them to the SD card.

## Table of Contents

- [Constructor](#constructor)
- [Configuration Methods](#configuration-methods)
  - [setLogger](#void-setloggerilogger-logger)
  - [getLogger](#ilogger-getlogger-const)
- [ROM Information Methods](#rom-information-methods)
  - [getROMStartAddress](#uint16_t-getromstartaddressuint8_t-rom-const)
  - [getROMLength](#uint16_t-getromlengthuint8_t-rom-const)
  - [getChecksum](#uint32_t-getchecksumuint8_t-rom-const)
  - [identifyROM](#const-__flashstringhelper-identifyrom-const)
- [Content Methods](#content-methods)
  - [printROMContents](#bool-printromcontentsuint8_t-rom-print_style-style--both-bool-relative--true-uint16_t-bytesperline--32-const)
  - [printROMContents (output)](#bool-printromcontentsprint-output-uint8_t-rom-print_style-style--both-bool-relative--true-uint16_t-bytesperline--32-const)
  - [printROMContents (printer)](#bool-printromcontentsuint8_t-rom-contentprinter-printer-const)
- [Dumping ROMs to SD Card](#dumping-roms-to-sd-card)
- [Constants](#constants)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
ROM();
```

Creates a new ROM instance. The constructor touches no hardware, so a `ROM` can be a global object: `ROM rom;`, which is the object the samples on this page use. An object takes 2 bytes of SRAM, as the compiler counts them.

Reading a ROM needs the bus: call `Model1.begin()` and `Model1.activateTestSignal()` first. While the bus is not mutable a method that reads is refused: it logs one error that names the method, as in `ROM: getChecksum(): bus is not mutable; call Model1.activateTestSignal() first`, and returns 0, `nullptr` or `false`, as described with each method. A ROM number above 3 is refused in the same way.

## Configuration Methods

### `void setLogger(ILogger &logger)`

Sets the logger used for errors and warnings.

**Parameters:**

- `logger`: Reference to an ILogger implementation

_This is often useful for debugging as it tells what went wrong._

Without a logger of its own, a ROM logs to the logger of `Model1`, so `Model1.setLogger()` alone is enough to see its errors.

### `ILogger *getLogger() const`

Returns the logger in use: the one set with `setLogger()`, else the one of `Model1`.

**Returns:** The logger, or `nullptr` when neither has one

## ROM Information Methods

### `uint16_t getROMStartAddress(uint8_t rom) const`

Returns the start address of the selected ROM. It reads nothing and needs no bus.

**Parameters:**

- `rom`: ROM number (0-3 for ROMs A-D)

**Returns:** Start address of the ROM region; 0, after one error in the log, for a number above 3. 0 is the start address of ROM A as well, so this result does not show a wrong number.

| ROM number | ROM | Start Address | Length        | Last Address |
| ---------- | --- | ------------- | ------------- | ------------ |
| 0          | A   | 0x0000        | 4096 (0x1000) | 0x0FFF       |
| 1          | B   | 0x1000        | 4096 (0x1000) | 0x1FFF       |
| 2          | C   | 0x2000        | 4096 (0x1000) | 0x2FFF       |
| 3          | D   | 0x3000        | 1024 (0x0400) | 0x33FF       |

The addresses and lengths come from the memory map constants (see [Memory Map Constants](Model1.md#memory-map-constants)). Each ROM starts `M1_ROM_LENGTH` bytes after the one before it, from `M1_ROM_START`, so ROM D starts at `M1_ROM_START + 3 * M1_ROM_LENGTH`, which is `M1_ROM_D_START`. ROM A, B and C are `M1_ROM_LENGTH` long, ROM D `M1_ROM_D_LENGTH`.

**ROM D is optional.** Not every Model I has a ROM at 0x3000-0x33FF. This class reads the range as ROM 3 whether a ROM is fitted or not; where none is, what it reads there is not ROM content. `Model1.isROMAddress()` covers ROM A to C only (0x0000-0x2FFF); the addresses of ROM D lie in the range `Model1.isUnusedAddress()` reports.

### `uint16_t getROMLength(uint8_t rom) const`

Returns the length in bytes of the selected ROM. It reads nothing and needs no bus.

**Parameters:**

- `rom`: ROM number (0-3 for ROMs A-D)

**Returns:** Length of the ROM in bytes: 4096 for ROM A, B and C, 1024 for ROM D; 0, after one error in the log, for a number above 3

### `uint32_t getChecksum(uint8_t rom) const`

Reads every byte of the ROM and adds the bytes up. The checksum is the lower 16 bits of that sum.

**Parameters:**

- `rom`: ROM number (0-3 for ROMs A-D)

**Returns:** The checksum, 0 to 65535, in a `uint32_t`; 0, after one error in the log, when the ROM number is invalid or the bus is not mutable. A ROM can add up to 0 as well, so test `Model1.isMutable()` where the difference matters.

A slot without a ROM reads the same byte at every address, 0xFF where the data bus floats and 0x00 where it is pulled low. That byte comes from the Model I alone: the Arduino clears the latches of its data bus pins after every write, so none of its pull-ups is on while it reads. The checksum of such a slot is the length of the slot times that byte, cut to 16 bits: 0xF000 or 0 for ROM A, B and C, 0xFC00 or 0 for ROM D. `romChecksumIsEmpty()` from `utils.h`, which a sketch includes for it, tests for these two values. It cannot tell an empty slot from a ROM that happens to add up to one of them, so the SimpleROM example reports such a slot as "empty or faulty":

```cpp
#include <utils.h> // romChecksumIsEmpty(); neither Model1.h nor ROM.h brings it in

uint32_t checksum = rom.getChecksum(3);
if (romChecksumIsEmpty(checksum, rom.getROMLength(3)))
{
    Serial.println(F("ROM D appears empty or faulty"));
}
```

### `const __FlashStringHelper *identifyROM() const`

Tries to identify the ROM set of the machine: it calculates the checksums of ROM A, B, C and D, 13312 memory reads in all, and looks them up in a table of 21 known sets. Returns the name of the set, held in flash, or `nullptr` if unknown. `Serial.println()` and the `%S` of a logger's `F()` format take the name as it is.

The table has the Level I and Level II BASIC ROMs of the Model I in their versions, patched and TEC variants among them, the ROMs of the System-80, the LNW-80 and the HT-1080Z, and a diagnostic ROM. A name is at most 21 characters long, for example `LII v1.3`.

The checksum of ROM A has to match an entry of the table. For ROM B, C and D an entry may leave the checksum open, and of the entries that match, the one that names more of them is reported: System-80 ROM-4 and ROM-5 differ in ROM D alone, which only the ROM-4 entry names.

System-80 ROM-1 and ROM-2 carry the same four checksums in the table and cannot be told apart. Both are reported as "System-80-ROM-2 Black".

Two entries name ROM A alone and leave ROM B open as well: "LI v1.0" and "ADB Diagnostic ROM". They are reported for the checksum of ROM A, whatever is read from 0x1000 on. What a Model I returns where no ROM answers has not been measured, and for these two it does not count.

Level I BASIC is 4 KB, held in two 2 KB chips, and lies in ROM A. "LI v1.0" is the checksum of those 4 KB in a Level I image that was checked, 0xF6CE, and it covers v1.2 as well: the version of that image is not labelled, and the checksums the list behind the table gives for v1.2, 0x5D0C and 0x99C2, are those of its two halves, which add up to 0xF6CE. A v1.0 and a v1.2 machine are both reported as "LI v1.0"; the name `L1V1_2` stays in `ROMSignatures.h`, in no entry. "LI v1.1" names a checksum for ROM A and one for ROM B, 0x5A51 and 0x9F9A, which are most likely those of its two chips as well, and no machine reads them: a v1.1 machine is not named until the entry is keyed from a reading of one. Neither has been checked against a machine; the checks are on the list of [open hardware checks](../extras/bench/README.md#rom-checksums-of-a-level-i-machine-and-of-the-diagnostic-rom).

**Returns:**

- ROM identification string if known
- `nullptr` if ROM is unrecognized, after a warning in the log that names the four checksums and asks for them in a hardware report on GitHub once the edge connector has been cleaned and read again; a bus line that does not connect gives this warning too ([Troubleshooting](Troubleshooting.md#the-model-i-does-not-answer-or-crashes), step 12)
- `nullptr` when ROM A reads the same byte at every address, after a warning that names its checksum and asks whether the Model I is on and the shield seated: no ROM answered there, and no set of the table has such a ROM A
- `nullptr`, after one error in the log, when the bus is not mutable

## Content Methods

### `bool printROMContents(uint8_t rom, PRINT_STYLE style = BOTH, bool relative = true, uint16_t bytesPerLine = 32) const`

Logs a human-readable hexdump of the ROM contents in hex and ASCII.

**Parameters:**

- `rom`: ROM number (0-3 for ROMs A-D)
- `style`: Display style (ASCII, HEXADECIMAL, or BOTH)
- `relative`: If true, shows relative addresses; if false, shows absolute addresses
- `bytesPerLine`: Number of bytes to display per line (default: 32)

**Returns:** `false` when nothing was printed: there is no logger, the ROM number is invalid, the bus is not mutable or `bytesPerLine` is not 1 to 60, or there is no memory for the buffers of a line, which `Model1` logs to its own logger, as [`Model1.printMemoryContents()`](Model1.md#memory-display) says

_This form prints through the logger in use and nowhere else: the logger of the ROM or, without one, the logger of `Model1`. With neither it prints nothing and returns `false`; it does not fall back to `Serial`._

The dump itself is the one of [`Model1.printMemoryContents()`](Model1.md#memory-display), which describes the layout of a line and the styles. `relative` is `true` by default here, so the address column counts from `0000` for every ROM; `false` shows the addresses of the ROM in memory.

### `bool printROMContents(Print &output, uint8_t rom, PRINT_STYLE style = BOTH, bool relative = true, uint16_t bytesPerLine = 32) const`

Prints the same hexdump to any `Print`: `Serial`, an open SD card file, a console screen or a logger. No logger is needed.

**Parameters:**

- `output`: Where the dump is printed
- `rom`, `style`, `relative`, `bytesPerLine`: As above

**Returns:** `false` when nothing was printed: the ROM number is invalid, the bus is not mutable or `bytesPerLine` is not 1 to 60, or there is no memory for the buffers of a line, as above

```cpp
rom.printROMContents(Serial, 0);                        // ROM A to the serial port
rom.printROMContents(Serial, 3, HEXADECIMAL, true, 16); // ROM D, hex only, 16 bytes per line
```

The ROM number has to be given: `rom.printROMContents(Serial)` does not compile. Before 2.2.0 the compiler took it for the logger form, with `Serial` as ROM 1, so ROM B went to the logger, or nowhere without one, and a closed SD card file gave ROM A.

A whole ROM is a long dump: ROM A in the default layout is 128 lines, about 18000 characters, which take about a second and a half at 115200 baud. The bus is held for all of it, so select a refresh timer with `Model1.begin(1)` or `Model1.begin(2)`. The second and a half is what the serial line needs. The refresh takes about 80 % of the processor while it runs, as [DRAM Refresh While the TEST Signal Is Active](Model1.md#dram-refresh-while-the-test-signal-is-active) says, so the dump can take longer; how much longer has not been measured.

### `bool printROMContents(uint8_t rom, ContentPrinter printer) const`

Hands the ROM to a function of the sketch instead of printing it, to sum it, compare it with a copy or send it on in a format of your own. No buffer is allocated: the ROM is read in blocks of up to 64 bytes into an array on the stack, and the function is called once for each block, in order. No logger is needed.

**Parameters:**

- `rom`: ROM number (0-3 for ROMs A-D)
- `printer`: A function of the type `ContentPrinter`, `void (*)(const uint8_t *data, uint16_t length, uint16_t offset)`, which gets the bytes of a block, their number and the offset of the first one in the ROM

**Returns:** `true` when every block was handed over; `false` when the ROM number is invalid, the bus is not mutable or `printer` is null, which is an error in the log, `ROM: printROMContents(): printer is null`

The bus is checked once, before the first block. A block is valid only during the call, so copy what has to be kept. A function that releases the bus ends the walk: `Model1` refuses the next block, and logs it, and the call returns `false`.

```cpp
uint32_t sum = 0;

void addBlock(const uint8_t *data, uint16_t length, uint16_t offset) {
  for (uint16_t i = 0; i < length; i++) {
    sum += data[i];
  }
}

rom.printROMContents(0, addBlock); // ROM A, 64 bytes at a time
```

## Dumping ROMs to SD Card

```cpp
bool dumpROMToSD(uint8_t rom, const char *filename) const;                 // One ROM, as raw binary
bool dumpROMToSD(uint8_t rom, String filename) const;                      // ... named by an Arduino String
bool dumpROMToSDF(uint8_t rom, const __FlashStringHelper *filename) const; // ... named by a FlashString
bool dumpAllROMsToSD(const char *filename) const;                          // All ROMs, concatenated
bool dumpAllROMsToSD(String filename) const;                               // ... named by an Arduino String
bool dumpAllROMsToSDF(const __FlashStringHelper *filename) const;          // ... named by a FlashString
```

**Needs `#include <SDCard.h>` in the sketch.** The dumps go through `Model1.dumpMemoryToSD()`; the include brings the SD library into the build, and the library compiles its SD code only into a sketch that has it. Without it the sketch does not link, and the error names `sketch_needs_include_SDCard_h_for_the_SD_card()` ([SDCard](SDCard.md#the-sd-library-in-a-build)).

`dumpROMToSD()` writes one ROM to a file: 4096 bytes for ROM A, B or C and
1024 for ROM D. `dumpAllROMsToSD()` writes the range of all four, 0x0000 to
0x33FF, as one image of 13312 bytes, whether a ROM D is fitted or not.

Both require the TEST* signal to be active. A file that already exists is
replaced. Both return `false` if
the file name is null or empty, the ROM number is above 3, the bus is not mutable, the
card cannot be mounted, the file cannot be replaced or opened, or a write is
short. The file name and the ROM number are checked first, before the bus, as
`Model1.dumpMemoryToSD()` and `Video::captureToSD()` check theirs: a null or
empty name is refused with one error that says so, whether the bus is taken
or not. The bus is checked before the card: a dump that is refused because
the bus is not mutable logs one error and leaves an existing file as it is.
A dump that fails later has already removed the old file, and what it wrote
up to then stays on the card. The dump is the one of
[`Model1.dumpMemoryToSD()`](Model1.md#dumping-memory-to-sd-card), which
describes how the card is mounted, what an empty slot costs and the 8.3 file
names the SD library opens. The ROM logs one line for the outcome: an info
line that names the ROM, its address, its size and the file, or an error.

`true`, and the info line, mean that the SD library took every byte. The
last block and the size of the file reach the card only when the file is
closed at the end of the call, and the SD library reports nothing from that
step: neither `true` nor the info line confirms that the last block reached
the card, and a card that is pulled or fails in those last milliseconds can
leave a file of size 0. Keep the card in until the call has returned.

The file name is taken as a C-string, as an Arduino `String` or, with the
`...F()` forms, as a FlashString: `rom.dumpROMToSDF(0, F("rom0.bin"))`. The SD
library needs the name in RAM, so the FlashString forms copy it to the heap for
the length of the call; without the heap for it they return `false` after an
error that says so. A `String` without text, as one that found no memory has,
is refused with `false` and the error `ROM: dumpROMToSD(): a String argument
has no text, as when it found no memory` (or `dumpAllROMsToSD()`), a line about a failed allocation, which is skipped and counted while less than 800 bytes are free between the heap and the stack ([ILogger](ILogger.md#notes)).

```cpp
Model1.activateTestSignal();

if (!rom.dumpROMToSD(0, "rom0.bin")) {
    Serial.println(F("ROM A was not written"));
}

rom.dumpAllROMsToSD("roms.bin");

Model1.deactivateTestSignal();
```

## Constants

**PRINT_STYLE enum values**, declared in `Model1.h`:

- `ASCII`: Display only ASCII representation
- `HEXADECIMAL`: Display only hexadecimal values
- `BOTH`: Display both hex and ASCII (default)

`ROM.h` also declares the function pointer type `ContentPrinter`, which [`printROMContents(rom, printer)`](#bool-printromcontentsuint8_t-rom-contentprinter-printer-const) takes.

## Notes

- Valid ROM numbers are 0-3 (corresponding to ROMs A, B, C, D)
- ROM D (number 3, 0x3000-0x33FF) is optional and lies in the range `Model1.isUnusedAddress()` reports, not in the one `Model1.isROMAddress()` reports
- Always call `Model1.activateTestSignal()` before using these methods
- Remember to call `Model1.deactivateTestSignal()` when finished
- ROM identification is based on a table of known ROM checksums; a ROM set that is not in it, a damaged one for instance, is not recognized
- The checksum calculation covers the entire ROM content
- `printROMContents(rom)` requires a logger, set via `setLogger()` here or on `Model1`; `printROMContents(output, rom)` and `printROMContents(rom, printer)` do not
- A dump and a print run through `Model1`, which logs their details and failures to the logger set with `Model1.setLogger()`. A logger set on the ROM alone gets the errors of the ROM itself and one line for the outcome of a dump

## Example

```cpp
#include <Model1.h>
#include <ROM.h>
#include <SerialLogger.h>

ROM rom;
SerialLogger logger;

// Refreshes the Model I's RAM while the TEST* signal is active (Timer 2)
ISR(TIMER2_COMPA_vect)
{
    Model1.nextUpdate();
}

void setup()
{
    Serial.begin(115200);

    // One logger for Model1 and, through it, for the ROM
    Model1.setLogger(logger);

    // Runs at reset: switch the Arduino on, then the Model I, and press reset once the Model I runs (PinMapping.md#power-order)
    // Timer 2 refresh: this sketch prints while it holds the bus
    Model1.begin(2);

    // Take control of the bus; when it is refused, the logger says why
    if (!Model1.activateTestSignal())
    {
        return;
    }

    // Get information about ROM A (number 0)
    uint16_t startAddr = rom.getROMStartAddress(0);
    uint16_t length = rom.getROMLength(0);
    uint32_t checksum = rom.getChecksum(0);

    // Print ROM information
    Serial.print(F("ROM A Start Address: 0x"));
    Serial.println(startAddr, HEX);
    Serial.print(F("ROM A Length: "));
    Serial.println(length);
    Serial.print(F("ROM A Checksum: 0x"));
    Serial.println(checksum, HEX);

    // Try to identify the ROM
    const __FlashStringHelper *romName = rom.identifyROM();
    if (romName)
    {
        Serial.print(F("ROM Identified as: "));
        Serial.println(romName);
    }
    else
    {
        Serial.println(F("ROM not recognized"));
    }

    // Print all 4096 bytes of ROM A through the logger, in hex and ASCII, 16 to a line
    Serial.println(F("ROM A Contents:"));
    rom.printROMContents(0, BOTH, true, 16);

    // Release control
    Model1.deactivateTestSignal();
}

void loop()
{
}
```

## See Also

- [Model1](Model1.md) - takes the bus that every ROM access needs; the memory map, the hex dump and the memory dump behind this class
- [SDCard](SDCard.md) - the card the dumps are written to
- [ILogger](ILogger.md) - the loggers that `setLogger()` takes
- [ROM examples](../examples/Model1/ROM) - sketches that identify and read the ROMs
- [Troubleshooting](Troubleshooting.md) - what to check when the Model I does not answer, and what each log line means
