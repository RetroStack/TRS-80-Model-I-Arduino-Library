# SerialLogger

`SerialLogger` is the logger for the serial port: an [ILogger](ILogger.md) that writes every log line to `Serial`, one line per call, with its level in front. It needs no set-up of its own. Create one (`SerialLogger logger;`), call `Serial.begin(115200)` in `setup()` and hand the logger to whatever is to log, for example with `Model1.setLogger(logger)`.

## Table of Contents

- [Constructor](#constructor)
- [Logging Methods](#logging-methods)
- [Timestamps](#timestamps)
- [Muting and Minimum Level](#muting-and-minimum-level)
- [Print Interface](#print-interface)
- [Output Format](#output-format)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

The class declares no constructor and takes no arguments: `SerialLogger logger;`. It has no `begin()` either. A new logger is not muted, logs every level and writes no timestamps. It can be a global object, and the samples on this page use the one named `logger`.

The logger writes to `Serial`, the USB port of the Mega, and to no other port. It does not start it: call `Serial.begin(115200)` before the first line is logged.

Before `Serial.begin()`, and after `Serial.end()`, the Arduino core keeps what is written to the port, 64 bytes at the most, and a write that brings one byte more waits for room without end. So while `Serial` does not transmit, the logger writes a line only when all of it fits in the room the core has left, and drops the line whole when it does not; printed text goes in as far as there is room, and the rest is dropped (see [Print Interface](#print-interface)). A short line logged before `Serial.begin()` is kept, as before, and goes out with the first text written once the port is started. [Nothing on the Serial Monitor](Troubleshooting.md#nothing-on-the-serial-monitor) has more. That the core waits without end is read from its code, version 1.8.7, and was not tried on a board.

## Logging Methods

`info()`, `warn()`, `err()` and `debug()` take a format string and its arguments, as in `void info(const char *fmt, ...)`. `SerialLogger` has them from [FormatLogger](ILogger.md#formatlogger), the base it is built on. Each formats a message as `printf()` does and writes it to `Serial` as one line: the prefix of its level, the message and a line ending (CR LF). A line feed inside the message that does not follow a carriage return is written as CR LF as well, as in the [Print path](#print-interface), so a message of several lines shows correctly on a terminal that needs both. A line that is dropped, because the logger is muted or the level lies below the minimum level, is not formatted and writes nothing.

The other forms come from [ILogger](ILogger.md#logging-methods) and write the same kind of line:

- `infoF()`, `warnF()`, `errF()` and `debugF()` take the format in flash, wrapped in `F()`. Prefer these: the format takes up no SRAM.
- `info(String)`, `warn(String)`, `err(String)` and `debug(String)` take the message itself, never a format.

```cpp
uint16_t address = 0x3C00;
String name = "DUMP.BIN";

logger.infoF(F("Reading %u bytes from 0x%04X"), 1024, address);
logger.warn("Format text of this line is kept in SRAM");
logger.err(name + " not found");
```

[Which Argument Is a Format String](ILogger.md#which-argument-is-a-format-string) and [Conversions on the Mega](ILogger.md#conversions-on-the-mega) say what may go into a format: no text from outside the sketch, `%lu` for `millis()`, and no `%f`. A message is cut at 254 characters, see [Message Length](ILogger.md#message-length).

## Timestamps

```cpp
void setTimestampEnabled(bool enabled);
bool isTimestampEnabled() const;
```

`setTimestampEnabled(true)` puts the time since the board started in front of every log line, as `HH:MM:SS` and a space. It is the format of the [LoggerScreen](LoggerScreen.md#visual-output-format) timestamps: always 8 characters, the hours count on past 24 and start again at `00` after 99. The time is `millis()`, so it counts from power-on or reset. Timestamps are off by default. Text written through the Print path gets no timestamp.

## Muting and Minimum Level

`mute()`, `unmute()`, `isMuted()`, `setMinimumLevel()` and `getMinimumLevel()` come from [ILogger](ILogger.md#muting-and-minimum-level), which describes the levels and their order. The minimum level starts at `LOGGER_LEVEL_DEBUG`, where every line is written.

```cpp
logger.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN); // The debug and info lines of the library stay off the port
logger.infoF(F("Not written"));
logger.warnF(F("Written"));

logger.mute();                                      // Nothing at all, printed text included
logger.errF(F("Not written"));
logger.println(F("Not written"));
logger.unmute();
```

## Print Interface

```cpp
size_t write(uint8_t ch) override;
size_t write(const uint8_t *buffer, size_t size) override;
void flush() override;
using ILogger::write;
```

A `SerialLogger` is a `Print`: `logger.print()` and `logger.println()` write their text to `Serial` as it is, without a level, a prefix or a timestamp, and the logger can be handed to anything that prints to a `Print &`, such as `Model1.printMemoryContents(logger, 0x3C00, 64)`.

`write()` has the forms it has on `Serial`: `logger.write("text")` writes the text, `logger.write(buffer, size)` takes a buffer of `char` as well, and `logger.write(65)` or `logger.write(0)` writes one byte. [ILogger](ILogger.md#print-interface) lists them.

A line feed that does not follow a carriage return is written as CR LF, so text that ends its lines with `\n` alone shows correctly on a terminal that needs both. Both methods return the number of characters written, which counts the added carriage returns, and 0 while the logger is muted. The minimum level does not apply to printed text.

While `Serial` does not transmit, a character for which the core has no room left is dropped and not counted, and so is a line feed that would fit but its carriage return would not: `write()` then returns 0 where the write to `Serial` would wait without end. While `Serial` transmits, every character is written as before, after a wait for room in a full buffer.

`flush()` waits until `Serial` has sent everything that was written to it, as `Serial.flush()` does. When a log call returns, its line is in the transmit buffer of the Arduino core and not yet on the wire: at 115200 baud the 64 bytes of a full buffer take about 6 ms to leave. Call `flush()` before the board is reset, or before a step that may not return, so that the last lines reach the monitor. [`CompositeLogger::flush()`](CompositeLogger.md#print-interface) calls it for a registered `SerialLogger`. Muting changes nothing about it: what the port holds was written before.

While `Serial` does not transmit, before `Serial.begin()` and after `Serial.end()`, `flush()` returns at once and leaves the port alone. `Serial.flush()` returns at once only on a port that was never written to; once bytes wait in a port that is off, it waits for them to be sent, without end. That is read from the code of the core, version 1.8.7, and was not tried on a board.

## Output Format

Each log line starts with the prefix of its level, which is seven characters wide at every level so that the messages line up:

```
[DBUG] Model1: dumpMemoryToSD(): 1024 bytes from 0x3C00 to video.bin
[INFO] Model1: dumpMemoryToSD(): 1024 bytes from 0x3C00 written to video.bin
[WARN] Model1: activateTestSignal(): TEST* is already active
[ERR ] Model1: readMemory(): bus is not mutable; call Model1.activateTestSignal() first
```

With `setTimestampEnabled(true)`:

```
00:00:02 [DBUG] Model1: dumpMemoryToSD(): 1024 bytes from 0x3C00 to video.bin
00:00:02 [INFO] Model1: dumpMemoryToSD(): 1024 bytes from 0x3C00 written to video.bin
00:01:17 [WARN] Model1: activateTestSignal(): TEST* is already active
00:02:40 [ERR ] Model1: readMemory(): bus is not mutable; call Model1.activateTestSignal() first
```

The messages are lines the library logs. It starts each of its messages with the name of the class that logs it, or with `utils` for a helper function that is no member of a class, as in `utils: canLogAllocFailure(): lines about a failed allocation skipped for want of memory: 2`.

## Notes

- **Size.** A `SerialLogger` object takes 7 bytes of SRAM, as the compiler counts them. It allocates nothing on the heap.
- **Stack.** A line is formatted into a buffer of 255 bytes on the stack. With the frames of the calls a line comes to about 330 bytes; the figure is added up from the stack frames in the compiled code and was not measured on a running board.
- **Time.** A line is written before the call returns. At 115200 baud a character takes about 87 microseconds, so a line of 70 characters holds the sketch up for about 6 ms once the transmit buffer of the core is full. Do not log while the bus of the Model I is held without memory refresh; see [DRAM Refresh While the TEST Signal Is Active](Model1.md#dram-refresh-while-the-test-signal-is-active).
- **A dropped line is cheap.** It is not formatted. Its arguments are still evaluated, so keep work out of the argument list: `logger.debugF(F("%lu"), slowFunction())` calls the function whatever the minimum level is. Behind `if (ILogger::accepts(&logger, ILogger::LOGGER_LEVEL_DEBUG))` it is called only when the line is logged ([ILogger](ILogger.md#a-logger-that-may-be-null)).
- **Several loggers.** Two `SerialLogger` objects write to the same port, each with its own muting, minimum level and timestamp setting.

## Example

```cpp
#include <Model1.h>
#include <SerialLogger.h>

SerialLogger logger;

void setup()
{
    Serial.begin(115200);

    logger.setTimestampEnabled(true);

    // Model1 and the hardware classes that use it log to this logger
    Model1.setLogger(logger);
    // Runs at reset: switch the Arduino on, then the Model I, and press reset once the Model I runs (PinMapping.md#power-order)
    Model1.begin();

    logger.infoF(F("Library version %d.%d.%d"), Model1.getVersionMajor(), Model1.getVersionMinor(), Model1.getVersionRevision());

    // Take the bus, read, release it again at once; when it is refused, the logger says why
    if (!Model1.activateTestSignal())
    {
        return;
    }
    uint8_t first = Model1.readMemory(0x0000);
    Model1.deactivateTestSignal();

    logger.infoF(F("First byte of ROM A: 0x%02X after %lu ms"), first, millis());
}

void loop()
{
}
```

`activateTestSignal()` logs warnings of its own in this sketch: `begin()` selected no refresh timer, and the Model I may be switched off.

## See Also

- [ILogger](ILogger.md) - the interface: levels, the three forms of a call, format strings, muting
- [SDCardLogger](SDCardLogger.md) - the same lines in a file on the SD card
- [CompositeLogger](CompositeLogger.md) - one logger that hands every line to several
- [LoggerScreen](LoggerScreen.md) - the log on the display
- [Model1](Model1.md#loggers) - what the hardware classes log
