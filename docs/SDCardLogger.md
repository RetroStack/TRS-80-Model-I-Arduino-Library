# SDCardLogger

`SDCardLogger` is the logger for the SD card: an [ILogger](ILogger.md) that appends every log line to a file on the card in the shield's slot, so that the log survives a reset and can be read on another computer. Create one with the name of its file (`SDCardLogger logger("session.log");`), call `begin()` in `setup()`, check what it returns, and hand the logger to whatever is to log.

## Table of Contents

- [Constructor](#constructor)
- [Initialization](#initialization)
- [Logging Methods](#logging-methods)
- [Timestamps](#timestamps)
- [Muting and Minimum Level](#muting-and-minimum-level)
- [Print Interface](#print-interface)
- [When the Card Fails](#when-the-card-fails)
- [Output Format](#output-format)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
explicit SDCardLogger(const char *filename = "log.txt");
explicit SDCardLogger(String filename);
explicit SDCardLogger(const __FlashStringHelper *filename);
explicit SDCardLogger(decltype(nullptr));
```

Creates a logger that appends to `filename` on the SD card. The path is copied into the object, so the buffer or the `String` it came from may be reused or go away: `SDCardLogger logger(String("run") + number + ".log")`. The constructor touches no hardware, so a logger can be a global object; the samples on this page use the one named `logger`.

A name written as a string literal stays in SRAM for the whole run, beside the copy in the object. A name in flash does not: the logger copies it out of flash, without the heap. Inside a function, wrap it in `F()`:

```cpp
void dumpSession() {
  SDCardLogger dumpLog(F("dump.log")); // Lives while the function runs
  if (dumpLog.begin()) {
    dumpLog.infoF(F("Session dump"));
  }
}
```

`F()` cannot stand outside a function, so a global logger takes its name from an array in flash, cast to the flash string type:

```cpp
#include <SDCardLogger.h>

const char LOG_NAME[] PROGMEM = "session.log";
SDCardLogger logger((const __FlashStringHelper *)LOG_NAME);
```

The fourth form takes `nullptr`, which the C-string and the flash forms would both accept: `SDCardLogger logger(nullptr)` compiles and leaves the logger without a file, as a null pointer of either form does.

Two limits apply to the name, in every form:

- **31 characters.** That is the room the object has for the whole path, folders included. A longer path is not cut short, which would name another file: the logger has no file then and `begin()` fails. A null pointer does the same.
- **8.3 names.** The SD library opens only names of up to 8 characters, a dot and up to 3 more, for the file and for every folder in front of it: `session.log`, not `system_log.txt`. With another name `begin()` fails. A folder in the path has to exist; the logger does not create it.

```cpp
const char *getFilename() const;
```

`getFilename()` returns the path the logger keeps, the copy the constructor made, so that a sketch can name the file in a message without spelling it out again: `Serial.println(logger.getFilename());`. It is empty when the name given was missing or longer than 31 characters, and never `nullptr`.

## Initialization

```cpp
bool begin();
```

Mounts the card and opens the log file for writing once, which creates it when it is not there. A file that exists is kept and appended to. Returns `true` when the file can be written.

`begin()` returns `false`, and says why in one error line on `Serial` if the sketch has started that port, when

- the card cannot be mounted: `[ERR ] SDCardLogger: begin(): cannot mount the SD card (no card)`, with the reason as [`SDCard.getStatusText()`](SDCard.md#card-status) gives it,
- the name is missing or longer than 31 characters,
- the file cannot be opened, for example because its name is not an 8.3 name, a folder in its path does not exist or it names a folder: `[ERR ] SDCardLogger: begin(): cannot open system_log.txt for writing (8.3 names only, in a folder that exists)`. The SD library does not say which, so the line names the usual causes.

**Check the return value.** After a `begin()` that failed the logging methods still accept calls and drop every line, so a sketch with no card in the slot appears to run normally and logs nothing. [`isFailed()`](#when-the-card-fails) gives the same answer later on.

`begin()` mounts the card again on every call, through [`SDCard.remount()`](SDCard.md), whatever was mounted before. It can be called again at any time, and it is the way to start logging again after the card was pulled. With no card in the slot it takes about four seconds: two for the mount, which is the time-out of the SD library, and two more to find the reason for the error line. The four seconds follow from that time-out and were not timed on a board.

Finding the reason mounts a card that answers once more, and if that fails, once again after it empties the block the SD library keeps ([Card Swaps](SDCard.md#card-swaps)). When one of these mounts works, as it can for a card that is not ready at the first attempt after power-up, or for a good card put in after a blank one, the card is mounted and there is nothing to report: `begin()` goes on to the name and the file, and returns `true` when the file can be written.

`begin()` needs neither `M1Shield.begin()` nor `Model1.begin()` before it. Its error line needs `Serial`, and the logger writes it only while that port transmits, which is from `Serial.begin()` to `Serial.end()`. **Call `Serial.begin()` before `begin()`** to see why it failed. In a sketch that has not started the port, `begin()` returns `false` and says nothing: the return value, [`isFailed()`](#when-the-card-fails) and `getFailure()` are all there is.

The logger leaves a port that is off alone because writing to it can stop the sketch. The Arduino core keeps what is written to a `Serial` that was not started, 64 bytes at the most, and sends none of it; the call that brings one byte more does not return. The error line for an empty slot has 66 bytes. This is read from the code of the core, version 1.8.7, and was not tried on a board. [Troubleshooting](Troubleshooting.md#nothing-on-the-serial-monitor) says what it means for the rest of a sketch.

A logger whose `begin()` was never called writes only if something else has mounted the card; otherwise its first line fails as described under [When the Card Fails](#when-the-card-fails). A logger whose name is missing or longer than 31 characters writes nothing, mounted card or not, and says so once on `Serial` at its first log line or printed text.

## Logging Methods

`info()`, `warn()`, `err()` and `debug()` take a format string and its arguments, as in `void info(const char *fmt, ...)`. `SDCardLogger` has them from [FormatLogger](ILogger.md#formatlogger), the base it is built on. Each formats a message as `printf()` does and appends it to the file as one line: the prefix of its level, the message and a line ending (CR LF). A line feed inside the message that does not follow a carriage return is written as CR LF as well, as in the [Print path](#print-interface), so every line of the file ends the same way. The file is opened, written and closed for every line. The SD library writes the line to the card when the file is closed, and SD 1.3.0 reports nothing from that close: a card pulled at that moment loses the line, or keeps it without the new size of the file, and neither the call nor `isFailed()` says so; the next line finds the card gone. A line that is dropped, because the logger is muted or the level lies below the minimum level, is not formatted and does not touch the card.

The other forms come from [ILogger](ILogger.md#logging-methods) and write the same kind of line:

- `infoF()`, `warnF()`, `errF()` and `debugF()` take the format in flash, wrapped in `F()`. Prefer these: the format takes up no SRAM.
- `info(String)`, `warn(String)`, `err(String)` and `debug(String)` take the message itself, never a format.

```cpp
logger.infoF(F("Dump of %u bytes started"), 1024);
logger.errF(F("Failed to read ROM %c"), 'A');
```

[Which Argument Is a Format String](ILogger.md#which-argument-is-a-format-string) and [Conversions on the Mega](ILogger.md#conversions-on-the-mega) say what may go into a format: no text from outside the sketch, `%lu` for `millis()`, and no `%f`. A message is cut at 254 characters, see [Message Length](ILogger.md#message-length).

## Timestamps

```cpp
void setTimestampEnabled(bool enabled);
bool isTimestampEnabled() const;
```

`setTimestampEnabled(true)` puts the time since the board started in front of every log line, as `HH:MM:SS` and a space. It is the format of the [LoggerScreen](LoggerScreen.md#visual-output-format) timestamps: always 8 characters, the hours count on past 24 and start again at `00` after 99. The time is `millis()`, so it starts at zero with every power-on or reset.

Because the file is appended to and never emptied, the logger also writes one marker line per run, so that the runs can be told apart: the first time it writes to the file after `begin()` succeeded while timestamps are on, the line `HH:MM:SS [----] Logging started` goes in front. A later `begin()`, for instance after the card was put back, brings another marker.

Text written through the Print path gets no timestamp. With timestamps off, which is the default, the file gets neither timestamps nor markers.

## Muting and Minimum Level

`mute()`, `unmute()`, `isMuted()`, `setMinimumLevel()` and `getMinimumLevel()` come from [ILogger](ILogger.md#muting-and-minimum-level), which describes the levels and their order. The minimum level starts at `LOGGER_LEVEL_DEBUG`, where every line is written.

Every line costs an open and a close of the file. A minimum level of `LOGGER_LEVEL_WARN` keeps the debug and info lines of the library off the card:

```cpp
logger.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);
```

`mute()` drops the lines of every level and the text of the Print path, without touching the card.

## Print Interface

```cpp
size_t write(uint8_t ch) override;
size_t write(const uint8_t *buffer, size_t size) override;
void flush() override;
using ILogger::write;
```

An `SDCardLogger` is a `Print`: `logger.print()` and `logger.println()` put their text into the file as it is, without a level, a prefix or a timestamp, and the logger can be handed to anything that prints to a `Print &`, such as `rom.printROMContents(logger, 0)`.

`write()` has the forms it has on `Serial`: `logger.write("text")` takes the text, `logger.write(buffer, size)` takes a buffer of `char` as well, and `logger.write(65)` or `logger.write(0)` takes one byte. [ILogger](ILogger.md#print-interface) lists them.

Printed text is not written character by character. The logger holds it back, up to 64 characters, and writes what it holds with one open of the file

- when a line feed ends the line,
- when the 64 characters are full and more text comes,
- with the next log line, in front of it,
- on `flush()`.

So text that does not end in a line feed is not on the card yet: call `logger.flush()` before the card is pulled or the board is switched off. `flush()` writes nothing when nothing is held.

A line feed that does not follow a carriage return is written as CR LF. `write()` returns the number of characters that go to the file, which counts the added carriage returns, as [SerialLogger](SerialLogger.md#print-interface) does. It returns 0, and takes nothing, while the logger is muted and after the card has failed. When the card refuses a held line in the middle of a call, the call ends there: it returns the characters taken up to that point, and drops the rest of its text rather than keep it for the file after the next `begin()`. The minimum level does not apply to printed text.

## When the Card Fails

```cpp
bool isFailed() const;
SDCardLoggerFailure getFailure() const;
```

The first time the file cannot be opened or a write comes back short, the logger says so once on `Serial`:

```
[ERR ] SDCardLogger: cannot open session.log for writing (8.3 names only, in a folder that exists); no more lines are written until begin() succeeds
[ERR ] SDCardLogger: write to session.log failed; no more lines are written until begin() succeeds
```

A logger whose name is missing or longer than 31 characters, and whose `begin()` has not said so already, says this at its first log line or printed text:

```
[ERR ] SDCardLogger: the file name is missing or longer than 31 characters; no line is written
```

The first line names the causes the line of `begin()` names. After a `begin()` that opened the file, the cause is usually a card that was pulled. The second, `write to ... failed`, is a card that opened the file and did not take the line: a full card, as the logger never empties its file and dumps may share the card, a card pulled after the open, or one that no longer takes writes. A failure in the close of a line, which the SD library does not report, shows only with the next line.

From then on it drops every line and all printed text without touching the card. A card that is gone would otherwise hold up every line for as long as the SD library waits for it. The logger does not look for the card again by itself.

`isFailed()` tells whether the logger has stopped. It returns `true`

- after a `begin()` that returned `false`,
- from the first log line or printed text whose file did not open or whose write came back short,
- from the start for a logger whose name is missing or longer than 31 characters.

It returns `false` again after a `begin()` that returned `true`, and before the first `begin()` it is `false` for a logger with a name it keeps, when nothing has failed yet. The call reads one flag and does not touch the card, so a sketch can ask in every pass of `loop()`, to light an LED or to show a notice.

`getFailure()` tells why, with one of the values of `SDCardLoggerFailure`. `isFailed()` is `true` for every value but `SD_LOGGER_OK`, on every path.

| Value                | Means                                                                                                                                                                           |
| -------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `SD_LOGGER_OK`       | Nothing has failed: before the first `begin()` of a logger with a name it keeps, and after a `begin()` that returned `true`                                                     |
| `SD_LOGGER_NO_NAME`  | The name is missing or longer than 31 characters: from the start, and from a `begin()` that mounted the card                                                                    |
| `SD_LOGGER_NO_CARD`  | `begin()` could not mount the card: no card, a card that does not answer as one, or no FAT volume, as its error line on `Serial` says                                           |
| `SD_LOGGER_NO_OPEN`  | The file did not open for writing: in `begin()`, for a name that is not 8.3, a folder that does not exist or a folder, or for a line or printed text, after the card was pulled |
| `SD_LOGGER_NO_WRITE` | The card did not take all of a line or of printed text, as a full card does                                                                                                     |

`begin()` checks the card first, then the name and then the file, and sets the first that fails, so a logger without a name and without a card gets `SD_LOGGER_NO_CARD` from it. The call reads one byte and does not touch the card. A sketch can tell the user what to do, on a panel as well, also where the error line on `Serial` was not written:

```cpp
const __FlashStringHelper *logState()
{
    switch (logger.getFailure())
    {
    case SD_LOGGER_OK:      return F("Logging");
    case SD_LOGGER_NO_CARD: return F("Card not usable"); // No card, or one that cannot be mounted
    case SD_LOGGER_NO_NAME: return F("Bad file name");
    default:                return F("Log file failed");
    }
}
```

`SD_LOGGER_NO_CARD` stands for an empty slot as well as for a card in the slot that cannot be mounted, so the sample does not say "No card". For the reason itself call `SDCard.getStatusText(SDCard.getStatus())` once, when it is shown: [`getStatus()`](SDCard.md#card-status) asks the card again, which takes about two seconds with an empty slot, and it mounts a card that answers by then, which the logger still needs a `begin()` for.

Like the error line of `begin()`, the line on `Serial` is written only while `Serial` transmits. In a sketch that has not called `Serial.begin()` the logger stops without a word, see [Initialization](#initialization), and `isFailed()` and `getFailure()` are the way to know.

To recover, put the card back and call `begin()` again. It mounts the card, opens the file and, when that works, logging carries on in the same file. Lines that were logged in between are lost. With an empty slot `begin()` takes about four seconds, so call it when the user asks for it, not in every pass of `loop()`.

```cpp
if (logger.isFailed() && !logger.begin()) {
  Serial.println(F("Still no log file"));
}
```

## Output Format

Lines are appended one per call, with the prefixes [SerialLogger](SerialLogger.md#output-format) uses:

```
[INFO] Model1: dumpMemoryToSD(): 1024 bytes from 0x3C00 written to video.bin
[WARN] Model1: activateTestSignal(): TEST* is already active
[ERR ] Model1: readMemory(): bus is not mutable; call Model1.activateTestSignal() first
```

With `setTimestampEnabled(true)`, two runs in one file:

```
00:00:02 [----] Logging started
00:00:02 [INFO] Model1: dumpMemoryToSD(): 1024 bytes from 0x3C00 written to video.bin
00:14:51 [WARN] Model1: activateTestSignal(): TEST* is already active
00:00:01 [----] Logging started
00:00:01 [ERR ] Model1: readMemory(): bus is not mutable; call Model1.activateTestSignal() first
```

The file is plain text with CR LF line endings. Nothing limits its size, and the logger never empties or rotates it.

## Notes

- **Size.** An `SDCardLogger` object takes 106 bytes of SRAM, as the compiler counts them: 32 for the path, 64 for the printed text it holds back and 10 for the rest. It allocates nothing on the heap. The SD library needs memory of its own on top, a block buffer of 512 bytes among it.
- **Stack.** A line is formatted into a buffer of 255 bytes on the stack, and the open, write and close of the SD library run below that. Added up from the frames of the code compiled without link-time optimisation, a line takes roughly 650 to 700 bytes of stack below the call that logs it, about 90 more for a file in a folder; that has not been measured, and the [bench check](../extras/bench/README.md#the-stack-of-a-line-logged-through-an-sdcardlogger) owed by 2.5.0 measures it. The viewers and the file browser keep 512 bytes of the heap free beside a page or a listing (`HEAP_HEADROOM_BYTES` in `utils.cpp`), and avr-libc's `malloc()` keeps 128 more below the stack, so 640 bytes stay for what runs below the call that allocated it. A line logged to the card from deeper than that call, as a viewer that follows a file can, may need more.
- **Time.** A line is an open, a write and a close of the file. How long that takes depends on the card and has not been measured for this library; it is far more than a line on `Serial`. Do not log to the card from code that is timed, and not while the bus of the Model I is held without memory refresh.
- **Dumps to the same card.** `Model1.dumpMemoryToSD()` and the ROM dumps mount the card again before they write. The logger keeps no file open between two lines, so it carries on afterwards.
- **One logger per file.** Two loggers with the same file name both append to it; their lines come in the order of the calls.
- **Serial and the card.** To see the log while it is recorded, register a [SerialLogger](SerialLogger.md) and this logger with a [CompositeLogger](CompositeLogger.md).

## Example

```cpp
#include <Model1.h>
#include <SDCardLogger.h>

SDCardLogger logger("session.log");

void setup() {
  Serial.begin(115200); // begin() reports a failure here

  if (!logger.begin()) {
    Serial.println(F("No log file. The sketch runs on without a log."));
  }

  logger.setTimestampEnabled(true);
  logger.setMinimumLevel(ILogger::LOGGER_LEVEL_INFO); // No debug lines on the card

  // Model1 and the hardware classes that use it log to the card
  Model1.setLogger(logger);
  Model1.begin();

  logger.infoF(F("Library version %d.%d.%d"), Model1.getVersionMajor(), Model1.getVersionMinor(), Model1.getVersionRevision());

  // Printed text: held back until its line ends
  logger.print(F("Up for "));
  logger.print(millis());
  logger.println(F(" ms"));
}

void loop() {
}
```

## See Also

- [ILogger](ILogger.md) - the interface: levels, the three forms of a call, format strings, muting
- [SerialLogger](SerialLogger.md) - the same lines on the serial port
- [CompositeLogger](CompositeLogger.md) - one logger that hands every line to several
- [SDCard](SDCard.md) - how the card is mounted, and why a mount fails
- [LoggerScreen](LoggerScreen.md) - the log on the display
