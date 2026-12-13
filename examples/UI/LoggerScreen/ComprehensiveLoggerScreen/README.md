# ComprehensiveLoggerScreen Example

A `LoggerScreen` with a buffer: lines that were logged before the screen was shown appear when it opens.

## What You'll Learn

- How to give a logger screen a buffer with `setLogBufferSize()`
- That a buffered line keeps the time at which it was logged
- How to switch color coding with `setColorCodingEnabled()`, and what the default of `setTimestampEnabled()` is
- How to log formatted values with the `F()` forms

## What It Does

1. Creates the logger screen "Logger with Buffer" with a buffer of 15 lines, color coding and text size 1. Timestamps keep their default: shown, except on a small display, where they would leave too little room for the message.
2. Logs ten lines before the screen is shown. One of them is the measured free memory. The lines about a configuration and a network describe things the sketch does not have and end in "(demo)".
3. Waits two seconds and makes the logger the screen. The ten lines are printed with the times at which they were logged, or as many of the newest as fit one page.
4. Logs a new line every four seconds, in a cycle of six messages over the four levels: among them the free memory and the uptime, measured, and a temperature warning and a sensor error, made up and marked "(demo)". After 30 lines it logs "Session complete - restarting message cycle" and counts from the start again.

The buffer holds the 15 newest lines, where it found the memory for 15, as the `Log buffer:` line says; Serial shows how many it holds after every new line, says `with buffer replay` when the screen opens only where the buffer kept a line, and ends its start-up with the size the screen has. The screen prints the buffer when it opens, the newest lines that fit one page, and again on `replayLogBuffer()`, which this sketch does not call. It opens the screen once: the buffer belongs to the screen and goes with it when another screen takes over.

## Controls

None. MENU would lead back if a back screen were set; this sketch sets none, and the footer stays empty.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveLoggerScreen.ino`
- Serial Monitor at 115200 baud for the state of the buffer

## The Code

The buffer and the options are set before anything is logged:

```cpp
// Configure rotational buffer for 15 log entries
logger->setLogBufferSize(15);
Serial.print(F("Log buffer: ")); // The size the screen has: 0 if it found no memory for 15
Serial.print(logger->getLogBufferSize());
Serial.println(F(" entries"));

// Configure logger options. Timestamps keep their default: shown, except
// on a small display, where they would leave a message 8 of 21 columns.
logger->setColorCodingEnabled(true); // Use color coding
logger->setTextSize(1);              // Small text for more lines
```

The format string is held in flash and takes arguments as `printf()` does:

```cpp
logger->infoF(F("Free memory: %d bytes"), freeMemory()); // Measured, not made up
```

The sketch keeps the pointer to its screen in a global. That is safe only because it never shows another screen: `M1Shield` deletes a screen when the next one takes over.

## See Also

- [SimpleLoggerScreen](../SimpleLoggerScreen/README.md): the four levels without a buffer
- [LoggerScreen examples](../README.md): how to pass a logger screen where an `ILogger` is wanted
- [LoggerScreen reference](../../../../docs/LoggerScreen.md)
