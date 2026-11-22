# LoggerScreen

The `LoggerScreen` is a visual logging destination that extends `ConsoleScreen` with logging functionality compatible with the `ILogger` interface. It provides real-time, on-screen logging with formatted output, color coding, timestamps, and an optional rotational buffer for preserving log history - perfect for debugging and monitoring applications on the M1Shield display.

## Table of Contents

- [Features](#features)
- [Usage](#usage)
  - [Basic Logger Screen](#basic-logger-screen)
  - [Rotational Buffer Usage](#rotational-buffer-usage)
  - [Integration with CompositeLogger](#integration-with-compositelogger)
  - [Paging](#paging)
  - [Configuration Options](#configuration-options)
- [API Reference](#api-reference)
  - [Constructor](#constructor)
  - [Configuration Methods](#configuration-methods)
    - [setTimestampEnabled](#void-settimestampenabledbool-enabled)
    - [isTimestampEnabled](#bool-istimestampenabled-const)
    - [setColorCodingEnabled](#void-setcolorcodingenabledbool-enabled)
    - [isColorCodingEnabled](#bool-iscolorcodingenabled-const)
    - [setTextSize](#void-settextsizeuint8_t-size)
    - [resetTimestamp](#void-resettimestamp)
  - [Buffer Management](#buffer-management)
    - [setLogBufferSize](#void-setlogbuffersizeuint16_t-size)
    - [getLogBufferSize](#uint16_t-getlogbuffersize-const)
    - [clearLogBuffer](#void-clearlogbuffer)
    - [getLogBufferCount](#uint16_t-getlogbuffercount-const)
  - [ILogger Compatibility](#ilogger-compatibility)
    - [asLogger](#ilogger-aslogger)
  - [Logging Interface](#logging-interface)
    - [info](#void-infoconst-char-fmt-)
    - [warn](#void-warnconst-char-fmt-)
    - [err](#void-errconst-char-fmt-)
    - [debug](#void-debugconst-char-fmt-)
  - [Inherited from ConsoleScreen](#inherited-from-consolescreen)
- [Visual Output Format](#visual-output-format)
- [Use Cases](#use-cases)
- [Performance Considerations](#performance-considerations)
- [Integration with M1Shield](#integration-with-m1shield)
- [Thread Safety](#thread-safety)

## Features

- **Visual Logging**: Display log messages directly on the M1Shield screen
- **Rotational Buffer**: Optional circular buffer to preserve log history when screen is inactive
- **Automatic Replay**: Buffered entries are automatically replayed when screen opens
- **ILogger Compatibility**: Works with CompositeLogger through adapter pattern
- **Color-Coded Levels**: Different colors for INFO (white), WARN (yellow), ERR (red), and DEBUG (cyan), with gray timestamps
- **Timestamps**: Optional relative timestamps showing elapsed time as `HH:MM:SS`
- **Hanging Indent**: The rows a long line wraps onto start under its message
- **Auto-Scrolling**: Automatic screen clearing when full for continuous logging
- **Print Interface**: Inherited from ConsoleScreen for direct text output
- **Real-Time Feedback**: Immediate visual feedback for debugging and monitoring

## Usage

### Basic Logger Screen

```cpp
#include <LoggerScreen.h>
#include <M1Shield.h>

LoggerScreen* logScreen = new LoggerScreen("System Monitor");

void setup() {
    M1Shield.begin(displayProvider);
    M1Shield.setScreen(logScreen);

    // Log some messages
    logScreen->info("System starting up...");
    logScreen->warn("Configuration using defaults");
    logScreen->err("Sensor not detected");
}

void loop() {
    // Your application code here
    logScreen->info("Loop iteration %d", loopCount++);
    delay(1000);
}
```

### Rotational Buffer Usage

The rotational buffer allows you to preserve log history even when the screen is inactive, perfect for capturing system startup logs or background activity.

```cpp
#include <LoggerScreen.h>

LoggerScreen* logger = new LoggerScreen("Buffered Logger");

void setup() {
    M1Shield.begin(displayProvider);

    // Configure buffer for 20 log entries
    logger->setLogBufferSize(20);

    // Pre-fill buffer with historical logs (before activating screen)
    logger->info("System initialization started");
    logger->debug("Loading configuration from EEPROM");
    logger->warn("Default configuration loaded");
    logger->info("Network interface initializing");
    logger->err("WiFi connection failed, retrying...");
    logger->info("Connected to WiFi successfully");
    logger->info("System ready for operation");

    // Later, when user opens logger screen...
    // All buffered entries will be replayed in chronological order
    M1Shield.setScreen(logger);

    // Buffer status
    Serial.print("Buffer has ");
    Serial.print(logger->getLogBufferCount());
    Serial.print("/");
    Serial.print(logger->getLogBufferSize());
    Serial.println(" entries");
}

void loop() {
    // Continue logging - entries go to both buffer and display
    logger->info("Runtime status: %d", millis());
    delay(5000);
}

// Buffer management
void clearHistory() {
    logger->clearLogBuffer();  // Clear all buffered entries
}

void disableBuffer() {
    logger->setLogBufferSize(0);  // Disable buffering
}
```

**Key Buffer Features:**

- **Circular Buffer**: Oldest entries are overwritten when buffer is full
- **Persistent Logging**: Entries are captured even when screen is inactive
- **Automatic Replay**: All buffered entries shown when screen opens
- **Logged Time**: A replayed entry shows the time it was logged at, not the time of the replay
- **Current Settings**: Replayed entries are drawn with the timestamp and color settings of the moment they are replayed
- **Configurable Size**: Buffer size is configurable (0 = disabled); see [setLogBufferSize](#void-setlogbuffersizeuint16_t-size) for what it costs

### Integration with CompositeLogger

```cpp
#include <CompositeLogger.h>
#include <SerialLogger.h>
#include <LoggerScreen.h>
#include <utils.h> // freeMemory()

SerialLogger serialLogger;
LoggerScreen* screenLogger = new LoggerScreen("Debug Log");
CompositeLogger multiLogger;

void setup() {
    Serial.begin(115200);
    M1Shield.begin(displayProvider);

    // Set up multi-destination logging
    multiLogger.addLogger(&serialLogger);           // Log to Serial
    multiLogger.addLogger(screenLogger->asLogger()); // Log to screen (use asLogger())

    M1Shield.setScreen(screenLogger);

    // Now logs appear in both Serial Monitor and on screen
    multiLogger.info("Multi-destination logging active");
    multiLogger.warn("System memory: %d bytes free", freeMemory());
}
```

**Lifetime of the adapter:** `M1Shield` deletes a `LoggerScreen` when another screen replaces it, but the adapter returned by `asLogger()` is never deleted. Whatever still holds the pointer (a `CompositeLogger`, `M1Shield.setLogger()`, `Model1.setLogger()`, another screen) can go on calling it: once its screen is gone the adapter takes every call and does nothing. The price is that the adapter's few bytes of heap stay allocated for every `LoggerScreen` that handed one out, so a sketch that creates logger screens over and over should not call `asLogger()` on each of them. `removeLogger()` on the `CompositeLogger` saves it the wasted call.

### Paging

A `LoggerScreen` starts in `PAGING_AUTO_CLEAR`: a full page is cleared at once and logging continues at the top, so a log call never waits. This differs from `ConsoleScreen`, whose default `PAGING_WAIT_BOTH` holds the caller until the page is turned. A sketch that wants each page to stay can still choose a waiting mode; every caller that logs to the screen, including `Model1` or a `CompositeLogger`, is then held while a full page waits:

```cpp
logger->setPagingMode(PAGING_WAIT_TIMEOUT); // Each full page stays for the timeout; log calls wait
logger->setPagingTimeout(2000);
```

The replay of buffered entries when the screen opens never waits, whatever the mode: a page that fills is cleared and the replay runs on to the last entry.

### Configuration Options

```cpp
LoggerScreen* logger = new LoggerScreen("Custom Logger");

// Configure display options
logger->setTimestampEnabled(false);      // Disable timestamps
logger->setColorCodingEnabled(false);    // Use monochrome output
logger->setTextSize(2);                  // Larger text
logger->setConsoleBackground(M1Shield.convertColor(0x0010));    // Dark blue background

// Reset timestamp counter
logger->resetTimestamp();
```

Log lines are drawn on the console background. With color coding on, the timestamp is gray and the rest of the line takes the color of its level; with it off, all of the line is in the text color set with `setTextColor()`. Text the sketch prints itself keeps the colors set with `setTextColor()`.

## API Reference

### Constructor

```cpp
LoggerScreen(const char* title = "Logger")
LoggerScreen(String title)
LoggerScreen(const __FlashStringHelper* title)
```

Creates a new logger screen with the specified title, given as a C-string, as an Arduino `String` or as a FlashString: `new LoggerScreen(F("System Monitor"))`.

### Configuration Methods

#### `void setTimestampEnabled(bool enabled)`

#### `bool isTimestampEnabled() const`

Control whether timestamps are displayed in log messages.

Without a call to `setTimestampEnabled()` the size of the display decides: timestamps are shown, except on a small display (128 pixels or less in either direction), where they would leave the message 8 of the 21 columns. That default is worked out whenever a line is drawn, so it also holds for lines that were logged before the screen was opened. A call to `setTimestampEnabled()` settles it either way, on every display. `isTimestampEnabled()` returns what a line drawn now would get; before the display is known, that is the answer for a small one.

The setting applies when a line is drawn, not when it is logged: buffered lines are replayed with or without their timestamps as it is set at that time.

#### `void setColorCodingEnabled(bool enabled)`

#### `bool isColorCodingEnabled() const`

Control whether log lines are colored. Switched on (the default), the timestamp is gray and level and message are in the color of the level. Switched off, the whole line is in the text color set with `setTextColor()`. Like the timestamps, this applies when a line is drawn, replayed lines included.

#### `void setTextSize(uint8_t size)`

Set the text size, as `ConsoleScreen::setTextSize()` does; a small display always shows size 1. `LoggerScreen` has its own method because it lays out the rows of a wrapped log line for that size. Call it on the `LoggerScreen` itself: a call through a `ConsoleScreen` pointer or reference reaches the console alone, and log lines are then wrapped for the size set before.

#### `void resetTimestamp()`

Reset the timestamp reference point to the current time. Lines logged from then on count from `00:00:00`; lines already in the buffer keep the time they were logged at.

### Buffer Management

#### `void setLogBufferSize(uint16_t size)`

Configure the size of the rotational log buffer. Set to 0 to disable buffering.

**Parameters:**

- `size` - Number of log entries to buffer (0 = disabled)

**Example:**

```cpp
logger->setLogBufferSize(50);  // Buffer 50 entries
logger->setLogBufferSize(0);   // Disable buffering
```

**Memory:** the buffer lives on the heap, in the same 8 KB of SRAM as everything else. Setting it up takes 7 bytes for each entry, whether used or not (plus 2 bytes for the block). Each line it holds takes the length of its message plus 3 bytes: the message is kept as it was logged, without timestamp and level, with its terminating zero and 2 bytes of heap bookkeeping. A message can have up to 254 characters. A buffer of 20 entries that holds messages of 40 characters takes about 1 KB; `setLogBufferSize(50)` takes about 2.5 KB with such messages. A line for which there is no memory left is not buffered. Calling `setLogBufferSize()` again drops what the buffer holds.

#### `uint16_t getLogBufferSize() const`

Get the current buffer size.

**Returns:** Current buffer size (0 if disabled)

#### `void clearLogBuffer()`

Clear all entries from the log buffer.

**Example:**

```cpp
logger->clearLogBuffer();  // Remove all buffered entries
```

#### `uint16_t getLogBufferCount() const`

Get the number of log entries currently stored in the buffer.

**Returns:** Number of entries in buffer (0 to buffer size)

**Example:**

```cpp
uint16_t used = logger->getLogBufferCount();
uint16_t total = logger->getLogBufferSize();
Serial.print("Buffer: ");
Serial.print(used);
Serial.print("/");
Serial.print(total);
Serial.println(" entries");
```

### ILogger Compatibility

#### `ILogger* asLogger()`

Get an ILogger adapter for this LoggerScreen. The adapter is created by the first call; every later call returns the same one. It returns `nullptr` when there is no memory for it. The adapter outlives the screen and does nothing once the screen is gone (see [Integration with CompositeLogger](#integration-with-compositelogger)). Use this method to add the LoggerScreen to a CompositeLogger:

```cpp
LoggerScreen* screen = new LoggerScreen("Debug");
CompositeLogger composite;
composite.addLogger(screen->asLogger());  // Use asLogger()
```

The adapter is an `ILogger`, so it has `mute()`, `unmute()`, `isMuted()`, `setMinimumLevel()` and `getMinimumLevel()` (see [ILogger](ILogger.md#muting-and-minimum-level)):

```cpp
ILogger* screenSink = screen->asLogger();
screenSink->setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);  // The screen shows warnings and errors
screenSink->mute();                                       // The screen shows nothing more
screenSink->unmute();
```

They apply to what is logged through the adapter, directly or as one of the loggers of a `CompositeLogger`. A line the adapter drops is neither drawn nor put into the buffer of the screen. The logging methods of the `LoggerScreen` itself (`screen->info(...)`) are not affected.

### Logging Interface

#### `void info(const char *fmt, ...)`

#### `void warn(const char *fmt, ...)`

#### `void err(const char *fmt, ...)`

#### `void debug(const char *fmt, ...)`

Standard logging methods with printf-style formatting. Messages are displayed with appropriate formatting and colors.

**Note:** The adapter returned by `asLogger()` also supports String and F() macro overloads through the ILogger interface:

```cpp
ILogger* adapter = screen->asLogger();
adapter->info("Temperature: %dC", temp);           // printf-style
adapter->warn(String("Status: ") + statusText);    // String support
adapter->err(F("System error"));                   // F() macro support
adapter->debug(F("Debug: state=%s"), currentState); // Debug with format
```

### Inherited from ConsoleScreen

The LoggerScreen inherits all ConsoleScreen functionality:

```cpp
// Print interface methods
size_t write(uint8_t ch)
size_t print(...)
size_t println(...)

// Console control
void cls()
void refresh()
void setTextColor(uint16_t foreground, uint16_t background = 0)
void setConsoleBackground(uint16_t color)
void setTextSize(uint8_t size)
void setTabSize(uint8_t size)
```

## Visual Output Format

A log line is the time, the level and the message:

```
HH:MM:SS [LEVEL] message
```

### With Timestamps (Default)

```
00:12:34 [INFO] System initialized
00:12:35 [WARN] Low memory: 512 bytes
00:12:36 [ERR ] Sensor timeout on pin 7
00:12:37 [DBUG] Variable x=42, state=READY
```

The time is the time since the screen was created or since `resetTimestamp()`, as hours, minutes and seconds. It always has 8 characters, so the levels stand in one column from the first line on. The hours do not stop at 24: a day and an hour after the start the time reads `25:00:00`. They run to `99:59:59` and then start again at `00:00:00`.

### Without Timestamps

```
[INFO] System initialized
[WARN] Low memory: 512 bytes
[ERR ] Sensor timeout on pin 7
[DBUG] Variable x=42, state=READY
```

### Small Displays

A display of 128 pixels has 21 columns. The level is cut to its first letter there, and timestamps are off unless the sketch switches them on:

```
[I] System ready
[W] Low memory
```

With `setTimestampEnabled(true)`:

```
00:12:34 [I] System i
  nitialized
```

### Wrapped Lines

A message that is longer than its row continues in the rows below. Those rows start under the message, so that a wrapped line cannot be taken for a new one. A row ends at the last column, not between words. On a display of 320 pixels, which has 53 columns:

```
00:12:38 [WARN] Cassette remote was still active when
                 the test started
```

Where that would leave the message less than half of a row (a small display with timestamps, or a large text size), the rows are indented by 2 columns instead. A line feed in a message continues the same way. A message that holds a tab is wrapped by the console, from the left edge.

### Color Coding

- **INFO**: White text - normal system information
- **WARN**: Yellow text - warnings and non-critical issues
- **ERR**: Red text - errors and critical problems
- **DEBUG**: Cyan text - debug information and detailed tracing
- **Timestamps**: Gray text for easy distinction

With `setColorCodingEnabled(false)` all of it, the timestamp included, is in the text color of the console. On a monochrome display every color is drawn lit.

## Use Cases

### System Diagnostics

```cpp
LoggerScreen* diagLogger = new LoggerScreen("Diagnostics");

void runDiagnostics() {
    diagLogger->info("Starting system diagnostics...");

    if (testMemory()) {
        diagLogger->info("Memory test: PASSED");
    } else {
        diagLogger->err("Memory test: FAILED");
    }

    if (testSensors()) {
        diagLogger->info("Sensor test: PASSED");
    } else {
        diagLogger->warn("Sensor test: Some sensors offline");
    }

    diagLogger->info("Diagnostics complete");
}
```

### Real-Time Monitoring

```cpp
#include <utils.h> // freeMemory()

LoggerScreen* monitor = new LoggerScreen("System Monitor");

void loop() {
    int memFree = freeMemory();
    int tempC = readTemperature();

    if (memFree < 512) {
        monitor->warn("Low memory: %d bytes free", memFree);
    }

    if (tempC > 75) {
        monitor->err("High temperature: %dC", tempC);
    } else {
        monitor->info("Status OK - Temp: %dC, Mem: %d", tempC, memFree);
    }

    delay(5000);
}
```

### Debug Output

```cpp
LoggerScreen* debugLog = new LoggerScreen("Debug Output");

void debugFunction() {
    debugLog->info("Entering function: %s", __FUNCTION__);

    for (int i = 0; i < sensorCount; i++) {
        int value = readSensor(i);
        if (value < 0) {
            debugLog->err("Sensor %d read error: %d", i, value);
        } else {
            debugLog->info("Sensor %d: %d", i, value);
        }
    }

    debugLog->info("Function complete");
}
```

### Development vs Production Logging

```cpp
CompositeLogger logger;
SerialLogger serialLogger;

void setupLogging() {
    // Always log to serial for development
    logger.addLogger(&serialLogger);

    #ifdef DEBUG_BUILD
    // In debug builds, also show on screen
    LoggerScreen* screenLogger = new LoggerScreen("Debug Log");
    logger.addLogger(screenLogger->asLogger());  // Use asLogger()
    M1Shield.setScreen(screenLogger);
    #endif

    logger.info("Logging system configured");
}
```

## Performance Considerations

- **Memory Usage**: Uses one string buffer for formatting (255 bytes on the stack for a message) and none for the rest of the line; the optional buffer of past lines is on the heap (see [setLogBufferSize](#void-setlogbuffersizeuint16_t-size))
- **Display Updates**: A log line goes to the console in pieces of up to 32 characters, and each piece updates the display: once for a short line, and once more when timestamps and color coding are both on, because the gray timestamp is written by itself
- **Scrolling**: Automatic screen clearing when full provides consistent performance

## Integration with M1Shield

The LoggerScreen works seamlessly with the M1Shield framework:

- **Navigation**: The menu button goes to the screen set with [`setBackScreen()`](ContentScreen.md#back-navigation); the footer then shows `[M] Back`. Without a back screen it does nothing and the footer is empty
- **Display Providers**: Compatible with all DisplayProvider types
- **Screen Management**: Full lifecycle management by M1Shield
- **Input Handling**: Inherits standard screen input handling

## Thread Safety

LoggerScreen is not inherently thread-safe. In multi-threaded environments, external synchronization is required when multiple threads log to the same LoggerScreen instance.
