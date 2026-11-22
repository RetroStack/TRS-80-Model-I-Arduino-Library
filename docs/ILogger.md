# ILogger Interface

## Overview

The `ILogger` interface provides a standardized logging system for the TRS-80 Model 1 Arduino Library. It extends Arduino's `Print` class and offers multiple ways to log messages with different severity levels.

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Method Signatures](#method-signatures)
  - [Core Interface (Pure Virtual)](#core-interface-pure-virtual)
  - [String Methods](#string-methods)
  - [F() Macro Support (Flash Strings)](#f-macro-support-flash-strings)
  - [Print Interface](#print-interface)
  - [Muting and Minimum Level](#muting-and-minimum-level)
- [Usage Examples](#usage-examples)
  - [Basic Logging](#basic-logging)
  - [Printf-style Formatting](#printf-style-formatting)
  - [String Objects](#string-objects)
  - [F() Macro (Flash Strings)](#f-macro-flash-strings)
  - [Mixed Usage](#mixed-usage)
- [Memory Efficiency](#memory-efficiency)
- [Implementation Notes](#implementation-notes)
  - [For Library Users](#for-library-users)
  - [For Logger Implementers](#for-logger-implementers)
- [Available Implementations](#available-implementations)
- [Built-in Logger Implementations](#built-in-logger-implementations)
  - [SerialLogger](#seriallogger)
  - [CompositeLogger](#compositelogger)
- [See Also](#see-also)

## Features

- **Multiple Log Levels**: `info()`, `warn()`, `err()`, and `debug()` methods for different message types
- **Printf-style Formatting**: Support for format strings with variable arguments
- **String Object Support**: Direct logging of Arduino `String` objects as plain messages
- **F() Macro Support**: Memory-efficient logging of flash strings using the `F()` macro
- **Print Interface**: Inherits from `Print` for direct character/buffer output

## Method Signatures

### Core Interface (Pure Virtual)

```cpp
virtual void info(const char *fmt, ...) = 0;
virtual void warn(const char *fmt, ...) = 0;
virtual void err(const char *fmt, ...) = 0;
virtual void debug(const char *fmt, ...) = 0;
```

### String Methods

```cpp
void info(String message);      // Log a String as an info message
void warn(String message);      // Log a String as a warning message
void err(String message);       // Log a String as an error message
void debug(String message);     // Log a String as a debug message
```

These take the message itself, not a format string, and accept no additional
arguments. A `String` is normally built at runtime, and treating runtime text as
a format string turns any `%` it happens to contain -- in an SD filename, or a
line read from a file -- into a directive that consumes arguments nobody passed.
When you need formatting, put the format in a string literal or `F()` and pass
the runtime value as an argument.

### F() Macro Support (Flash Strings)

```cpp
void infoF(const __FlashStringHelper *fmt, ...);     // Log F() format string as info
void warnF(const __FlashStringHelper *fmt, ...);     // Log F() format string as warning
void errF(const __FlashStringHelper *fmt, ...);      // Log F() format string as error
void debugF(const __FlashStringHelper *fmt, ...);    // Log F() format string as debug

static void logInfoF(ILogger *logger, const __FlashStringHelper *fmt, ...);    // Log F() format string as info; nothing if logger is nullptr
static void logWarnF(ILogger *logger, const __FlashStringHelper *fmt, ...);    // Log F() format string as warning; nothing if logger is nullptr
static void logErrF(ILogger *logger, const __FlashStringHelper *fmt, ...);     // Log F() format string as error; nothing if logger is nullptr
static void logDebugF(ILogger *logger, const __FlashStringHelper *fmt, ...);   // Log F() format string as debug; nothing if logger is nullptr
```

The static forms are for code that holds a logger pointer that may be `nullptr`, such as the result of `getLogger()`: `ILogger::logErrF(logger, F("Read failed at 0x%04X"), address);` takes the place of `if (logger) logger->errF(...)` and costs the same. The arguments are evaluated even without a logger.

### Print Interface

```cpp
virtual size_t write(uint8_t ch) = 0;
virtual size_t write(const uint8_t *buffer, size_t size) = 0;
```

### Muting and Minimum Level

```cpp
enum Level { LOGGER_LEVEL_DEBUG, LOGGER_LEVEL_INFO, LOGGER_LEVEL_WARN, LOGGER_LEVEL_ERROR };

void mute();                          // Drop everything: lines of every level and the Print path
void unmute();                        // Log again, from the minimum level up
bool isMuted() const;                 // Check if the logger is muted

void setMinimumLevel(Level level);    // Drop the lines below a level
Level getMinimumLevel() const;        // Get the lowest level that is logged
```

Every logger has these, so code that holds an `ILogger&` or `ILogger*` can use them without knowing which logger it is:

```cpp
ILogger *logger = M1Shield.getLogger();
logger->setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);   // Warnings and errors only
logger->mute();                                        // Nothing at all
logger->unmute();                                      // Warnings and errors again
```

The levels are ordered from the least to the most severe: `LOGGER_LEVEL_DEBUG`, `LOGGER_LEVEL_INFO`, `LOGGER_LEVEL_WARN`, `LOGGER_LEVEL_ERROR`. A logger logs the lines at its minimum level and above. The default is `LOGGER_LEVEL_DEBUG`: every line passes, as it did before there was a minimum level. To drop every line, `mute()` the logger. `mute()` and the minimum level are independent: `unmute()` leaves the minimum level as it was set.

The Print path (`print()`, `println()`, `write()`) has no level. The minimum level does not affect it; only `mute()` drops it, and a muted `write()` returns 0.

A line that is dropped costs little: an `F()` line is not formatted, and a format line returns before its message is formatted.

Both settings are held in one byte of the logger and need no virtual method, so they add no entry to the vtable of any logger class.

### Basic Logging

```cpp
logger->info("System initialized");
logger->warn("Low memory warning");
logger->err("Connection failed");
logger->debug("Variable value: checking state");
```

### Printf-style Formatting

```cpp
int value = 42;
const char* status = "OK";
logger->info("Sensor reading: %d, Status: %s", value, status);
logger->warn("Temperature: %dC (threshold: %dC)", temp, threshold);
logger->err("Error code: 0x%02X", errorCode);
logger->debug("Debug: variable x=%d, y=%d", x, y);
```

### String Objects

```cpp
// Simple String messages (no additional arguments)
String message = "Dynamic message: " + String(counter);
logger->info(message);

String errorMsg = "Failed to connect to " + serverName;
logger->err(errorMsg);

// Text that came from a file, a directory listing or a sensor name is safe to
// log directly -- it is never interpreted as a format string.
logger->info(entryName);

// When you need formatting, the format itself is a literal or an F() string and
// the runtime value is an argument.
logger->info("Sensor %d reading: %dC", sensorId, temperature);
logger->warnF(F("Connection to %s: %s"), serverName.c_str(), connected ? "OK" : "FAILED");
```

### F() Macro (Flash Strings)

```cpp
// Simple messages using FlashString
logger->infoF(F("This string is stored in flash memory"));
logger->warnF(F("Low battery warning"));
logger->errF(F("Critical system error"));
logger->debugF(F("Debug: entering function"));

// Format strings with arguments (FlashString format in flash, values from RAM)
int temperature = 25;
int humidity = 60;
logger->infoF(F("Temperature: %dC, Humidity: %d%%"), temperature, humidity);
logger->warnF(F("Battery level: %d%% remaining"), batteryLevel);
logger->errF(F("Sensor %d failed with error code: 0x%02X"), sensorId, errorCode);
logger->debugF(F("Debug: loop iteration %d, state=%s"), iteration, state);
```

### Mixed Usage

```cpp
int temperature = 25;
String sensor = "DHT22";

// All of these work seamlessly:
logger->info("Temperature sensor initialized");                    // const char*
logger->infoF(F("Reading from sensor..."));                        // F() macro (simple)
logger->info(String("Sensor: ") + sensor);                         // String object (simple)
logger->info("Current temperature: %dC", temperature);            // const char* with formatting
logger->infoF(F("Sensor %s reading: %dC"), sensor.c_str(), temperature);  // F() with formatting
```

## Memory Efficiency

- **const char\* methods**: No memory overhead, strings in program memory
- **F() macro methods (`infoF`, `warnF`, `errF`)**: Format strings stored in flash memory, saves RAM significantly
- **String object methods**: Use heap memory, convenient but less efficient; they carry no format string, so they cost one extra `%s` pass and nothing more

**Best Practices for Memory Efficiency:**

1. Use `infoF(F("format"), ...)` for format strings - stores format in flash
2. Use `info("literal")` for simple const char\* literals
3. Use `info(stringObj)` sparingly for dynamic String objects
4. Avoid repeated String concatenation in logging calls

For memory-constrained applications, prefer `const char*` literals and `F()` macro methods over `String` objects.

## Implementation Notes

### For Library Users

Simply use any of the supported method signatures. The interface automatically handles the conversion and routing to the underlying logger implementation.

### For Logger Implementers

Implement only the three pure virtual methods:

```cpp
class MyLogger : public ILogger {
public:
    void info(const char *fmt, ...) override;
    void warn(const char *fmt, ...) override;
    void err(const char *fmt, ...) override;

    // Add using declarations to expose inherited overloads
    using ILogger::info;
    using ILogger::warn;
    using ILogger::err;

    size_t write(uint8_t ch) override;
    size_t write(const uint8_t *buffer, size_t size) override;
};
```

The `using` declarations are necessary to prevent method hiding when you declare the `const char*` versions in your derived class.

The loggers of the library format a message into `ILogger::LOG_MESSAGE_SIZE` bytes (255, the terminating zero included) and cut off what is longer. `ILogger` has a virtual destructor, so a logger can be deleted through an `ILogger*`.

A logger may also override the protected `_logFormatted(Level level, const char *message)`. It receives a message that is already formatted: every `F()` line, and every line a `CompositeLogger` forwards. Without the override such a message goes to the level methods as the argument of `"%s"` and is formatted into the logger's own buffer a second time.

`mute()` and `setMinimumLevel()` work on a logger of your own without any code for whatever `ILogger` does itself: the `F()` forms, the `String` forms and every line and printed text that reaches the logger through a `CompositeLogger`. The level methods and `write()` are yours, and a direct call to them is yours to filter. The protected `bool _accepts(Level level) const` tells whether a line of a level is to be logged (the logger is not muted and the level is not below its minimum level); ask it first, as the loggers of the library do, and ask `isMuted()` in `write()`:

```cpp
void MyLogger::info(const char *fmt, ...) {
    if (!_accepts(LOGGER_LEVEL_INFO))
        return;
    // format and write
}

size_t MyLogger::write(uint8_t ch) {
    if (isMuted())
        return 0;
    // write
}
```

## Available Implementations

- **SerialLogger**: Logs to Arduino Serial interface
- **CompositeLogger**: Broadcasts to multiple loggers
- **LoggerScreen**: Displays logs on screen with visual formatting

## See Also

- [SerialLogger](SerialLogger.md) - Serial port logging implementation
- [CompositeLogger](CompositeLogger.md) - Multi-logger broadcasting
- [LoggerScreen](LoggerScreen.md) - On-screen log display

## Built-in Logger Implementations

The library provides several ready-to-use logger implementations:

### SerialLogger

Outputs log messages to the Arduino Serial interface with formatted prefixes.

```cpp
#include <SerialLogger.h>

SerialLogger logger;
logger.info("System initialized");  // Output: [INFO] System initialized
logger.warn("Low memory");          // Output: [WARN] Low memory
logger.err("Connection failed");    // Output: [ERR ] Connection failed
```

### CompositeLogger

Forwards log messages to multiple registered loggers simultaneously, enabling multi-destination logging.

```cpp
#include <CompositeLogger.h>
#include <SerialLogger.h>

SerialLogger serialLogger;
// FileLogger fileLogger;  // Hypothetical file logger

CompositeLogger multiLogger;
multiLogger.addLogger(&serialLogger);
// multiLogger.addLogger(&fileLogger);

// Now logs go to both Serial and file
multiLogger.info("Message sent to all registered loggers");
```

The CompositeLogger is particularly useful for:

- **Development vs Production**: Log to Serial during development, add file/network logging for production
- **Redundancy**: Ensure critical logs reach multiple destinations
- **Debugging**: Temporarily add debug loggers without changing existing code
- **Performance Monitoring**: Send logs to both local storage and remote monitoring systems

See [CompositeLogger.md](CompositeLogger.md) for detailed usage examples and API reference.
