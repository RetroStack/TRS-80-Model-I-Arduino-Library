# LoggerScreen Examples

Two sketches for the `LoggerScreen` class: the four levels, and a buffer that keeps lines for later.

## What You'll Learn

- How to log at four levels to the display
- How to keep lines in a buffer and show them when the screen opens
- How to pass a logger screen where the library wants an `ILogger`

## What It Does

| Sketch | What it does |
| --- | --- |
| [SimpleLoggerScreen](SimpleLoggerScreen/README.md) | A logger screen and one line at each of the four levels. |
| [ComprehensiveLoggerScreen](ComprehensiveLoggerScreen/README.md) | A buffer of 15 lines that is filled before the screen is shown, printed when it opens, and then gets a new line every four seconds. |

`LoggerScreen` is a `ConsoleScreen` that formats log lines: `info()`, `warn()`, `err()` and `debug()`, each also in an `F()` form, print "HH:MM:SS [LEVEL] message" with the time since the screen was created. On a color display the time is gray and each level has its color: white, yellow, red and cyan. A small display (128 pixels or less in either dimension) shows no time unless the sketch asks for it, and one letter for the level.

A full page is cleared without waiting, so a log call never blocks. With `setLogBufferSize()` the screen keeps the last lines, also those logged before it is first shown, and prints the newest page of them when it opens. The buffer belongs to the screen: a logger screen created again starts empty.

`LoggerScreen` is not an `ILogger`. Where the library wants one, as in `M1Shield.setLogger()` or `Model1.setLogger()`, pass the adapter that `asLogger()` returns. The adapter outlives the screen and drops what it is given after the screen is gone:

```cpp
LoggerScreen *screen = new (std::nothrow) LoggerScreen(F("Log"));
if (screen != nullptr)
{
    ILogger *log = screen->asLogger();
    if (log != nullptr)
    {
        M1Shield.setLogger(*log);
    }
    M1Shield.setScreen(screen);
}
```

A sketch that makes a logger screen again each time it shows one keeps that pointer. Once the old screen is gone, `attachLogger(log)` on the new one hands the adapter over: it logs to the new screen without being registered again, and no other adapter stays on the heap.

## Controls

A `LoggerScreen` has one control, and only where a back screen was set with `setBackScreen()`: `[M] Back`. Neither sketch sets one, so their buttons do nothing.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays

## See Also

- [LoggerScreen reference](../../../docs/LoggerScreen.md)
- [ConsoleScreen examples](../ConsoleScreen/README.md): the class it is built on
- [Logger examples](../../Logger/README.md): logging to Serial and to the SD card
- [UI examples](../README.md)
