# Logger Examples

Three sketches for the loggers of the library: `SerialLogger`, `SDCardLogger` and `CompositeLogger`.

## What You'll Learn

- The four levels of a logger and the prefix each puts in front of a line
- How to give a logger to `Model1`, so that the library says why it refuses a call
- How to keep lines back with `mute()`, `unmute()` and `setMinimumLevel()`
- How to send one line to several loggers at once

## What It Does

| Sketch                                       | What it does                                                                                                           |
| -------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------- |
| [SerialLogger](SerialLogger/README.md)       | Logs to the Serial Monitor: lines of its own, the error `Model1` logs for a refused write and the state of the bus.    |
| [SDCardLogger](SDCardLogger/README.md)       | Logs to a file on the SD card and to Serial at once, with timestamps in the file, and carries on without a card.       |
| [CompositeLogger](CompositeLogger/README.md) | Sends every line of a simulated device monitor to the Serial Monitor and to a `LoggerScreen` on the display.           |

The sketches that use a `LoggerScreen` on its own are with the UI examples: [SimpleLoggerScreen](../UI/LoggerScreen/SimpleLoggerScreen/README.md) and [ComprehensiveLoggerScreen](../UI/LoggerScreen/ComprehensiveLoggerScreen/README.md).

The levels, from the least to the most severe:

| Level | Calls                 | Prefix on Serial and on the card |
| ----- | --------------------- | -------------------------------- |
| Debug | `debug()`, `debugF()` | `[DBUG]`                         |
| Info  | `info()`, `infoF()`   | `[INFO]`                         |
| Warn  | `warn()`, `warnF()`   | `[WARN]`                         |
| Error | `err()`, `errF()`     | `[ERR ]`                         |

The calls that end in `F` take their format string with `F()`, which keeps it in flash.

## Hardware Requirements

- Arduino Mega 2560. The library supports no other board.
- Serial Monitor at 115200 baud. All three sketches use this rate.
- SDCardLogger and CompositeLogger: the M1Shield with its display. SDCardLogger also takes an SD card, formatted as FAT16 or FAT32 ([SD Cards](../../docs/Compatibility.md#sd-cards)), and names its file in 8.3 form.

None of the sketches takes the bus of a Model I, and none has to be connected.

## See Also

- [ILogger](../../docs/ILogger.md): the interface all loggers share
- [SerialLogger](../../docs/SerialLogger.md), [SDCardLogger](../../docs/SDCardLogger.md), [CompositeLogger](../../docs/CompositeLogger.md) and [LoggerScreen](../../docs/LoggerScreen.md): reference of the classes
- [LoggerScreen examples](../UI/LoggerScreen/README.md)
- [Troubleshooting](../../docs/Troubleshooting.md): what to check when something does not work
- [All examples](../README.md)
