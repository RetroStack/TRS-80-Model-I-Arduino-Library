# CompositeLogger

`CompositeLogger` is a logger that writes nothing itself: it hands every line and every printed character to the loggers that are registered with it, up to eight of them. It is an [ILogger](ILogger.md), so one `setLogger()` call can send the log to the serial port, to a file on the SD card and to the display at once. Create one (`CompositeLogger logger;`), add the loggers with `addLogger()` and hand the composite to whatever is to log.

## Table of Contents

- [Constructor](#constructor)
- [Logger Management Methods](#logger-management-methods)
  - [addLogger](#bool-addloggerilogger-logger)
  - [removeLogger](#bool-removeloggerilogger-logger)
  - [By reference](#by-reference)
  - [clearLoggers](#void-clearloggers)
  - [getLoggerCount](#uint8_t-getloggercount-const)
  - [hasLogger](#bool-hasloggerconst-ilogger-logger-const)
- [Logging Methods](#logging-methods)
- [Print Interface](#print-interface)
- [Muting and Minimum Level](#muting-and-minimum-level)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
CompositeLogger();
```

Creates an empty composite logger with no registered loggers. Lines logged to it then go nowhere. It can be a global object, and it touches no hardware. The samples on this page use these three objects:

```cpp
SerialLogger serialLogger;
SDCardLogger cardLogger("session.log");
CompositeLogger logger;
```

## Logger Management Methods

The composite keeps pointers to the loggers and does not own them: a logger has to exist for as long as it is registered. Loggers can be added and removed at any time.

### `bool addLogger(ILogger* logger)`

Registers a logger. From then on it gets every line and all printed text, after the loggers that were added before it.

- **Parameters**: `logger` - Pointer to the logger to register
- **Returns**: `true` if the logger was added. `false`, and nothing changes, for a null pointer, for the composite itself, for a logger that is registered already and when eight loggers are registered

Nothing is logged about a refusal, so check the result where it matters. A null pointer is refused on purpose: `logger.addLogger(loggerScreen->asLogger())` is safe when a [LoggerScreen](LoggerScreen.md#ilogger-compatibility) has no memory for its adapter and returns `nullptr`.

### `bool removeLogger(ILogger* logger)`

Takes a logger off the list. The loggers behind it move up, so the others keep their order.

- **Parameters**: `logger` - Pointer to the logger to remove
- **Returns**: `true` if the logger was registered and is removed, `false` if it was not registered or the pointer is null

### `void clearLoggers()`

Removes all registered loggers from the composite logger.

### `uint8_t getLoggerCount() const`

- **Returns**: Number of currently registered loggers (0-8)

### `bool hasLogger(const ILogger* logger) const`

- **Parameters**: `logger` - Pointer to the logger to look for; a `const ILogger *` can be passed as it is
- **Returns**: `true` if the logger is currently registered, `false` otherwise and for a null pointer

### By reference

```cpp
bool addLogger(ILogger &logger);
bool removeLogger(ILogger &logger);
bool hasLogger(const ILogger &logger) const;
```

The same three methods take the logger by reference, the way every `setLogger()` of the library does. They do what the pointer forms do and refuse what those refuse: `addLogger()` returns `false` for the composite itself, a logger that is registered already and a ninth logger. A logger added one way can be found and removed the other way.

```cpp
logger.addLogger(serialLogger);    // Same as addLogger(&serialLogger)
logger.removeLogger(serialLogger); // Same as removeLogger(&serialLogger)
```

## Logging Methods

`info()`, `warn()`, `err()` and `debug()` take a format string and its arguments, as in `void info(const char *fmt, ...)`. `CompositeLogger` has them from [FormatLogger](ILogger.md#formatlogger), the base it is built on. Each formats a message as `printf()` does, once, and hands the formatted message to every registered logger at the level of the call, in the order the loggers were added. Each logger writes it in its own way: a `SerialLogger` with its prefix on the port, an `SDCardLogger` into its file.

The other forms come from [ILogger](ILogger.md#logging-methods) and are forwarded in the same way: `infoF()`, `warnF()`, `errF()` and `debugF()` with the format in flash, and the forms that take a `String` as the message.

```cpp
logger.addLogger(serialLogger);
logger.addLogger(cardLogger);

logger.infoF(F("%u loggers registered"), logger.getLoggerCount()); // One line on Serial, one in the file
```

A message is formatted into 255 bytes whatever the number of loggers, and is cut at 254 characters, see [Message Length](ILogger.md#message-length). [Which Argument Is a Format String](ILogger.md#which-argument-is-a-format-string) and [Conversions on the Mega](ILogger.md#conversions-on-the-mega) apply as for every logger.

## Print Interface

```cpp
size_t write(uint8_t ch) override;
size_t write(const uint8_t *buffer, size_t size) override;
void flush() override;
using ILogger::write;
```

Text printed to the composite with `print()` and `println()` goes to every registered logger that is not muted, as it is. So does what is written with any form of `write()`: `logger.write("text")`, a buffer of `char` with its size, or a single number as the one byte it is. [ILogger](ILogger.md#print-interface) lists the forms. A single character reaches each logger as a buffer of one byte, through its `write(buffer, size)`.

`write()` returns what it took from the caller, which is what `Print` expects of it: the size of the buffer, or 1 for a single character, when at least one logger took any of it. The number of loggers does not count, and neither do the carriage returns a logger adds: a buffer of 3 characters gives 3 with one logger and with eight. `print()` and `println()` on a composite therefore return the length of their text. `write()` returns 0 when no logger took anything: without a logger, when every logger is muted or has failed, and while the composite is muted.

A [SerialLogger](SerialLogger.md#print-interface) and an [SDCardLogger](SDCardLogger.md#print-interface) count differently when they are called directly: they return what they wrote, the added carriage returns included.

`flush()` calls `flush()` on every registered logger. An [SDCardLogger](SDCardLogger.md#print-interface) holds text from `print()` back until its line ends; `flush()` on the composite makes it write what it holds. A [SerialLogger](SerialLogger.md#print-interface) waits until `Serial` has sent what was written to it, which takes up to about 6 ms at 115200 baud, and returns at once while `Serial` does not transmit. `flush()` is forwarded whether or not anything is muted: what a logger holds back was accepted before.

## Muting and Minimum Level

`mute()`, `unmute()`, `isMuted()`, `setMinimumLevel()` and `getMinimumLevel()` come from [ILogger](ILogger.md#muting-and-minimum-level), which describes the levels and their order. They exist twice in a composite set-up, and both apply:

- **On the composite**: `logger.mute()` silences every destination at once, and `logger.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN)` forwards warnings and errors only. A line the composite drops is not formatted. A muted `write()` returns 0. A line that a subclass hands to the protected `_logFormatted()` itself is dropped the same way, as on the other loggers of the library.
- **On a registered logger**: `serialLogger.mute()` silences that destination only; the others still get every line and all printed text. A minimum level on one logger filters that destination only. This also works for the adapter of a [LoggerScreen](LoggerScreen.md#ilogger-compatibility) and for a logger of your own.

```cpp
logger.addLogger(serialLogger);
logger.addLogger(cardLogger);

cardLogger.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN); // The card gets warnings and errors
logger.infoF(F("Serial only"));
logger.errF(F("Serial and card"));

logger.mute();                                          // Neither gets anything
```

[`ILogger::accepts(&logger, level)`](ILogger.md#a-logger-that-may-be-null) asks the composite alone: it is `true` when the composite takes the line, even if every registered logger drops it.

## Notes

- **Eight loggers.** The limit is fixed in the class. A composite can be registered with another composite, which is the way past it.
- **Loops are cut.** A composite cannot be added to itself. When two composites are registered with each other, or a logger logs to the composite from inside its own call, the line comes back to a composite that is busy forwarding. It drops what comes back, so every logger takes a line once and nothing recurses. The same holds for printed text and for `flush()`.
- **One slow logger slows all.** The loggers are called one after the other, and a call returns when the last one is done. With an `SDCardLogger` among them every line waits for the card.
- **A logger that fails does not stop the others.** An `SDCardLogger` whose card is gone drops its lines; the loggers behind it still get theirs.
- **Size.** A `CompositeLogger` object takes 23 bytes of SRAM, as the compiler counts them, 16 of them for the eight pointers. It allocates nothing on the heap.
- **Stack.** A line is formatted once, into 255 bytes on the stack, and the loggers of the library take the formatted message without a second buffer. The deepest path, an `F()` line into a `LoggerScreen` and a `SerialLogger` on an ST7789 display, comes to about 670 bytes, added up from the stack frames in the compiled code and not measured on a running board. A logger of your own that does not override `_logFormatted()` adds its own buffer, see [Implementing a Logger](ILogger.md#implementing-a-logger).

## Example

```cpp
#include <Model1.h>
#include <CompositeLogger.h>
#include <SerialLogger.h>
#include <SDCardLogger.h>

SerialLogger serialLogger;
SDCardLogger cardLogger("session.log");
CompositeLogger logger;

void setup() {
  Serial.begin(115200);

  // Serial always; the card only when it is there
  logger.addLogger(serialLogger);
  if (cardLogger.begin()) {
    logger.addLogger(cardLogger);
  }

  // The card keeps the warnings and errors, Serial shows everything
  cardLogger.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);

  // One logger for Model1 and the hardware classes that use it
  Model1.setLogger(logger);
  Model1.begin();

  logger.infoF(F("Logging to %u destinations"), logger.getLoggerCount());

  // Refused, because the bus was not taken: the error goes to Serial and to the card
  Model1.readMemory(0x0000);
}

void loop() {
}
```

## See Also

- [ILogger](ILogger.md) - the interface: levels, the three forms of a call, format strings, muting
- [SerialLogger](SerialLogger.md) - logs to the serial port
- [SDCardLogger](SDCardLogger.md) - logs to a file on the SD card
- [LoggerScreen](LoggerScreen.md) - shows the log on the display; registered through `asLogger()`
