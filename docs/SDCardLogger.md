# SDCardLogger Class

The `SDCardLogger` class implements the `ILogger` interface and appends formatted log messages to a file on the SD card. It is intended for logging that must survive a reset or power cycle, where serial output is not available.

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Constructor](#constructor)
- [Initialization](#initialization)
- [Method Signatures](#method-signatures)
  - [Core Logging Methods](#core-logging-methods)
  - [Inherited Convenience Methods](#inherited-convenience-methods)
  - [Control Methods](#control-methods)
  - [Print Interface](#print-interface)
- [Usage Examples](#usage-examples)
  - [Basic Logging](#basic-logging)
  - [Checking Initialization](#checking-initialization)
  - [Mute/Unmute Control](#muteunmute-control)
- [Output Format](#output-format)
- [Implementation Details](#implementation-details)
- [Performance Considerations](#performance-considerations)
- [See Also](#see-also)

## Overview

`SDCardLogger` writes each log line to a file on the SD card, opening the file in append mode for every message. The card is mounted through [`SDCard`](SDCard.md), which owns the chip select pin of the shield's card slot.

## Features

- **Persistent Output**: Log survives resets and power cycles
- **Standard Log Levels**: Info, warning, error and debug with prefixes
- **Printf-style Formatting**: Full support for format strings and variable arguments
- **String & F() Macro Support**: Inherits convenience methods from `ILogger`
- **Mute/Unmute**: Ability to temporarily disable logging output
- **Configurable Filename**: Defaults to `log.txt`

## Constructor

```cpp
explicit SDCardLogger(const char *filename = "log.txt")
explicit SDCardLogger(String filename)
```

Creates a logger that appends to `filename` on the SD card. The path is copied, so the buffer or the `String` it came from may be reused or go away: `SDCardLogger logger(String("run") + number + ".log")`. It may be up to 31 characters long, and the SD library opens only 8.3 names (`session.log`, not `system_log.txt`).

## Initialization

```cpp
bool begin();
```

Initializes the SD card via `SDCard.remount()` and opens the log file for writing once, which creates it. Returns `false` if the card cannot be initialized or the file cannot be opened, for example because its name is not an 8.3 name.

> **Check the return value.** If `begin()` fails, it says why in one error line on `Serial`. The logging methods still accept calls but every message is silently discarded, so a missing or unreadable card produces a system that appears to run normally and logs nothing.

If the card is removed or a write fails later, the logger reports that once on `Serial` and then discards every message without touching the card, so the sketch is not held up. It does not look for the card again by itself: call `begin()` again once the card is back.

Call `M1Shield.begin(...)` before `SDCardLogger::begin()`, since the chip select pin comes from the shield.

## Method Signatures

### Core Logging Methods

```cpp
void info(const char *fmt, ...);     // Info messages with [INFO] prefix
void warn(const char *fmt, ...);     // Warning messages with [WARN] prefix
void err(const char *fmt, ...);      // Error messages with [ERR ] prefix
void debug(const char *fmt, ...);    // Debug messages with [DBUG] prefix
```

### Inherited Convenience Methods

```cpp
// String object support
void info(String msg);
void warn(String msg);
void err(String msg);
void debug(String msg);

// F() macro support (flash strings)
void info(const __FlashStringHelper *msg);
void warn(const __FlashStringHelper *msg);
void err(const __FlashStringHelper *msg);
void debug(const __FlashStringHelper *msg);
```

### Control Methods

```cpp
void mute();      // Disable all logging output
void unmute();    // Re-enable logging output
bool isMuted() const;                 // Check if the logger is muted

void setMinimumLevel(Level level);    // Drop the lines below a level, e.g. ILogger::LOGGER_LEVEL_WARN
Level getMinimumLevel() const;        // Get the lowest level that is logged

void setTimestampEnabled(bool enabled);   // Start each log line with the time since the start, and each run with a marker line (off by default)
bool isTimestampEnabled() const;          // Check if log lines start with a timestamp
```

`mute()`, `unmute()`, `isMuted()`, `setMinimumLevel()` and `getMinimumLevel()` come from [ILogger](ILogger.md#muting-and-minimum-level), which describes the levels and their order. The minimum level starts at `LOGGER_LEVEL_DEBUG`, where every line is written. A minimum level of `LOGGER_LEVEL_WARN` keeps the informational lines of the library, each of which costs an open and a close, off the card.

`setTimestampEnabled(true)` puts the time since the board started in front of every log line, as `HH:MM:SS` and a space. It is the format of the [LoggerScreen](LoggerScreen.md#visual-output-format) timestamps: always 8 characters, the hours count on past 24 and start again at `00` after 99. The time is `millis()`, so it starts at zero with every power-on or reset. Because the file is appended to and never emptied, the logger also writes one marker line per run, so that the runs can be told apart: the first time it writes to the file after `begin()` succeeded while timestamps are on, the line `HH:MM:SS [----] Logging started` goes in front. A later `begin()`, for instance after the card was put back, brings another marker. Text written through the Print path gets no timestamp. With timestamps off, which is the default, the file gets neither timestamps nor markers.

### Print Interface

```cpp
size_t write(uint8_t ch) override;
size_t write(const uint8_t *buffer, size_t size) override;
void flush() override;    // Write a line that has not ended yet
```

Text from `print()` and `println()` is held back, up to 64 characters, and written with one open when its line ends, with the next log message or on `flush()`. A muted logger discards it and `write()` returns 0.

## Usage Examples

### Basic Logging

```cpp
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>
#include <SDCardLogger.h>
#include <utils.h> // freeMemory()

Display_ST7789_320x240 displayProvider;
SDCardLogger logger("session.log");

void setup() {
    M1Shield.begin(displayProvider);
    logger.begin();

    logger.info("System initialized");
    logger.warn("Low memory: %d bytes free", freeMemory());
    logger.err(F("Failed to read ROM"));
}
```

### Checking Initialization

```cpp
SDCardLogger logger;

void setup() {
    M1Shield.begin(displayProvider);

    if (!logger.begin()) {
        // No card, or the card could not be initialized. Fall back to
        // serial so the failure is visible.
        Serial.begin(115200);
        Serial.println(F("SD logging unavailable"));
    }
}
```

### Mute/Unmute Control

```cpp
logger.info("Starting bulk transfer...");
logger.mute();          // Avoid one SD write per byte
transferRomImage();
logger.unmute();
logger.info("Transfer complete");
```

## Output Format

Messages are appended one per line, with the same prefixes the other loggers use:

```
[INFO] System initialized
[WARN] Low memory: 512 bytes free
[ERR ] Connection timeout after 5000ms
[DBUG] Variable x=42, state=READY
```

With `setTimestampEnabled(true)`, two runs in one file:

```
00:00:02 [----] Logging started
00:00:02 [INFO] System initialized
00:14:51 [WARN] Low memory: 512 bytes free
00:00:01 [----] Logging started
00:00:01 [INFO] System initialized
```

## Implementation Details

- Formatting uses `vsnprintf()` into a 255-byte stack buffer; longer messages are truncated.
- The file is opened in append mode and closed for each message, so the log is consistent on disk even if the board resets mid-run.
- Each message is one open/close cycle: the level prefix and the message body are written together.
- When muted, the logging methods return before touching the card.

## Performance Considerations

- **Cost per message**: Each `close()` flushes the FAT and the directory entry, so a single log line costs several tens of milliseconds and rewrites the same sectors repeatedly. Do not log from a tight loop or from timing-sensitive bus code.
- **Flash wear**: The repeated directory-sector rewrites wear the card faster than the log size alone suggests.
- **Alternative**: For high-rate logging, use [CompositeLogger](CompositeLogger.md) with [SerialLogger](SerialLogger.md) during development and enable the SD destination only when persistence is required.
- **Memory usage**: One 255-byte stack buffer during formatting; no dynamic allocation.

## See Also

- [ILogger](ILogger.md) - Base interface documentation
- [SerialLogger](SerialLogger.md) - Serial port logging
- [CompositeLogger](CompositeLogger.md) - Multi-destination logging
- [LoggerScreen](LoggerScreen.md) - On-screen log display
- [M1Shield](M1Shield.md) - `getSDCardSelectPin()` and `isSDCardInserted()`
