# SDCardLogger Example

This example logs to a file on the SD card, so that the log is still there after a reset or without a computer attached. The same lines go to the Serial Monitor through a `CompositeLogger`.

## What You'll Learn

- How to start an `SDCardLogger`, check the result of `begin()` and carry on without a card
- The four levels: `debug`, `info`, `warn` and `err`
- How to print free text to a logger and what `flush()` is for
- How `mute()`, `unmute()` and `setMinimumLevel()` keep lines off the card
- What `setTimestampEnabled(true)` adds to the file
- How to send one line to the card and to Serial with a `CompositeLogger`
- What happens when the card is taken out, and how to get the log going again

## What It Does

1. **Starts the SD logger**: `begin()` mounts the card and creates `DEMO.LOG`. If that fails, the sketch says so on Serial and carries on.
2. **Sets up the file**: Timestamps are switched on for the file, and its minimum level is raised to `info`, so that debug lines stay off the card.
3. **Combines two loggers**: A `CompositeLogger` hands every line to a `SerialLogger` and to the `SDCardLogger`.
4. **Logs at each level**: One line per level. The debug line reaches Serial only.
5. **Prints free text**: A printed line, and a piece of text that `flush()` writes before its line has ended.
6. **Mutes the SD logger**: One line that reaches Serial only, then one that reaches both again.
7. **Keeps logging**: A heartbeat line every 5 seconds.

Nothing is read from or written to a Model 1. The sketch runs on the shield alone.

## Hardware Requirements

- Arduino Mega 2560
- M1Shield with a compatible display (select your display provider at the top of the sketch)
- An SD card formatted as FAT16 or FAT32 in the card slot of the shield
- Serial Monitor at 115200 baud

The display shows three lines of text that name the sketch, the log file and the MENU button. The log itself is on Serial and on the card.

## File Names

The SD library opens 8.3 names only: up to 8 characters, a dot and up to 3 more, such as `DEMO.LOG` or `RUN1.TXT`. With a longer name, such as `session_log.txt`, `begin()` returns `false`. The logger copies the name it is given, and the path may be up to 31 characters long.

## Controls

- **MENU**: Calls `begin()` again, which mounts the card and reports the result on Serial. Use it after putting a card in.

## Sample Output

### Serial Monitor

```
=== SDCardLogger Example ===
SD log ready: lines go to DEMO.LOG
[DBUG] Debug lines stay off the card
[INFO] Sketch started
[WARN] A warning with a number: 42
[ERR ] An error with an address: 0x3C00
Printed at 812 ms
No line end here
[INFO] The SD logger is muted: Serial only
[INFO] On the card again
[INFO] Heartbeat 1
[INFO] Heartbeat 2
```

### DEMO.LOG

```
00:00:00 [----] Logging started
00:00:00 [INFO] Sketch started
00:00:00 [WARN] A warning with a number: 42
00:00:00 [ERR ] An error with an address: 0x3C00
Printed at 812 ms
No line end here
00:00:00 [INFO] On the card again
00:00:05 [INFO] Heartbeat 1
00:00:10 [INFO] Heartbeat 2
```

The times and the number of milliseconds are those of your run. The file is appended to and never emptied, so a second run adds its lines below the first. Each run starts with a `Logging started` line, and its times start at zero again.

What differs between the two outputs:

- **Timestamps**: Only the SD logger has them switched on. A timestamp is the time since power-on or reset as `HH:MM:SS`.
- **Session marker**: The `[----] Logging started` line comes with the timestamps. It is written once after each successful `begin()`, in front of the first thing that goes to the file.
- **Debug line**: The minimum level of the SD logger is `info`.
- **Muted line**: The SD logger was muted while it was logged.
- **Printed text**: It has no level, so it gets no prefix and no timestamp, and the minimum level does not apply to it. A muted logger drops it.

## Without a Card

If there is no card when the sketch starts, `begin()` returns `false` and Serial shows:

```
SD log not available: lines go to Serial only.
Insert a card and press MENU to try again.
```

The logger still takes every call and drops what it is given, so the rest of the sketch does not change. Serial keeps getting all lines.

If the card is taken out while the sketch runs, the logger notices with the next line it tries to write. It reports that once on Serial, as `SDCardLogger: cannot open DEMO.LOG` or `SDCardLogger: cannot write DEMO.LOG`, and drops its lines from then on without touching the card.

The logger does not look for the card again by itself. Put the card back and press MENU: `begin()` mounts it, and the lines that follow are written again, below a new `Logging started` line. Lines logged while the card was out are not in the file.

A `begin()` without a card holds the sketch up for as long as the SD library waits for a card to answer, which is about two seconds.

## What It Costs

- **SRAM**: An `SDCardLogger` object takes 106 bytes: 64 for the line buffer that holds printed text until its line ends, 32 for its copy of the file name and 10 for its state. While a line is formatted, 255 bytes more are in use on the stack. The SD library adds static data of its own to any sketch that uses the card.
- **Time**: Every log line is an open, a write and a close of the file. That is why the sketch logs a line every few seconds and not on every pass of `loop()`, and why debug lines are kept off the card.

## Related Examples and Pages

- **SerialLogger**: Logging to the Serial Monitor only
- **CompositeLogger**: A `SerialLogger` and a `LoggerScreen` combined
- [SDCardLogger](../../../docs/SDCardLogger.md), [CompositeLogger](../../../docs/CompositeLogger.md) and [ILogger](../../../docs/ILogger.md) reference pages
