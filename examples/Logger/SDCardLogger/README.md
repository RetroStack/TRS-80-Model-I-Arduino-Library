# SDCardLogger Example

Logs to a file on the SD card, so that the log is still there after a reset or without a computer attached. The same lines go to the Serial Monitor through a `CompositeLogger`.

## What You'll Learn

- How to start an `SDCardLogger`, check the result of `begin()` and carry on without a card
- How to give a global logger its file name from flash, and name the file in a message with `getFilename()`
- How to log at the four levels: `debug`, `info`, `warn` and `err`
- How to print free text to a logger and what `flush()` is for
- How `mute()`, `unmute()` and `setMinimumLevel()` keep lines off the card
- What `setTimestampEnabled(true)` adds to the file
- When the card may be taken out, what happens then, and how to get the log going again

## What It Does

1. **Sets up the file**: switches timestamps on for the SD logger and raises its minimum level to info, so that debug lines stay off the card.
2. **Starts the SD logger**: `begin()` mounts the card and creates `DEMO.LOG`. The sketch says on Serial how that went and carries on either way.
3. **Combines two loggers**: a `CompositeLogger` hands every line to a `SerialLogger` and to the `SDCardLogger`.
4. **Logs at each level**: one line per level. The debug line reaches Serial only.
5. **Prints free text**: a printed line, and a piece of text that `flush()` writes before its line has ended.
6. **Mutes the SD logger**: one line that reaches Serial only, then one that reaches both again.
7. **Keeps logging**: a heartbeat line every 5 seconds.

```cpp
    sdLogger.setMinimumLevel(ILogger::LOGGER_LEVEL_INFO);

    startSDLog();

    logger.addLogger(&serialLogger);
    logger.addLogger(&sdLogger);
```

Every log line on the card is an open, a write and a close of the file. That is why the sketch logs a line every few seconds and not on every pass of `loop()`.

The display shows three lines of text: the name of the sketch, the log file and `[M] Mount the card`. The log itself is on Serial and on the card.

## Controls

| Control    | What it does                                                                                              |
| ---------- | --------------------------------------------------------------------------------------------------------- |
| `[M]` MENU | Calls `begin()` again, which mounts the card and reports the result on Serial. Use it after putting a card in. |

## Hardware Requirements

- Arduino Mega 2560. The library supports no other board.
- M1Shield with a display. Select its provider at the top of the sketch: uncomment exactly one and comment out the rest.
- An SD card formatted as FAT16 or FAT32 in the card slot of the shield ([SD Cards](../../../docs/Compatibility.md#sd-cards)).
- Serial Monitor at 115200 baud.

The SD library opens 8.3 file names only: up to 8 characters, a dot and up to 3 more, such as `DEMO.LOG`. With a name such as `session_log.txt`, `begin()` fails.

The sketch does not call `Model1`: nothing is read from or written to a Model I, and none has to be connected.

## Sample Output

`N` stands for a number of milliseconds and `HH:MM:SS` for the time since power-on or reset; both are those of your run.

On Serial:

```
=== SDCardLogger Example ===
SD log ready: lines go to DEMO.LOG.
[DBUG] Debug lines stay off the card
[INFO] Sketch started
[WARN] A warning with a number: 42
[ERR ] An error with an address: 0x3C00
Printed at N ms
No line end here
[INFO] The SD logger is muted: Serial only
[INFO] On the card again
[INFO] Heartbeat 1
[INFO] Heartbeat 2
```

In `DEMO.LOG`:

```
HH:MM:SS [----] Logging started
HH:MM:SS [INFO] Sketch started
HH:MM:SS [WARN] A warning with a number: 42
HH:MM:SS [ERR ] An error with an address: 0x3C00
Printed at N ms
No line end here
HH:MM:SS [INFO] On the card again
HH:MM:SS [INFO] Heartbeat 1
HH:MM:SS [INFO] Heartbeat 2
```

The file is appended to and never emptied, so a second run adds its lines below the first. What differs between the two outputs:

- **Timestamps**: only the SD logger has them switched on.
- **Session marker**: the `[----] Logging started` line comes with the timestamps. It is written once after each successful `begin()`, in front of the first thing that goes to the file.
- **Debug line**: the minimum level of the SD logger is info.
- **Muted line**: the SD logger was muted while it was logged.
- **Printed text**: it has no level, so it gets no prefix and no timestamp.

### Without a Card

If there is no card when the sketch starts, the logger and then the sketch say so on Serial:

```
[ERR ] SDCardLogger: begin(): cannot mount the SD card (no card)
SD log not available: lines go to Serial only.
Fix the card (see the error above), then press MENU to try again.
```

The first line is the logger's and names the reason. For a card it cannot use it ends in `(card error)` or `(no FAT volume)`, and when the card is mounted but the file cannot be created it is `[ERR ] SDCardLogger: begin(): cannot open DEMO.LOG for writing (8.3 names only, in a folder that exists)`. The two lines of the sketch are the same in every case.

The logger still takes every call and drops what it is given. Serial keeps getting all lines.

The card can be taken out while the sketch runs, but not at any moment. Take it out between two `Heartbeat` lines, a second or more after one has appeared and not when the next is due: the sketch leaves 5 seconds between them. Serial gets a line just before the SD logger opens the file for it, so a line that appears on Serial is being written at that moment. A card that is pulled during the write can lose the line, and its file system may need a repair on a computer.

When the card is out, the logger notices with the next line it tries to write. It reports that once on Serial, as `[ERR ] SDCardLogger: cannot open DEMO.LOG for writing (8.3 names only, in a folder that exists); no more lines are written until begin() succeeds` or `[ERR ] SDCardLogger: write to DEMO.LOG failed; no more lines are written until begin() succeeds`, and drops its lines from then on without touching the card. It does not look for the card again by itself. Put the card back and press MENU: `begin()` mounts it, and the lines that follow are written below a new `Logging started` line. Lines logged while the card was out are not in the file.

The write line comes from a full card as well: the logger never empties `DEMO.LOG`. On a card that is full, MENU may bring the logger back, and the next line then stops it again.

## See Also

- [SerialLogger](../SerialLogger/README.md): logging to the Serial Monitor only
- [CompositeLogger](../CompositeLogger/README.md): a `SerialLogger` and a `LoggerScreen` combined
- [SDCardLogger](../../../docs/SDCardLogger.md), [CompositeLogger](../../../docs/CompositeLogger.md) and [ILogger](../../../docs/ILogger.md): reference of the classes
- [Logger examples](../README.md)
