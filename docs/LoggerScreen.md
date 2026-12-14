# LoggerScreen

`LoggerScreen` is a [ConsoleScreen](ConsoleScreen.md) that shows a log on the display: each line with the time, the level and the message, colored by level. It can keep the last lines in a buffer, also those logged before it is shown, and show the newest page of them when it opens. It is a screen and not an [ILogger](ILogger.md): it has the logging methods of one, and `asLogger()` hands out an `ILogger` for the places that take one, such as `M1Shield.setLogger()` and a [CompositeLogger](CompositeLogger.md). A sketch creates it with `new (std::nothrow)` and hands it to `M1Shield.setScreen()`; lines logged before that are only kept if the buffer is switched on.

## Table of Contents

- [Constructor](#constructor)
- [Logging Methods](#logging-methods)
- [ILogger Compatibility](#ilogger-compatibility)
- [Configuration](#configuration)
  - [Timestamps](#timestamps)
  - [Color Coding](#color-coding)
  - [Text Size](#text-size)
  - [Paging](#paging)
- [Log Buffer](#log-buffer)
- [Visual Output Format](#visual-output-format)
  - [Lines](#lines)
  - [Small Displays](#small-displays)
  - [Wrapped Lines](#wrapped-lines)
  - [Colors](#colors)
- [Inherited from ConsoleScreen](#inherited-from-consolescreen)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
LoggerScreen();
explicit LoggerScreen(const char *title);
explicit LoggerScreen(String title);
explicit LoggerScreen(const __FlashStringHelper *title);
explicit LoggerScreen(decltype(nullptr));
~LoggerScreen() override;
```

Creates a logger screen with a title, given as a C-string, as an Arduino `String` or as a text from flash. Without an argument the title is "Logger". `nullptr` gives no title, as a null C string does; the `decltype(nullptr)` form keeps that call from being ambiguous. A `String` without text, as one that found no memory, gives no title either and logs an error, as `setTitle()` does, to the logger the screen took from `M1Shield`: `LoggerScreen[Unknown]: LoggerScreen(): a String argument has no text, as when it found no memory`. The screen starts with white text of size 1 on black, color coding on, no buffer, and the paging mode `PAGING_AUTO_CLEAR`. The time of its lines counts from this moment.

The destructor frees the buffer. It does not delete the adapter of [`asLogger()`](#ilogger-compatibility): it detaches it, and keeps it for [`attachLogger()`](#ilogger-compatibility) of a later screen while no other adapter waits.

```cpp
LoggerScreen *logScreen = nullptr; // Not an owner: M1Shield owns the screen

void showLog() {
    logScreen = new (std::nothrow) LoggerScreen(F("System Log"));

    // setScreen() refuses a nullptr; the pointer is only used after that test
    if (logScreen != nullptr && M1Shield.setScreen(logScreen)) {
        logScreen->infoF(F("Log opened"));
    }
}
```

`M1Shield` deletes the screen when another one takes over. A pointer the sketch keeps, like `logScreen` here, is good for as long as the logger screen is the current screen and must not be used afterwards. Create the screen inside a function: a `new` in the initializer of a global pointer runs before `setup()`.

## Logging Methods

```cpp
void info(const char *fmt, ...);
void warn(const char *fmt, ...);
void err(const char *fmt, ...);
void debug(const char *fmt, ...);

void info(String message);
void warn(String message);
void err(String message);
void debug(String message);

void infoF(const __FlashStringHelper *fmt, ...);
void warnF(const __FlashStringHelper *fmt, ...);
void errF(const __FlashStringHelper *fmt, ...);
void debugF(const __FlashStringHelper *fmt, ...);
```

Log one line at a level, in the three forms the loggers of the library have:

- **Format string**: `fmt` is a `printf()` format, and the arguments behind it fill its conversions. The compiler checks them against the format. A `nullptr` logs nothing.
- **`String`**: the message itself, never a format. A `%` in it is shown as it is. A `String` that could not be allocated is a line with an empty message.
- **Format string from flash**: like the first form, with the format kept in flash: `infoF(F("Read %u bytes"), count)`. A `nullptr` logs nothing.

[ILogger](ILogger.md#conversions-on-the-mega) lists the conversions that work on the Mega. A message is formatted into 255 bytes, so it has at most 254 characters; the rest is cut off.

What happens to a line:

- On an open screen it is drawn at once, in the [format](#visual-output-format) below, on every display.
- With a [buffer](#log-buffer) it is kept as well, whether or not the screen is open.
- On a screen that is not open and has no buffer, it is lost.

```cpp
void logForms(LoggerScreen &log, uint16_t address, const String &name) {
    log.info("Reading 0x%04X", address);      // Format string
    log.warn(String("No file ") + name);      // String: a % in the name is safe
    log.errF(F("Checksum 0x%04X is wrong"), address); // Format string from flash
    log.debugF(F("Done"));
}
```

## ILogger Compatibility

```cpp
ILogger *asLogger();
bool attachLogger(ILogger *adapter);
```

`LoggerScreen` does not derive from `ILogger`, so it cannot be passed where an `ILogger &` or an `ILogger *` is expected. `asLogger()` returns an adapter that is one and that logs to this screen.

- The adapter is created by the first call. Every later call returns the same one.
- It returns `nullptr` when there is no memory for the adapter. Test for that before you dereference it. `CompositeLogger::addLogger()` refuses a `nullptr` by itself.
- **The adapter outlives the screen.** It is never deleted. When the screen is destroyed, which `M1Shield` does as soon as another screen takes over, the adapter is detached: it takes every call from then on and does nothing, until `attachLogger()` hands it to another logger screen. Whatever still holds the pointer, `M1Shield`, `Model1`, a `CompositeLogger` or another screen, can go on logging to it safely.
- The price is that the few bytes of the adapter stay on the heap for every `LoggerScreen` that handed one out. A sketch that creates logger screens again and again keeps the pointer of the first adapter and hands it to each new screen with `attachLogger()`, below, rather than call `asLogger()` on each of them.

```cpp
SerialLogger serialLogger;
CompositeLogger logger;
ILogger *screenLogger = nullptr; // The adapter; it stays valid when its screen is gone

void showSharedLog() {
    LoggerScreen *screen = new (std::nothrow) LoggerScreen(F("Log"));
    if (screen == nullptr) {
        return;
    }

    screenLogger = screen->asLogger();
    logger.addLogger(serialLogger);
    logger.addLogger(screenLogger); // A nullptr is refused
    M1Shield.setLogger(logger);

    M1Shield.setScreen(screen);
    logger.infoF(F("On Serial and on the display"));
}

void leaveSharedLog(Screen *next) {
    // Not needed for safety: a detached adapter does nothing. It saves the composite the call
    logger.removeLogger(screenLogger);
    M1Shield.setScreen(next);
}
```

`attachLogger()` hands the adapter of a logger screen that is gone to a new one. The library keeps one detached adapter for this: that of the first logger screen destroyed while none waits. A new screen without an adapter takes it over, and from then on everything that holds the pointer logs to the new screen. `asLogger()` returns it, and nothing is allocated or registered again. The adapter keeps its `mute()` and its minimum level as they were set.

- It returns `true` when it takes the adapter that waits, and for the adapter this screen has already.
- It returns `false` for `nullptr`, for any other logger, for the adapter of a screen that still exists, and on a screen that has an adapter of its own, from `asLogger()` or an earlier `attachLogger()`. Call it before `asLogger()`.
- Each refusal but that of `nullptr` logs an error that says what to do, `LoggerScreen[Log]: attachLogger(): that is not the adapter that waits; call it once setScreen() has deleted its screen`, or, on a screen with an adapter of its own, `LoggerScreen[Log]: attachLogger(): this screen has its own adapter; call it before asLogger()`. `nullptr` is what `asLogger()` returns without memory, which it has logged.
- The adapter waits only once its screen is destroyed, which `M1Shield` does when another screen takes over. A sketch that goes from a logger screen to a menu and back finds it waiting; one that puts a logger screen in place of another calls `attachLogger()` once `setScreen()` has deleted the old one.
- **One adapter waits at a time.** An adapter detached while another one waits is not kept for reuse: it stays on the heap and does nothing. A sketch that hands its one adapter to every new logger screen, and calls `asLogger()` on no other, always finds it waiting.

```cpp
ILogger *keptLogger = nullptr; // The one adapter, registered once and kept across screens

// Called from a menu, so the logger screen shown before is gone
void showLogAgain() {
    LoggerScreen *screen = new (std::nothrow) LoggerScreen(F("Log"));
    if (screen == nullptr) {
        return;
    }

    if (keptLogger == nullptr) {
        keptLogger = screen->asLogger(); // The first screen makes the adapter
        logger.addLogger(keptLogger);    // The composite of the sample above
    } else if (!screen->attachLogger(keptLogger)) { // Every later one takes it over
        delete screen; // Refused, as when the screen before is still there: the error says why
        return;
    }
    M1Shield.setScreen(screen);
}
```

The adapter is an `ILogger`, so it has all of its forms and its `mute()`, `unmute()` and `setMinimumLevel()` (see [Muting and Minimum Level](ILogger.md#muting-and-minimum-level)):

```cpp
void quietScreen(LoggerScreen &screen) {
    ILogger *adapter = screen.asLogger();
    if (adapter != nullptr) {
        adapter->setMinimumLevel(ILogger::LOGGER_LEVEL_WARN); // Only warnings and errors reach the screen
    }
}
```

These apply to what is logged through the adapter, directly or as one of the loggers of a `CompositeLogger`. A line the adapter drops is neither drawn nor put into the buffer. The logging methods of the screen itself, `screen.info(...)`, are not affected. Text printed through the adapter with `print()` goes to the console as it is, without time and level, unless the adapter is muted. It is shown only while the screen is open: it is never put into the buffer, and on a screen that is not open it is lost, as [`write()`](ConsoleScreen.md#print-interface) of the console says.

`LoggerScreen` also declares `enum LogLevel` with `LEVEL_INFO`, `LEVEL_WARN`, `LEVEL_ERROR` and `LEVEL_DEBUG`. It is kept for compatibility: none of its methods takes or returns it, and the levels the adapter works with are those of [ILogger](ILogger.md#log-levels). Its numbers differ from those of `ILogger::Level`, which counts from `LOGGER_LEVEL_DEBUG`, so do not cast one to the other.

## Configuration

### Timestamps

```cpp
void setTimestampEnabled(bool enabled);
bool isTimestampEnabled() const;
void resetTimestamp();
```

- Without a call to `setTimestampEnabled()` the size of the primary display decides, for every display: timestamps are shown, except where the primary display is [small](#small-displays), where they would leave the message 8 of the 21 columns of a 128 x 64 display, or 13 of the 26 of a 160 x 128 one. A call settles it either way, on every display.
- `isTimestampEnabled()` returns what a line logged now would get, which the primary display decides. Before `M1Shield` has a display, that is the answer for a small one.
- `resetTimestamp()` makes the time count from now. Lines that are in the buffer keep the time they were logged at.

The setting applies when a line is drawn, not when it is logged: lines from the buffer are shown with or without their time as it is set when they are replayed. On a screen that is open already, [`replayLogBuffer()`](#log-buffer) draws them again with the new setting.

### Color Coding

```cpp
void setColorCodingEnabled(bool enabled);
bool isColorCodingEnabled() const;
```

With color coding, which is on by default, the time is gray and the rest of a line has the [color of its level](#colors). Without it the whole line is in the text color set with `setTextColor()`. Like the timestamps, this applies when a line is drawn.

### Text Size

The text size is set with [`ConsoleScreen::setTextSize()`](ConsoleScreen.md#colors-and-text), which `LoggerScreen` inherits; a console whose primary display is small shows size 1 on every display. The rows of a wrapped line are laid out for the size that is set when the line is drawn.

### Paging

A `LoggerScreen` starts in `PAGING_AUTO_CLEAR`, unlike a `ConsoleScreen`: a full page stays until the next line arrives, which clears it and is written at the top. **A log call never waits.**

A sketch can choose a [paging mode](ConsoleScreen.md#paging-modes) that waits. Every caller that logs to the screen, `Model1` or a `CompositeLogger` included, is then held while a full page waits to be turned:

```cpp
void keepPages(LoggerScreen &log) {
    log.setPagingMode(PAGING_WAIT_TIMEOUT); // A full page stays for the timeout, and log calls wait for it
    log.setPagingTimeout(2000);
}
```

## Log Buffer

```cpp
void setLogBufferSize(uint16_t size);
uint16_t getLogBufferSize() const;
void clearLogBuffer();
uint16_t getLogBufferCount() const;
void replayLogBuffer();
```

The buffer keeps the last lines that were logged, so that a logger screen can show what happened before it was opened. It is off by default.

- `setLogBufferSize()` sets how many lines the buffer keeps and drops what it holds. 0 switches it off. When the heap has no room for it and 512 bytes more, which stay free for the stack, the buffer stays off; `getLogBufferSize()` tells, and an error is logged while `ALLOC_FAILURE_LOG_STACK` (800) bytes are free between the heap and the stack (see [ILogger](ILogger.md#notes)).
- `getLogBufferSize()` returns the size, and `getLogBufferCount()` how many lines are in the buffer at this moment.
- `clearLogBuffer()` drops the lines and keeps the size.
- `replayLogBuffer()` draws the lines again on a screen that is open: it clears the page and replays the newest lines that fit it, as `open()` does, with the timestamp, color and text size settings as they are now. Call it after `refresh()`, which leaves the console empty, or after a change of those settings. It does nothing on a screen that is not open and with an empty buffer, and keeps no line twice. Call it outside of drawing, not from a render target or a display provider.

How it works:

- Every line is put into the buffer when it is logged, whether or not the screen is open, except while the buffer is replayed. A full buffer drops its oldest line. Text printed with `print()` is not a line and is not kept, see [ILogger Compatibility](#ilogger-compatibility).
- When the screen is opened, the newest lines that fit one page are replayed, from the oldest of them to the newest, so that no page is drawn only to be cleared. A line that wraps onto several rows counts with all of them; the newest line is replayed even where it alone takes more than the page. The replay does not wait at a full page, whatever the paging mode: a page that fills is cleared by the line that follows. Afterwards a page waits as it did before the replay, also in a subclass that switched waiting off with `_setPagingBlocking(false)`.
- A replayed line shows the time it was logged at, and is drawn with the timestamp, color and text size settings of the replay.
- A line logged to the screen while the replay draws, for example by a render target or a display provider whose `display()` logs through `asLogger()`, is drawn but not kept: kept, it could free the line being drawn and shift the lines that are still to come.
- **The buffer belongs to the screen.** It is replayed when the screen opens, which happens once: `M1Shield` deletes the screen, and the buffer with it, when another screen takes over. A logger screen created later starts with an empty buffer. While the screen is open, `replayLogBuffer()` replays it again.
- A line is kept as its message, without time and level. A line for which there is no memory is not kept, and neither is one whose block would end within 512 bytes of the stack: the drawing of that line, or a deeper call, would overwrite it there. A line that takes the place a line given up has left low in the heap is kept, however near the stack the top of the heap is. A full buffer has dropped its oldest line by then, to make room, and holds one line fewer; `getLogBufferCount()` says so.

**Memory:** the buffer is on the heap, in the same 8 KB of SRAM as everything else. Setting it up takes 7 bytes for each line, used or not. Each line it holds takes the length of its message plus one byte, and the heap's own bookkeeping for the block. A buffer of 20 lines with messages of 40 characters takes about 1 KB. The 7 bytes are counted from the members of an entry in the code. The buffer is set up only where 512 bytes more are free beside it, and each line is kept only where 512 bytes lie between its block and the stack: the room that drawing a line and logging the next one take, as the page of a [text viewer](TextFileViewer.md#memory) keeps it.

```cpp
void showBufferedLog() {
    LoggerScreen *log = new (std::nothrow) LoggerScreen(F("Startup"));
    if (log == nullptr) {
        return;
    }

    log->setLogBufferSize(10);

    // Not open yet: these lines go to the buffer only
    log->infoF(F("Checking the bus"));
    log->warnF(F("TEST* was active already"));

    // open() replays them
    M1Shield.setScreen(log);
}
```

## Visual Output Format

### Lines

A log line is the time, the level and the message:

```
00:12:34 [INFO] System initialized
00:12:35 [WARN] Low memory: 512 bytes
00:12:36 [ERR ] Sensor timeout on pin 7
00:12:37 [DBUG] Variable x=42, state=READY
```

The time is the time since the screen was created, or since `resetTimestamp()`, as hours, minutes and seconds. It always has 8 characters, so the levels stand in one column from the first line on. The hours do not stop at 24: a day and an hour after the start the time reads `25:00:00`. They run to `99:59:59` and then start again at `00:00:00`.

Without timestamps a line starts with the level:

```
[INFO] System initialized
[WARN] Low memory: 512 bytes
```

### Small Displays

On a small primary display, one with a side of 128 pixels or less, the level is cut to its first letter, and timestamps are off unless the sketch switches them on. The primary display decides this for every display: a small display beside a larger primary shows the lines as the primary lays them out, with its timestamps, level names and text size, and as much of each row as fits it. At text size 1, which a small primary display always gives, a 128 x 64 display has 21 columns and a 160 x 128 one 26:

```
[I] System ready
[W] Low memory
```

With `setTimestampEnabled(true)` the time and the level take 13 columns, which leaves the message 8 on a 128 x 64 display, as here, and 13 on a 160 x 128 one:

```
00:12:34 [I] System i
  nitialized
```

### Wrapped Lines

A message that is longer than its row continues in the rows below. Those rows start under the message, so that a wrapped line cannot be taken for a new one. A row ends at the last column, not between words. On a display that is 320 pixels wide, which has 53 columns:

```
00:12:38 [WARN] Cassette remote was still active when
                 the test started
```

Where that would leave the message less than half of a row, as on a small display with timestamps or with a large text size, the rows are indented by 2 columns instead. A line feed in a message continues in the same way. A message that holds a tab is wrapped by the console, from the left edge. A line always starts in the first column: after text printed on the screen with `print()` that did not end in a line feed, it starts on the next row.

### Colors

| Part of the line        | On a dark background | On a light background  |
| ----------------------- | -------------------- | ---------------------- |
| Time                    | Gray (`0x7BEF`)      | Gray (`0x7BEF`)        |
| Level and message, info | White (`0xFFFF`)     | Black (`0x0000`)       |
| Warning                 | Yellow (`0xFFE0`)    | Dark yellow (`0x8400`) |
| Error                   | Red (`0xF800`)       | Red (`0xF800`)         |
| Debug                   | Cyan (`0x07FF`)      | Dark cyan (`0x0410`)   |

Log lines are drawn on the console background, and the text colors the sketch set with `setTextColor()` are the same after a line as before it. A console background of half luminance or more, such as white or the gray `0x8410`, is a light one: there the lines take the dark set, where white, yellow and cyan would not be read. The default black background and every darker gray, such as `0x7BEF`, take the light set. `UITheme.h` names both sets (`UI_COLOR_LOG_INFO_FG` and `UI_COLOR_LOG_INFO_ON_LIGHT_FG`, and so on). With `setColorCodingEnabled(false)` all of a line, the time included, is in that text color. On a monochrome display every one of these colors is a lit pixel. On a console background that lights the pixels as well, such as `0x4208`, the lines are drawn dark, as [ConsoleScreen](ConsoleScreen.md#colors-and-text) draws text that would not be seen.

## Inherited from ConsoleScreen

A `LoggerScreen` is a console. Everything on the [ConsoleScreen](ConsoleScreen.md) page holds for it, with the differences this page describes: the paging mode it starts in, and the log lines with their buffer.

```cpp
bool open() override;
```

- `open()` opens the console and then replays the [buffer](#log-buffer).
- `print()`, `println()` and every form of [`write()`](ConsoleScreen.md#print-interface) write text between the log lines, without time and level, in the colors set with `setTextColor()`. They do so only while the screen is open; the buffer does not keep their text.
- `cls()` clears the display. The buffer keeps its lines.
- **Menu** goes to the screen set with [`setBackScreen()`](ContentScreen.md#back-navigation), and the footer then shows `[M] Back`. Without a back screen Menu does nothing and the footer is empty.
- `_executeOnce()`, the auto-forward and the notifications and dialogs of `ContentScreen` work as on a console.

## Notes

- **Stack**: Formatting a message takes 255 bytes of stack for the length of the call. The adapter formats a line only when the screen shows or keeps it: a line logged through it while its screen is closed without a buffer, or once the screen is gone, is dropped before it is formatted, a line from `F()` as one from RAM.
- **Memory**: A `LoggerScreen` object takes 121 bytes, as the compiler counts them, on the heap like every screen. The [buffer](#log-buffer) and the adapter of `asLogger()` are separate blocks. The slot that keeps one detached adapter for `attachLogger()` takes 2 bytes of SRAM in a sketch that links `LoggerScreen`.
- **Display updates**: A line goes to the console in pieces of up to 32 characters, and each piece is drawn and pushed to every display; a line logged inside a render pass is drawn on the display of that pass, which the pass pushes. With timestamps and color coding the gray time is a piece of its own. A page that a piece turns is cleared without a push and pushed once with the piece.
- **Blocking**: In `PAGING_AUTO_CLEAR` a log call takes as long as the drawing. A call that needs room on a full page waits in the other modes: in `PAGING_WAIT_TIMEOUT` up to the timeout, or, once Left has held it, until Right turns the page, and a press of Menu where a back screen is set ends the wait and leads back, the lines logged until the screen has gone not shown; in `PAGING_WAIT_BOTH` up to the timeout, or, once Left has held it, until a button turns the page; in `PAGING_WAIT_BUTTON` until a button is pressed. Every caller that logs to the screen waits with it, `Model1` included.
- **No history on the display**: Like a console, the screen keeps no copy of what it shows, and `refresh()` leaves it empty. Only the buffer brings lines back: when the screen is opened, and with `replayLogBuffer()`.
- **Not from an interrupt**: A log call draws on the display.

## Example

Logs to Serial and to the display through one `CompositeLogger`. The lines that `setup()` logs before the screen is shown come from the buffer.

```cpp
#include <new>
#include <M1Shield.h>
#include <CompositeLogger.h>
#include <LoggerScreen.h>
#include <SerialLogger.h>
#include <utils.h> // freeMemory()

// The provider of your panel; DisplayProvider.md lists them all
#include <Display_ST7789_320x240.h>
Display_ST7789_320x240 displayProvider;
// #include <Display_SSD1306.h>
// Display_SSD1306 displayProvider;

SerialLogger serialLogger;
CompositeLogger logger;

unsigned long lastReport = 0;

void setup() {
    Serial.begin(115200);

    logger.addLogger(serialLogger);
    M1Shield.setLogger(logger);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }

    // Created here, not as a global: M1Shield owns the screen
    LoggerScreen *screen = new (std::nothrow) LoggerScreen(F("System Log"));
    if (screen != nullptr) {
        screen->setLogBufferSize(8);          // Keeps what is logged before the screen is open
        logger.addLogger(screen->asLogger()); // A nullptr is refused

        logger.infoF(F("Display is %ux%u"), M1Shield.getScreenWidth(), M1Shield.getScreenHeight());
        logger.warnF(F("This line waits in the buffer"));

        M1Shield.setScreen(screen); // Opens the screen, which replays what the buffer holds
    }
}

void loop() {
    M1Shield.loop();

    if (millis() - lastReport >= 5000) {
        lastReport = millis();
        logger.infoF(F("Free memory: %d bytes"), freeMemory());
    }
}
```

## See Also

- [ConsoleScreen](ConsoleScreen.md) - printing, paging and what a console inherits
- [ILogger](ILogger.md) - the interface of the adapter, its levels and its format strings
- [CompositeLogger](CompositeLogger.md) - one logger for the display and other destinations
- [SerialLogger](SerialLogger.md) - the log on the serial port
- [SDCardLogger](SDCardLogger.md) - the log in a file
- [ContentScreen](ContentScreen.md#back-navigation) - where Menu leads back to
- [M1Shield](M1Shield.md) - `setScreen()` and `setLogger()`
