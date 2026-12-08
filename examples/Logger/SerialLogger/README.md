# SerialLogger Example

Logs to the Serial Monitor with a `SerialLogger`: lines of the sketch, an error that `Model1` logs and the state of the bus.

## What You'll Learn

- How to create a `SerialLogger` and give it to `Model1` with `setLogger()`
- How to log at a level, with the text in flash (`infoF()`, `warnF()`) or in SRAM (`info()`)
- That the library says through the logger why it refuses a call
- How `mute()` and `unmute()` drop and restore the output
- How to log the state of the bus with `Model1.logState()`

## What It Does

`setup()` starts Serial, calls `Model1.begin()`, sets the logger and logs one info line and one warning. `loop()` repeats every second:

1. It calls `Model1.writeMemory(0x3400, 128)`. The sketch never activates the TEST signal, so the library refuses the write and logs an error.
2. It mutes the logger, logs a line that is dropped, unmutes the logger and logs `I am back!`.
3. It calls `Model1.logState()`, which logs the state of the bus lines as info lines, each with up to 100 characters of it after the prefix `Model1: State: `.

```cpp
    // You can also mute output...
    logger.mute();

    // This will not be logged
    logger.infoF(F("Missing in action..."));

    // ...and unmute again
    logger.unmute();
```

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- Serial Monitor at 115200 baud.

The sketch never activates the TEST signal, so it does not take the bus, and no Model I has to be connected. The state lines then show what the open bus pins read.

## Sample Output

The first three lines appear once, the others every second. `...` stands for the rest of the state, which depends on what the bus pins read.

```
=== SerialLogger Example ===
[INFO] System is set up
[WARN] TEST* is not active: the writes in loop() will be refused
[ERR ] Model1: writeMemory(): bus is not mutable; call Model1.activateTestSignal() first
[INFO] I am back!
[INFO] Model1: State: Mut<F>, RfshEn<F>, ...
[INFO] Model1: State: ...
```

## See Also

- [SDCardLogger](../SDCardLogger/README.md): the same calls with a file on an SD card
- [CompositeLogger](../CompositeLogger/README.md): one line to several loggers
- [SerialLogger](../../../docs/SerialLogger.md) and [ILogger](../../../docs/ILogger.md): reference of the logger and its interface
- [Logger examples](../README.md)
