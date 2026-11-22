# SimpleLoggerScreen Example

The least a `LoggerScreen` needs: create one, hand it to `M1Shield`, log.

## What You'll Learn

- How to create a `LoggerScreen` and make it the screen
- The four levels `info`, `warn`, `err` and `debug`, and how they look
- The `F()` forms, which keep the text of a message in flash

## What It Does

- Opens a logger screen titled "Simple Logger".
- Logs five lines from `setup()`: one at each level, then one more at `info`.
- Nothing else: the sketch has no second screen and logs nothing from `loop()`. The footer stays empty.

On a color display the warning is yellow, the error red and the debug line cyan, each behind a gray time. On a monochrome display the lines are told apart by the level in brackets.

## Controls

None. MENU would lead back if a back screen were set; this sketch sets none.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `SimpleLoggerScreen.ino`

## The Code

```cpp
LoggerScreen *logger = new (std::nothrow) LoggerScreen(F("Simple Logger"));
if (logger == nullptr)
{
    Serial.println(F("Not enough memory for the logger screen."));
    return;
}
```

The screen is shown first and logged to afterwards. A line that is logged while the screen is not shown is lost, unless the screen has a buffer:

```cpp
logger->infoF(F("Screen ready"));
logger->warnF(F("This is a warning"));
logger->errF(F("This is an error"));
logger->debugF(F("This is a debug line"));
```

## See Also

- [ComprehensiveLoggerScreen](../ComprehensiveLoggerScreen/README.md): the buffer that keeps lines for later
- [LoggerScreen examples](../README.md): how to pass a logger screen where an `ILogger` is wanted
- [LoggerScreen reference](../../../../docs/LoggerScreen.md)
