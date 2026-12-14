# ILogger

`ILogger` is the interface that every logger of the library implements and that every class of the library logs through: `Model1.setLogger()`, `M1Shield.setLogger()` and the others take an `ILogger &`. It is an Arduino `Print` with four log levels, each in three forms, and with muting and a minimum level. A sketch does not create an `ILogger`. It creates one of the loggers, a [SerialLogger](SerialLogger.md), an [SDCardLogger](SDCardLogger.md), a [CompositeLogger](CompositeLogger.md) or the adapter of a [LoggerScreen](LoggerScreen.md#ilogger-compatibility), or it [implements one](#implementing-a-logger).

## Table of Contents

- [Log Levels](#log-levels)
- [Logging Methods](#logging-methods)
  - [Format Strings](#format-strings)
  - [String Objects](#string-objects)
  - [F() Format Strings](#f-format-strings)
  - [A Logger That May Be Null](#a-logger-that-may-be-null)
  - [Print Interface](#print-interface)
- [Which Argument Is a Format String](#which-argument-is-a-format-string)
- [Conversions on the Mega](#conversions-on-the-mega)
- [Message Length](#message-length)
- [Muting and Minimum Level](#muting-and-minimum-level)
- [Implementing a Logger](#implementing-a-logger)
  - [FormatLogger](#formatlogger)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Log Levels

```cpp
enum Level : uint8_t { LOGGER_LEVEL_DEBUG, LOGGER_LEVEL_INFO, LOGGER_LEVEL_WARN, LOGGER_LEVEL_ERROR };
```

The levels are ordered from the least to the most severe. Outside of a logger class the names carry the class: `ILogger::LOGGER_LEVEL_WARN`.

| Level                | Methods                              | Prefix    | What the library logs at it                                                                                   |
| -------------------- | ------------------------------------ | --------- | ------------------------------------------------------------------------------------------------------------- |
| `LOGGER_LEVEL_DEBUG` | `debug()`, `debugF()`, `logDebugF()` | `[DBUG] ` | Progress, such as the bytes of a dump written so far                                                          |
| `LOGGER_LEVEL_INFO`  | `info()`, `infoF()`, `logInfoF()`    | `[INFO] ` | Outcomes, such as a file that was written                                                                     |
| `LOGGER_LEVEL_WARN`  | `warn()`, `warnF()`, `logWarnF()`    | `[WARN] ` | A call with nothing to do, an argument that was corrected, or a hazard or a requirement the call goes on past |
| `LOGGER_LEVEL_ERROR` | `err()`, `errF()`, `logErrF()`       | `[ERR ] ` | A call that was refused or that failed                                                                        |

The hazards and requirements are those the bus layer finds and cannot settle itself: a line that reads low on its pull-up, a Model I that appears to be off, a bus taken without memory refresh, a started `Serial1`, `Serial2` or `Serial3`, and the refresh timer of `Model1.begin(1)` or `begin(2)`, whose interrupt function has to call `Model1.nextUpdate()`, which the library cannot check. That last warning comes in a correct start as well: it names a duty of the sketch, not a fault.

The prefix is what [SerialLogger](SerialLogger.md) and [SDCardLogger](SDCardLogger.md) start a line with. A logger of your own decides for itself how a level shows.

## Logging Methods

The samples on this page use `SerialLogger logger;`. Every logger takes the same calls.

### Format Strings

```cpp
virtual void info(const char *fmt, ...) = 0;
virtual void warn(const char *fmt, ...) = 0;
virtual void err(const char *fmt, ...) = 0;
virtual void debug(const char *fmt, ...) = 0;
```

Log one line at a level. `fmt` is a `printf()` format, and the arguments behind it fill its conversions; [Conversions on the Mega](#conversions-on-the-mega) lists the ones that work. These four are what a logger class implements, or takes from [FormatLogger](#formatlogger). On the loggers of the library a null format logs nothing, as it does in the `F()` forms.

```cpp
uint16_t address = 0x3C00;
uint8_t value = 0x20;

logger.info("Video memory starts at 0x%04X", address);
logger.warn("Unexpected value %u at 0x%04X", value, address);
logger.err("Read failed");
logger.debug("Uptime %lu ms", millis());
```

The format text of these calls is a string literal, and on the Mega a string literal takes up SRAM for the whole run of the sketch. The `F()` forms below keep it in flash.

### String Objects

```cpp
void info(String message);
void warn(String message);
void err(String message);
void debug(String message);
```

Log an Arduino `String` as one line. These take the message itself, not a format string, and no further arguments: a `%` in the text is logged as a `%`. That makes them the form for text that is built at runtime. A `String` that could not be allocated, as one that a concatenation found no memory for, has no text; it is logged as a line with an empty message, so that the line is not lost.

```cpp
String name = "DUMP.BIN";
logger.info(name);                     // The text as it is
logger.info(String("File: ") + name);  // Built at runtime, on the heap
```

### F() Format Strings

```cpp
void infoF(const __FlashStringHelper *fmt, ...);
void warnF(const __FlashStringHelper *fmt, ...);
void errF(const __FlashStringHelper *fmt, ...);
void debugF(const __FlashStringHelper *fmt, ...);
```

Log one line whose format is held in flash: the same as the format string forms, with the format wrapped in `F()`. The format is read straight from flash while the line is formatted and takes up no SRAM. This is the form the library itself uses, and the one to prefer in a sketch. A null format logs nothing.

```cpp
uint16_t address = 0x3C00;

logger.infoF(F("Video memory starts at 0x%04X"), address);
logger.errF(F("Read failed"));
```

There is no `info(F("..."))`. That call compiles, because a `String` can be made from an `F()` text, but it copies the text to the heap first, which is what `F()` was meant to avoid.

### A Logger That May Be Null

```cpp
template <typename... Args> static void logInfoF(ILogger *logger, const __FlashStringHelper *fmt, Args... args);
template <typename... Args> static void logWarnF(ILogger *logger, const __FlashStringHelper *fmt, Args... args);
template <typename... Args> static void logErrF(ILogger *logger, const __FlashStringHelper *fmt, Args... args);
template <typename... Args> static void logDebugF(ILogger *logger, const __FlashStringHelper *fmt, Args... args);
```

The same four `F()` forms for code that holds a logger pointer that may be `nullptr`, such as the result of a `getLogger()`. With a logger they call its `infoF()`, `warnF()`, `errF()` or `debugF()`; without one they do nothing. `ILogger::logErrF(logger, ...)` takes the place of `if (ILogger::isSet(logger)) logger->errF(...)` and compiles to that test and that call, and to nothing at all in a sketch that makes no logger object. They have no `const char *` or `String` form, the one exception to the three forms of a text function: they serve the `F()` formats of the library's own lines. For a C string or a `String`, test the pointer with `isSet()` below and call the logger's `info()`, `warn()`, `err()` or `debug()`.

```cpp
ILogger *log = Model1.getLogger();     // nullptr when no logger was set
ILogger::logWarnF(log, F("Checksum 0x%04X is not in the table"), 0xAE60);
```

The arguments are evaluated before the test, with or without a logger. An argument that reads hardware or takes time belongs behind an `if (ILogger::accepts(log, level))` of your own, described below, which also passes it over for a logger that is muted or drops that level.

```cpp
static bool isSet(const ILogger *logger);
```

Tells whether a logger pointer is set, which is when it is not `nullptr`. The four helpers above test the pointer with it, and so do the classes of the library wherever they log. In a sketch that makes no logger object at all, `isSet()` is `false` without looking at the pointer: no logger constructor runs, so the compiler knows that the flag it reads stays `false`, and drops every line logged behind it, together with its text. Test a logger pointer of your own with `isSet()` too, so that your log lines leave the sketch in the same way.

```cpp
static bool accepts(const ILogger *logger, Level level);
```

Tells whether a line of `level` logged now would be logged: the pointer is set, the logger is not muted and `level` is not below its minimum level. It is `false` for `nullptr`, and like `isSet()` it is `false` without a test in a sketch that makes no logger object, which drops what stands behind it. It asks only that logger, by its own mute and minimum level: the loggers registered with a [CompositeLogger](CompositeLogger.md#muting-and-minimum-level) keep theirs, so they may still drop a line that `accepts()` says the composite takes.

```cpp
ILogger *log = Model1.getLogger();
if (ILogger::accepts(log, ILogger::LOGGER_LEVEL_DEBUG)) // The card is asked only for a logger that keeps the line
{
  ILogger::logDebugF(log, F("SD card: %S"), SDCard.getStatusText(SDCard.getStatus()));
}
```

### Print Interface

```cpp
virtual size_t write(uint8_t ch) = 0;
virtual size_t write(const uint8_t *buffer, size_t size) = 0;
using Print::write;
size_t write(unsigned long n);
size_t write(long n);
size_t write(unsigned int n);
size_t write(int n);
```

A logger is a `Print`, so `print()` and `println()` of the Arduino core work on it, and it can be handed to anything that prints to a `Print &`: `Model1.printMemoryContents(logger, 0x3C00, 64)` or `rom.printROMContents(logger, 0)`. What is printed this way has no level, no prefix and no timestamp: it is text as it is. Only [`mute()`](#muting-and-minimum-level) stops it.

`write()` has the forms it has on `Serial`. The first two are the ones a logger implements. `using Print::write;` keeps the two that `Print` adds for `char`, and the last four take a number:

```cpp
logger.write("text");    // The text, 4 characters
logger.write(buffer, 4); // 4 characters of a buffer of char or of uint8_t
logger.write('A');       // One character
logger.write(65);        // The same character: a number is the one byte it is, never its digits
logger.write(0);         // One byte of the value 0
```

A number wider than a byte is cut to its low byte, as on `Serial`; `print()` is what writes a number as digits. The number forms are there so that `write(0)` means a byte: without them the compiler could not tell it from a text that is not there.

## Which Argument Is a Format String

| Call                                                            | First argument is                          |
| --------------------------------------------------------------- | ------------------------------------------ |
| `info(fmt, ...)`, `warn()`, `err()`, `debug()`                  | A `printf()` format, when it is a C-string |
| `infoF(F(...), ...)`, `warnF()`, `errF()`, `debugF()`           | A `printf()` format                        |
| `ILogger::logInfoF(logger, F(...), ...)` and its three siblings | A `printf()` format (the second argument)  |
| `info(String)`, `warn(String)`, `err(String)`, `debug(String)`  | The message, never a format                |
| `print()`, `println()`, `write()`                               | Text as it is, never a format              |

Text that comes from outside the sketch, a file name, a line read from a file or from `Serial`, must never be the format. A `%` in it is taken for a conversion, and the conversion reads an argument that nobody passed: the line shows garbage, and a `%s` can read from any address.

The trap is the type. A `char *` or a `const char *` picks the format form, not the `String` form, and that is what `File::name()` of the SD library and every `char` buffer are:

```cpp
char name[13] = "100%s.TXT";           // A name as a directory listing can give it

// logger.info(name);                  // WRONG: name is the format, and its %s reads an argument that is not there
logger.infoF(F("File: %s"), name);     // Right: the text is an argument
logger.info("%s", name);               // Right
logger.info(String(name));             // Right: a String is never a format
```

Nothing warns about the wrong call at any setting of the compiler warnings in the Arduino IDE: avr-gcc names a format that is not a literal and has no arguments only with `-Wformat-security`, which neither "More" nor "All" adds. The CI of the library adds it for the files of this repository.

## Conversions on the Mega

The format is handled by the `printf()` of the AVR C library, in the version the Arduino build links. The conversions the library uses in its own log lines:

| Conversion                 | Argument                                                                                   |
| -------------------------- | ------------------------------------------------------------------------------------------ |
| `%d`, `%u`, `%X`, `%c`     | An `int` or `unsigned int`, which is 16 bits on the Mega; `uint8_t` and `char` fit as well |
| `%lu`                      | An `unsigned long` (32 bits): `millis()`, `micros()`, a file size                          |
| `%s`                       | A string in RAM: a `char *`, or `c_str()` of a `String`                                    |
| `%S`                       | A string in flash: an `F()` text or what `getStatusText()` and `identifyROM()` return      |
| `%04X`, `%3d` and the like | Widths and zero padding                                                                    |

`%ld` is the conversion for a signed `long`.

Two things that do not work:

- **`%f` prints `?`.** The Arduino build links the `printf()` without floating point. Convert the number first, with `dtostrf()` into a `char` buffer that goes to `%s`, or log integers: `%d.%02d` with the whole part and the hundredths.
- **`%d` does not fit `millis()`.** A conversion that is narrower than its argument prints a wrong number and gets every argument behind it wrong as well. `millis()`, `micros()` and every `uint32_t` need `%lu`.

```cpp
float volts = 4.87;
char text[8];
dtostrf(volts, 4, 2, text);            // "4.87"

logger.infoF(F("%s V after %lu ms"), text, millis());
```

For the format string forms the compiler checks the conversions against the arguments, when the compiler warnings in the preferences of the Arduino IDE are set to "More" or "All"; a format that is not a literal is a case of its own, as [Which Argument Is a Format String](#which-argument-is-a-format-string) says. Nothing checks an `F()` format.

## Message Length

```cpp
static const size_t LOG_MESSAGE_SIZE = 255;
```

A formatted message has room for `ILogger::LOG_MESSAGE_SIZE` bytes, the terminating zero included: 254 characters. What is longer is cut off, without a note. This holds for the `F()` forms on every logger that does not override `_format()`, because `ILogger` formats them itself, and for the format string and `String` forms of every logger built on [FormatLogger](#formatlogger), as `SerialLogger`, `SDCardLogger`, `CompositeLogger` and the adapter of a `LoggerScreen` are. The level prefix and a timestamp do not count: they are written next to the message. Text printed through the Print path is not formatted and has no limit.

## Muting and Minimum Level

```cpp
void mute();
void unmute();
bool isMuted() const;

void setMinimumLevel(Level level);
Level getMinimumLevel() const;
```

- `mute()` drops everything from now on: the lines of every level and the Print path. A muted `write()` returns 0.
- `unmute()` logs again, from the minimum level up.
- `setMinimumLevel()` drops the lines below a level. The default is `LOGGER_LEVEL_DEBUG`, which lets every line pass. The Print path has no level and is not affected.

Every logger has these, so code that holds an `ILogger &` or `ILogger *` can use them without knowing which logger it is:

```cpp
logger.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);   // Warnings and errors only
logger.mute();                                        // Nothing at all
logger.unmute();                                      // Warnings and errors again
```

`mute()` and the minimum level are independent: `unmute()` leaves the minimum level as it was set.

A line that is dropped costs little: an `F()` line is not formatted, and a format line returns before its message is formatted. Its arguments are still evaluated; [`ILogger::accepts()`](#a-logger-that-may-be-null) tells beforehand whether the line would be logged.

Both settings are held in one byte of the logger and need no virtual method, so they add no entry to the vtable of any logger class.

## Implementing a Logger

A logger class derives from `ILogger` and implements the six methods the interface declares pure virtual: `info()`, `warn()`, `err()` and `debug()` with a format string, and the two `write()` methods of the Print path. Everything else comes from `ILogger`: the `String` forms, the `F()` forms, the forms for a null logger, muting and the minimum level. A logger built on [FormatLogger](#formatlogger), below, implements three methods instead.

```cpp
#include <ILogger.h>

// Writes every line to Serial and counts the warnings and errors
class CountingLogger : public ILogger
{
public:
  uint16_t warnings = 0;
  uint16_t errors = 0;

  void info(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));
  void warn(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));
  void err(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));
  void debug(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));

  // The four methods above hide the String forms of ILogger; these bring them back
  using ILogger::debug;
  using ILogger::err;
  using ILogger::info;
  using ILogger::warn;

  size_t write(uint8_t ch) override;
  size_t write(const uint8_t *buffer, size_t size) override;

  // The two methods above hide the other forms of write(); this brings them back
  using ILogger::write;

protected:
  void _logFormatted(Level level, const char *message) override;
};

// Take every line, formatted once: from the level methods, the F() and String forms and a CompositeLogger
void CountingLogger::_logFormatted(Level level, const char *message)
{
  if (!_accepts(level))
    return;

  if (level == LOGGER_LEVEL_WARN)
    warnings++;
  if (level == LOGGER_LEVEL_ERROR)
    errors++;

  Serial.print(_levelPrefix(level));
  Serial.println(message);
}

void CountingLogger::info(const char *fmt, ...)
{
  va_list arguments;
  va_start(arguments, fmt);
  _format(LOGGER_LEVEL_INFO, fmt, arguments, false);
  va_end(arguments);
}

void CountingLogger::warn(const char *fmt, ...)
{
  va_list arguments;
  va_start(arguments, fmt);
  _format(LOGGER_LEVEL_WARN, fmt, arguments, false);
  va_end(arguments);
}

void CountingLogger::err(const char *fmt, ...)
{
  va_list arguments;
  va_start(arguments, fmt);
  _format(LOGGER_LEVEL_ERROR, fmt, arguments, false);
  va_end(arguments);
}

void CountingLogger::debug(const char *fmt, ...)
{
  va_list arguments;
  va_start(arguments, fmt);
  _format(LOGGER_LEVEL_DEBUG, fmt, arguments, false);
  va_end(arguments);
}

size_t CountingLogger::write(uint8_t ch)
{
  return isMuted() ? 0 : Serial.write(ch);
}

size_t CountingLogger::write(const uint8_t *buffer, size_t size)
{
  return isMuted() ? 0 : Serial.write(buffer, size);
}

CountingLogger logger;

void setup()
{
  Serial.begin(115200);
  logger.warnF(F("%d of %d checks failed"), 1, 3);
  logger.infoF(F("%u warnings so far"), logger.warnings);
}

void loop()
{
}
```

What the parts are for:

- **The `using` declarations.** A class that declares `info(const char *, ...)` hides the inherited `info(String)`. Without the declarations, `logger.info(String("text"))` does not compile on an object of the class. Through an `ILogger &` both forms are there either way. The same holds for `write()`: the two overrides hide `write("text")` and the forms for a number, and `using ILogger::write;` brings them back. Without it `logger.write("text")` on an object of the class writes one meaningless byte, with no more than a warning from the compiler.
- **The format attribute** makes the compiler check the conversions of a call on the class against its arguments. It stands behind `override`, with 2 and 3 as its numbers, because the object itself counts as the first argument. It is optional.
- **`bool _accepts(Level level) const`** (protected) tells whether a line of a level is to be logged: the logger is not muted and the level is not below its minimum level. The level methods and `write()` are the logger's own, so muting and the minimum level only work on them if they ask. A level method that calls `_format()`, as those of the example do, gets the check from it; one that formats by itself asks `_accepts()`, and `write()` asks `isMuted()`. `ILogger` asks by itself for what it does: the `F()` forms, the `String` forms and whatever reaches the logger through a `CompositeLogger`.
- **`virtual void _logFormatted(Level level, const char *message)`** (protected) receives a message that is formatted already: every line that `_format()` formats, those of the level methods of the example and every `F()` line, and every line a `CompositeLogger` forwards. A logger whose level methods call `_format()`, as the example does, or that overrides `_format()` and calls `ILogger::_format()` from it, must override `_logFormatted()`: `_format()` hands its message there, and without the override the message goes back to the level method, which formats it and hands it on again until the stack overflows and the sketch restarts or misbehaves. For a logger that formats in its level methods by itself the override is optional. Without it such a message goes to the level method as the argument of `"%s"` and is formatted a second time, into the logger's own buffer, which costs a second 255 bytes of stack.
- **`static const __FlashStringHelper *_levelPrefix(Level level)`** (protected) gives the prefix of a level as the loggers of the library write it, as `[INFO] `, held in flash. With its terminating zero a prefix is `LEVEL_PREFIX_SIZE` bytes, 8.
- **Flushing.** `flush()` is the virtual method of `Print`, which does nothing. A logger that holds text back overrides it to write what it holds, as [SDCardLogger](SDCardLogger.md#print-interface) does, and [SerialLogger](SerialLogger.md#print-interface) overrides it to wait until `Serial` has sent what was written to it; `CompositeLogger::flush()` calls it on every logger.
- **The destructor** of `ILogger` is virtual, so a logger can be deleted through an `ILogger *`.

`ILogger` has a protected constructor, `ILogger()`, which every logger is made through: it notes that the sketch has a logger, for `isSet()`. It has four more protected members, which the loggers of the library use: `_forwardFormatted()` hands a formatted message to another logger unless that one drops the level, `_dispatch()` hands one to the level method of this logger as the argument of `"%s"`, `_formatFlash()` formats an `F()` line, and `_format(level, fmt, args, inFlash)` is the formatter behind it and behind the level methods of the library's loggers and of the example. `_format()` takes the format from RAM, or from flash when `inFlash` is true, logs nothing for a `nullptr` format and does not format a line that `_accepts()` drops; it formats into a buffer of `LOG_MESSAGE_SIZE` bytes and hands the message to `_logFormatted()`. A logger of your own rarely needs the other three. Its level methods call `_format()`, with `false` for a format in RAM, as those of the example do, and its override of `_logFormatted()` keeps the line from recursing, as said above. [FormatLogger](#formatlogger) has these level methods, and makes the override compulsory.

`_format()` is virtual. The `F()` forms reach it through the logger object, so the formatter, `vsnprintf()` and `vsnprintf_P()` with about 1.4 KB of flash, is linked only into a sketch that makes a logger. A logger of your own can override it to format in its own way; the override then also takes over what `ILogger::_format()` checks, the `nullptr` format and `_accepts()`, or calls `ILogger::_format()` for them and then overrides `_logFormatted()` as well. A logger written for an earlier version that declares a `_format(Level, const char *, va_list, bool)` of its own did hide the one of `ILogger`; since 2.3.0 it overrides it, and also receives the lines of the `F()` forms, with their format in flash and `inFlash` true.

### FormatLogger

```cpp
void info(const char *fmt, ...) override;
void warn(const char *fmt, ...) override;
void err(const char *fmt, ...) override;
void debug(const char *fmt, ...) override;

void _logFormatted(Level level, const char *message) override = 0;
```

`FormatLogger` is declared in `ILogger.h` beside `ILogger` and derives from it; `SerialLogger`, `SDCardLogger` and `CompositeLogger` are built on it, and so is the logger that `LoggerScreen::asLogger()` hands out. Its four level methods format the line with `_format()` and hand the message to `_logFormatted()`: a line that the logger drops is not formatted, a `nullptr` format logs nothing, and a message is cut at 254 characters, as on the loggers of the library. It declares `_logFormatted()` pure virtual again, protected, so a logger built on it implements three methods: `_logFormatted()` and the two `write()` methods. A class that leaves out `_logFormatted()` cannot be created; the compiler refuses it, where with the default of `ILogger` every line would go back and forth between the level method and `_logFormatted()` until the stack overflows.

The `CountingLogger` above, built on `FormatLogger`:

```cpp
#include <ILogger.h>

// Writes every line to Serial and counts the warnings and errors
class CountingLogger : public FormatLogger
{
public:
  uint16_t warnings = 0;
  uint16_t errors = 0;

  size_t write(uint8_t ch) override
  {
    return isMuted() ? 0 : Serial.write(ch);
  }

  size_t write(const uint8_t *buffer, size_t size) override
  {
    return isMuted() ? 0 : Serial.write(buffer, size);
  }

  // The two methods above hide the other forms of write(); this brings them back
  using ILogger::write;

protected:
  // Take every line, formatted once: from the level methods, the F() and String forms and a CompositeLogger
  void _logFormatted(Level level, const char *message) override
  {
    if (!_accepts(level))
      return;

    if (level == LOGGER_LEVEL_WARN)
      warnings++;
    if (level == LOGGER_LEVEL_ERROR)
      errors++;

    Serial.print(_levelPrefix(level));
    Serial.println(message);
  }
};
```

What changes against the class on `ILogger`:

- **No level methods.** `FormatLogger` has the same four, with the format attribute, so the compiler checks a call on the class all the same.
- **No `using` declarations for the level methods.** The class declares none of them, so the `String` forms are not hidden. `using ILogger::write;` is still needed beside the two `write()` methods.
- **One copy of the level methods.** `FormatLogger` has no data members and no destructor of its own, so it adds nothing to the size of a logger object, and a sketch links its four level methods once, for all the loggers built on it.

## Notes

- **Where the text lives.** A string literal, `"Read failed"`, takes up SRAM from the start of the sketch to its end, whether its line is ever logged or not: the Mega copies every literal from flash to RAM at start-up. An `F("Read failed")` stays in flash and takes no SRAM. A `String` takes its text from the heap for as long as it exists.
- **Stack.** While a line is formatted it takes `LOG_MESSAGE_SIZE` bytes, 255, on the stack, on top of the frames of the calls. A line to a `SerialLogger`, with or without `F()`, comes to about 330 bytes. The deepest path of the library, an `F()` line through a `CompositeLogger` into a `LoggerScreen` and a `SerialLogger` on an ST7789 display, comes to about 670 bytes, most of it for drawing the line. Both figures are added up from the stack frames in the compiled code; they were not measured on a running board. The library logs that an allocation failed only while `ALLOC_FAILURE_LOG_STACK` (800) bytes, that deepest path and a margin, are free between the heap and the stack, as `canLogAllocFailure()` tells, which `utils.h` brings in through `BusText.h`: an allocation fails when the heap has nearly met the stack, and the frames of the line would otherwise run into the heap. The lines it skips are counted, and the next line that has room reports the count. A line that only follows from such a failure, the debug line of a file screen, and the warning of an error state and the info line of a notification that say "Out of memory", is skipped in the same case without being counted, as `hasAllocFailureLogStack()` tells: a count would leave an error line behind, which a logger that drops debug lines shows all the same. Do not log from an interrupt function.
- **Time.** A line is written before the call returns. On `Serial` at 115200 baud a character takes about 87 microseconds, and a line that does not fit the transmit buffer of the core waits for it. The classes of the library therefore never log inside a bus cycle, and a sketch should not log while it holds the bus of the Model I without memory refresh.
- **Size.** The `ILogger` part of a logger object is 5 bytes, as the compiler counts them: the vtable pointer, the write error of `Print` and the byte for muting and the minimum level. A sketch that makes no logger object pays for no log line: the lines behind `isSet()` and the helpers above leave the sketch with their text, and the formatter, which `_format()` reaches through the vtable, is not linked, nor are the `F()` forms and `_formatFlash()`, which `ILogger.cpp` defines each in a section of its own so that the link can drop them, or the guard of the lines about a failed allocation, which `utils.cpp` defines the same way. A sketch that makes one, whether or not it ever sets it, carries all of them.

## Example

```cpp
#include <Model1.h>
#include <SerialLogger.h>

SerialLogger logger;

// Works with every logger: the function only knows the interface
void reportUptime(ILogger &log)
{
  log.infoF(F("Up for %lu ms"), millis());
}

void setup()
{
  Serial.begin(115200);

  // The hardware classes log their refusals and warnings here
  Model1.setLogger(logger);
  Model1.begin();

  logger.setMinimumLevel(ILogger::LOGGER_LEVEL_INFO); // No debug lines
  reportUptime(logger);

  // Refused, because the bus was not taken: one error line from Model1
  Model1.readMemory(0x0000);

  // The logger as a Print: text without level and prefix
  logger.println(F("Done"));
}

void loop()
{
}
```

On the Serial Monitor:

```
[INFO] Up for 0 ms
[ERR ] Model1: readMemory(): bus is not mutable; call Model1.activateTestSignal() first
Done
```

## See Also

- [SerialLogger](SerialLogger.md) - logs to the serial port
- [SDCardLogger](SDCardLogger.md) - logs to a file on the SD card
- [CompositeLogger](CompositeLogger.md) - hands every line to several loggers
- [LoggerScreen](LoggerScreen.md) - shows the log on the display, through its adapter `asLogger()`
- [Model1](Model1.md#loggers) - where the hardware classes get their logger from
