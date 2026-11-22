# ConsoleScreen Class

`ConsoleScreen` is a [ContentScreen](ContentScreen.md) whose content area works like a terminal: text is printed line after line, and a full page is turned. It is an Arduino `Print`, so `print()` and `println()` write to it. It keeps no copy of what it shows. A sketch creates a `ConsoleScreen`, or a class derived from it that prints in `_executeOnce()`, with `new (std::nothrow)` and hands it to `M1Shield.setScreen()`; nothing can be printed before that, because the screen has to be open.

## Table of Contents

- [Overview](#overview)
- [Class Hierarchy](#class-hierarchy)
- [Core Features](#core-features)
- [Constructor](#constructor)
- [Text Output Methods](#text-output-methods)
- [Write Interface Methods](#write-interface-methods)
- [Color and Formatting](#color-and-formatting)
  - [setTextColor](#text-color-settings)
  - [setConsoleBackground](#text-color-settings)
  - [setTextSize](#text-color-settings)
  - [setTabSize](#tab-configuration)
- [Screen Management](#screen-management)
  - [cls](#clear-operations)
  - [refresh](#clear-operations)
- [Auto-Paging System](#auto-paging-system)
  - [setPagingMode](#paging-modes)
  - [setPagingTimeout](#paging-modes)
  - [getPagingMode](#paging-modes)
  - [getPagingTimeout](#paging-modes)
  - [isWaitingForPaging](#paging-modes)
  - [continuePaging](#paging-modes)
- [Auto-Forward Feature](#auto-forward-feature)
  - [setAutoForward](#auto-forward-configuration)
  - [isAutoForwardEnabled](#auto-forward-configuration)
  - [getAutoForwardDelay](#auto-forward-configuration)
- [One-Time Execution](#one-time-execution)
- [Protected Helpers for Subclasses](#protected-helpers-for-subclasses)
- [Examples](#examples)
- [Technical Details](#technical-details)
- [Best Practices](#best-practices)

## Constructor

```cpp
ConsoleScreen();
virtual ~ConsoleScreen();
```

Creates a console with white text of size 1 on a black background, tab stops every 4 characters, the paging mode `PAGING_WAIT_BOTH` with a timeout of 5 seconds, and auto-forward off. The class is not abstract: a plain `ConsoleScreen` can be created and printed to.

A class derived from it names `ConsoleScreen()` in its initializer list. Its constructor only configures the console: title, colors, text size, paging. **Printing in the constructor shows nothing**, because the screen is not open yet; the place for the first output is [`_executeOnce()`](#first-output).

```cpp
class HelloConsole : public ConsoleScreen {
protected:
    void _executeOnce() override {
        println(F("Hello from the console"));
    }

public:
    HelloConsole() : ConsoleScreen() {
        setTitleF(F("Hello"));
        setTextColor(0x07E0); // Green; a raw RGB565 value
    }
};

void showHello() {
    M1Shield.setScreen(new (std::nothrow) HelloConsole());
}
```

## Printing

### Print Interface

```cpp
size_t write(uint8_t c) override;
size_t write(const uint8_t *buffer, size_t size) override;
```

These two are what `ConsoleScreen` implements of Arduino's `Print`. Every `print()` and `println()` of `Print` ends up in them, so a console takes a C-string, an Arduino `String`, a text from flash, a character, and numbers with a base or a number of decimals:

```cpp
void printForms(ConsoleScreen &console, uint16_t address, float volts) {
    console.print("Address ");                  // C-string
    console.print(String("0x") + String(address, HEX)); // Arduino String
    console.println(F(" selected"));            // Text from flash
    console.println(address, BIN);              // A number with a base
    console.println(volts, 3);                  // A float with three decimals
    console.print(F("Name:\tValue\n"));         // Tab and line feed
}
```

Because it is a `Print`, a console can also be handed to code that prints to a `Print &`, such as `Model1.printMemoryContents()`.

How text is laid out:

- A printable ASCII character (32 to 126) is drawn at the cursor, which moves on by one character. A character that does not fit on its line any more goes to the start of the next line; lines break between characters, not between words.
- `\n` moves the cursor to the start of the next line. `\t` moves it to the next tab stop, or to the next line when that stop is not on this one. Every other character is ignored, `\r` included, so the `\r\n` of `println()` is one line break.
- When the cursor reaches a line the page has no room for, the page is full, and the [paging mode](#paging) decides what happens.
- Nothing can be positioned: output is sequential. The cursor starts at the top left of the content area.

What to know about `write()`:

- It returns 0 and shows nothing while the screen is not active. Otherwise it returns `size`.
- Each call draws its text on every enabled display and pushes each one. Print a line in one call where you can: one `print()` of a C-string, of a `String` or of a whole number is one call. A text from flash, `print(F("..."))`, reaches the console one character at a time, each as a call of its own; that is how the Arduino core for the Mega prints it. On a buffered OLED that is slow.
- It can wait: with a paging mode that waits, a call that needs a new page does not return before the page was turned; see [How a Page Waits](#how-a-page-waits).
- The console keeps no copy of its text. Whatever draws the content area again clears it: `refresh()`, and `_refreshContent()` of `ContentScreen`.

A character cell is 6 by 8 pixels at text size 1. That gives these pages at size 1, worked out from the layout of [ContentScreen](ContentScreen.md#regions):

| Display | Columns | Lines                               |
| ------- | ------- | ----------------------------------- |
| 480x320 | 79      | 31                                  |
| 320x240 | 53      | 21                                  |
| 320x170 | 53      | 14                                  |
| 128x64  | 21      | 6, or 5 in a paging mode that waits |

### `void cls()`

Clears the console and puts the cursor back to the top left. On an open screen the content area is filled with the console background on every display. A page that waits to be turned counts as turned, and its prompt goes.

### `void clearScreen()`

The same as `cls()`.

## Colors and Text

```cpp
void setTextColor(uint16_t foreground);
void setTextColor(uint16_t foreground, uint16_t background);
void setConsoleBackground(uint16_t color);
void setTextSize(uint8_t size);
void setTabSize(uint8_t size);
```

All of them apply to what is printed afterwards; nothing that is on the screen changes.

- **Colors are raw RGB565 values.** The console stores them as they are given and converts them for each display when it draws, so pass `0x07E0` and not `M1Shield.convertColor(0x07E0)`. A color that was converted before is converted twice, which on a monochrome OLED can turn white text black.
- `setTextColor(foreground)` sets the color of the text. The text is drawn on the console background, whichever color that is when the text is printed.
- `setTextColor(foreground, background)` gives the text a background of its own as well, behind every character. It stays until `setTextColor(foreground)` is called.
- `setConsoleBackground()` sets the color the console is cleared with. It shows from the next `cls()` or page turn on; text without a background of its own is drawn on it at once.
- `setTextSize()` sets the text size, 1 or more; 0 counts as 1. A small display always shows size 1, whatever is set.
- `setTabSize()` sets the distance of the tab stops in characters, 1 or more; 0 counts as 1.

```cpp
void printResult(ConsoleScreen &console, bool passed) {
    if (passed) {
        console.setTextColor(0x07E0); // Green on the console background
        console.println(F("PASS"));
    } else {
        console.setTextColor(0xFFFF, 0xF800); // White on red
        console.println(F("FAIL"));
    }
    console.setTextColor(0xFFFF); // White on the console background again
}
```

## Screen Methods

```cpp
bool open() override;
void loop() override;
Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
```

`ConsoleScreen` implements the methods `M1Shield` calls. A sketch does not call them; a derived class that overrides one calls the parent's as well.

- `open()` opens the screen as [`ContentScreen`](ContentScreen.md) does and starts the 100 ms before `_executeOnce()`.
- `loop()` services a waiting page, calls `_executeOnce()`, runs the auto-forward and then calls `ContentScreen::loop()`. An override calls `ConsoleScreen::loop()` first.
- `actionTaken()` cancels a pending auto-forward, gives the press to a waiting page, and otherwise handles Menu: **Menu goes to the back screen if one is set with [`setBackScreen()`](ContentScreen.md#back-navigation), and does nothing if none is.** No other button does anything on a console. An override passes on what it does not handle itself, `return ConsoleScreen::actionTaken(action, offsetX, offsetY);`, or paging by button, back navigation and the cancelling of the auto-forward stop working.

The footer shows `[M] Back` while a back screen is set and is empty otherwise, unless the sketch gave it labels. The notifications, alerts and confirmations of `ContentScreen` work on a console, but the console cannot draw again what they covered: the rows of text under them come back empty, and the text around them stays. A message of one line covers no text on a display with a footer, and up to two lines at the bottom of a display without one. Output goes on at the cursor as before.

```cpp
class CountingConsole : public ConsoleScreen {
private:
    unsigned long _lastLine;

public:
    CountingConsole() : ConsoleScreen(), _lastLine(0) {
        setPagingMode(PAGING_AUTO_CLEAR); // Never waits
    }

    void loop() override {
        ConsoleScreen::loop(); // Parent first

        if (millis() - _lastLine >= 1000) {
            _lastLine = millis();
            println(_lastLine);
        }
    }

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_SELECT) {
            cls();
            return nullptr;
        }
        return ConsoleScreen::actionTaken(action, offsetX, offsetY); // Paging and Menu
    }
};
```

## Paging

### Paging Modes

```cpp
enum ConsolePagingMode { PAGING_AUTO_CLEAR, PAGING_WAIT_TIMEOUT, PAGING_WAIT_BUTTON, PAGING_WAIT_BOTH };
```

The paging mode says what happens to a full page. **The default is `PAGING_WAIT_BOTH` with a timeout of 5000 ms.**

| Mode                  | A full page                                                                                 | Turned by                                                   |
| --------------------- | ------------------------------------------------------------------------------------------- | ----------------------------------------------------------- |
| `PAGING_AUTO_CLEAR`   | Stays until more text arrives. That text clears it and is printed at the top. Nothing waits | The next character that needs room                          |
| `PAGING_WAIT_TIMEOUT` | Shows the prompt with a countdown and waits                                                 | The timeout, or Right. Left holds the timeout               |
| `PAGING_WAIT_BUTTON`  | Shows the prompt and waits, without a time limit                                            | Any of the seven buttons                                    |
| `PAGING_WAIT_BOTH`    | Shows the prompt with a countdown and waits                                                 | The timeout, or any button but Left. Left holds the timeout |

- **Left holds the timeout.** In the two modes with a timeout, the first press of Left stops the countdown: the page then stays until a button turns it. A second press of Left does nothing. In `PAGING_WAIT_BUTTON` there is no timeout, and Left turns the page like every other button.
- **Right always turns the page.**
- **The other buttons**, Menu, Select, Up, Down and the push button of the joystick, turn the page in `PAGING_WAIT_BUTTON` and `PAGING_WAIT_BOTH`, also while the timeout is held. In `PAGING_WAIT_TIMEOUT` they do not: Menu leads back there if a back screen is set, as it does on a page that does not wait.
- The directions of the joystick never turn a page.

A mode that waits shows its prompt as soon as the page is full, whether or not more text follows. When its time is up or a button is pressed, the page is cleared. Text that ends exactly on the last line of a page is therefore cleared after the timeout as well; use `PAGING_AUTO_CLEAR` or `PAGING_WAIT_BUTTON` for output that has to stay.

### How a Page Waits

A page that waits is turned from one of three places:

- **`ConsoleScreen::loop()`**, in every pass of `M1Shield.loop()`: it checks the timeout and counts the prompt down. This is what turns a page when nothing else is printed.
- **`ConsoleScreen::actionTaken()`**, when `M1Shield.loop()` reports a button. A press that holds the timeout or turns the page is used up by that.
- **`write()`**, when more text is printed while the page waits. The call does not return until the page was turned: it polls the buttons and the timeout itself, every 10 ms. Neither `M1Shield.loop()` nor the sketch runs in that time.

So in a mode that waits, a `print()` can take as long as the timeout, and without a timeout as long as nobody presses a button. A sketch that must not be held up checks `isWaitingForPaging()` before it prints, or uses `PAGING_AUTO_CLEAR`.

### The Prompt

The prompt is drawn in black on cyan in place of the footer. On a display without a footer it takes the bottom 10 rows of the content area, and the page ends above it, so that it covers no text.

While a timeout runs, the prompt shows the seconds that are left and the hints for Left and Right. The count is rounded up: a timeout of 5 seconds shows 5, 4, 3, 2, 1 and never 0. The prompt is drawn again once a second, when the count changes. It has three forms, of which a display shows the longest that fits:

| Prompt                            | Shown on a display that is                                |
| --------------------------------- | --------------------------------------------------------- |
| `Next in 5s - [<] Pause [>] Next` | 480 pixels wide                                           |
| `5s [<] Pause [>] Next`           | 320 pixels wide                                           |
| `5s [<]Pause [>]Next`             | 240 pixels wide, or small (128 pixels, in text of size 1) |

On a display that is not small the prompt has text of size 2. Where not even the last form fits at that size, it is drawn in size 1 instead: on a 240 pixel wide display that is the case for a timeout of 10 seconds or more, which is shown as `Next in 12s - [<] Pause [>] Next` in small text all the way down to 1. The widths are worked out from the code and were not looked at on each panel.

| State                | Prompt              |
| -------------------- | ------------------- |
| The timeout is held  | `Paused - [>] Next` |
| `PAGING_WAIT_BUTTON` | `[Any] Next`        |

A held prompt shows no count and is not drawn again until the page is turned. A notification takes the place of the prompt while it shows; the prompt follows it with the count of that moment.

### Paging Methods

```cpp
void setPagingMode(ConsolePagingMode mode);
void setPagingTimeout(uint16_t timeoutMs);
ConsolePagingMode getPagingMode() const;
uint16_t getPagingTimeout() const;
bool isWaitingForPaging() const;
void continuePaging();
```

- `setPagingMode()` sets the mode. A page that is waiting at that moment is turned at once for `PAGING_AUTO_CLEAR`, and otherwise waits on with a fresh timeout and the prompt of the new mode.
- `setPagingTimeout()` sets the timeout in milliseconds. It is a `uint16_t`: the longest timeout is 65535 ms, about 65 seconds.
- `getPagingMode()` and `getPagingTimeout()` return what is set.
- `isWaitingForPaging()` is `true` while a full page waits to be turned.
- `continuePaging()` turns a waiting page now: it clears the console and ends the wait. Without a waiting page it does nothing.

```cpp
class ListingConsole : public ConsoleScreen {
protected:
    void _executeOnce() override {
        for (uint8_t line = 1; line <= 100; line++) {
            print("Line ");
            println(line); // Waits here whenever a page is full
        }
    }

public:
    ListingConsole() : ConsoleScreen() {
        setTitleF(F("Listing"));
        setPagingMode(PAGING_WAIT_BUTTON); // Each page stays until a button is pressed
    }
};
```

## Auto-Forward

```cpp
void setAutoForward(bool enabled, unsigned long delayMs = 5000);
bool isAutoForwardEnabled() const;
unsigned long getAutoForwardDelay() const;
```

With auto-forward a console moves on by itself: `delayMs` after `_executeOnce()` has returned, it acts as if Menu had been pressed. It is off by default.

- **It needs a back screen.** The console calls its own `actionTaken(BUTTON_MENU, 0, 0)` and switches to the screen that returns. With `ConsoleScreen::actionTaken()` that is the screen of [`setBackScreen()`](ContentScreen.md#back-navigation). Without one nothing happens, and the console does not try again.
- **Any input cancels it.** A button, or a direction of the joystick, that reaches `actionTaken()` before the delay is over cancels the pending auto-forward for good.
- **The progress bar counts the delay down.** It fills in twenty steps while the delay runs and is empty again when the auto-forward went ahead or was cancelled. A sketch that uses the bar keeps it: while the bar holds a value from `setProgressValue()`, the console leaves it as it is.
- `setAutoForward(false)` also cancels one that is pending. `isAutoForwardEnabled()` and `getAutoForwardDelay()` return what is set.

```cpp
Screen *buildHello(void *context) {
    return new (std::nothrow) HelloConsole();
}

class SplashConsole : public ConsoleScreen {
protected:
    void _executeOnce() override {
        println(F("Starting up"));
    }

public:
    SplashConsole() : ConsoleScreen() {
        setTitleF(F("Splash"));
        setBackScreen(buildHello);  // Where Menu and the auto-forward lead
        setAutoForward(true, 3000); // Three seconds after _executeOnce()
    }
};
```

## One-Time Execution

The `ConsoleScreen` supports one-time execution for initialization tasks that should only run once after the screen is opened.

**Critical Rule**: All display operations (text output, screen clearing, etc.) should be performed in `_executeOnce()`, never in the constructor. The constructor should only set configuration options like title, colors, and text size.

### Protected Method Override

```cpp
protected:
    virtual void _executeOnce();
```

This method is automatically called once, approximately 1 second after the screen is first opened. Override it in your derived class for initialization tasks.

**Example:**

```cpp
class StatusConsole : public ConsoleScreen {
protected:
    void _executeOnce() override {
        // All display operations go here - called after screen is active
        cls();
        setTextColor(M1Shield.convertColor(0x07FF));
        println("=== STATUS CONSOLE ===");
        setTextColor(M1Shield.convertColor(0xFFFF));
        println("System initialized");
        println("Ready for operation!");
    }

public:
    StatusConsole() : ConsoleScreen() {
        // Only configuration in constructor - NO display operations
        setTitleF(F("System Status"));
        setTextColor(M1Shield.convertColor(0xFFFF));
        setTextSize(1);
        // _executeOnce() will be called automatically after ~1 second
    }
};
```

## Protected Helpers for Subclasses

```cpp
protected:
    uint16_t _getTextColor() const;         // Text foreground color set for output
    uint16_t _getTextBackground() const;    // Text background color output is drawn on
    bool _hasTextBackground() const;        // Whether text has a background color of its own
    uint16_t _getConsoleBackground() const; // Background color of the console area
    void _setPagingBlocking(bool blocking); // Whether write() holds its caller while a page waits
```

The three color getters return the colors as they were set, before any conversion for the display. `_getTextBackground()` is the color text is drawn on: the one given to `setTextColor(foreground, background)`, or the console background after `setTextColor(color)`. `_hasTextBackground()` tells the two apart. A subclass that prints a passage in colors of its own reads them first and sets them again afterwards, with `setTextColor(foreground, background)` where `_hasTextBackground()` was true and with `setTextColor(foreground)` where it was not, so that text without a background of its own goes on following the console background.

`_setPagingBlocking(false)` lets a subclass write a long text without stopping in a waiting paging mode: a page that fills still waits as the mode asks, but the text that follows turns it at once instead of holding the caller. `LoggerScreen` replays its history that way. Call `_setPagingBlocking(true)` when done.

## Examples

### Basic Console Usage with Print Interface

```cpp
#include <utils.h> // freeMemory()

ConsoleScreen console;

void setup() {
    // Console will automatically initialize
}

void loop() {
    static unsigned long lastUpdate = 0;

    if (millis() - lastUpdate > 2000) {  // Every 2 seconds
        lastUpdate = millis();

        // Using Print interface methods automatically
        console.print("Uptime: ");
        console.print(millis() / 1000);    // Print automatically handles unsigned long
        console.println(" seconds");

        console.print("Free RAM: ");
        console.println(freeMemory());      // Print automatically handles int

        // Show sensor data with formatting
        float temperature = 23.456;
        console.print("Temp: ");
        console.print(temperature, 1);      // 1 decimal place: "23.5"
        console.println("C");

        // Show hex values
        console.print("Status: 0x");
        console.println(getStatusRegister(), HEX);  // Print in hexadecimal
    }

    console.loop();  // Required for screen updates
}

// Function that accepts any Print stream - console works seamlessly
void logToAnyStream(Print& stream, const char* message) {
    stream.print("[");
    stream.print(millis());
    stream.print("] ");
    stream.println(message);
}

void somewhereInCode() {
    logToAnyStream(console, "This works!");  // ConsoleScreen is a Print stream
    logToAnyStream(Serial, "This also works!");  // Same function works with Serial
}
```

### Blocking Paging Behavior

```cpp
ConsoleScreen console;

void setup() {
    // Enable button-wait paging mode
    console.setPagingMode(PAGING_WAIT_BUTTON);
}

void loop() {
    static int counter = 0;

    // This demonstrates automatic blocking behavior
    console.print("Message ");
    console.print(++counter);
    console.println(" - This output will pause when screen fills");

    // The print operations above will BLOCK execution here when the console
    // reaches the bottom, waiting for the user to press any button/joystick

    console.println("This line prints immediately after the previous ones");
    console.println("No messages are lost or discarded during paging");

    delay(500);  // Small delay between messages

    // No special implementation needed - paging is handled automatically!
    // User input (button presses) is processed directly during blocking
}
```

### Debug Console with Colors

```cpp
class DebugConsole : public ConsoleScreen {
private:
    unsigned long _messageCount = 0;

protected:
    void _executeOnce() override {
        cls();
        setTextColor(M1Shield.convertColor(0x07E0), M1Shield.convertColor(0x0000));
        println("=== DEBUG CONSOLE ===");
        setTextColor(M1Shield.convertColor(0xFFFF), M1Shield.convertColor(0x0000));
        println("Logging system ready");
        println("------------------------");
    }

public:
    DebugConsole() {
        setTitle("Debug Output");
        setConsoleBackground(M1Shield.convertColor(0x0000));
    }

    void logInfo(const char* message) {
        setTextColor(M1Shield.convertColor(0x07FF));
        print("[INFO] ");
        setTextColor(M1Shield.convertColor(0xFFFF));
        println(message);
        _messageCount++;
    }

    void logWarning(const char* message) {
        setTextColor(0xFFE0);
        print("[WARN] ");
        setTextColor(0xFFFF);
        println(message);
        _messageCount++;
    }

    void logError(const char* message) {
        setTextColor(0xF800);
        print("[ERROR] ");
        setTextColor(0xFFFF);
        println(message);
        _messageCount++;
    }

    void showStats() {
        println();
        setTextColor(0xF81F);
        print("Messages logged: ");
        println(_messageCount);
        setTextColor(0xFFFF);
    }
};
```

### Serial Monitor Style Console

```cpp
class SerialConsole : public ConsoleScreen {
protected:
    void _executeOnce() override {
        cls();
        setTextColor(0xFFFF, 0x001F);
        println(" SERIAL MONITOR ");
        setTextColor(0xFFFF, 0x0000);
        println();
    }

public:
    SerialConsole() {
        setTitle("Serial Monitor");
        setTabSize(4);
    }

    void loop() override {
        // Check for serial data
        if (Serial.available()) {
            String data = Serial.readString();
            data.trim();

            if (data.length() > 0) {
                print(">> ");
                println(data);
            }
        }

        ConsoleScreen::loop();
    }

    void echo(const char* text) {
        print("<< ");
        println(text);
    }
};
```

### Multi-Line Output Example

```cpp
#include <utils.h> // freeMemory()

class SystemStatus : public ConsoleScreen {
protected:
    void _executeOnce() override {
        cls();
        displaySystemInfo();
    }

public:
    void displaySystemInfo() {
        cls();

        // Header
        setTextColor(0x07E0);
        println("================================");
        println("       SYSTEM STATUS");
        println("================================");
        setTextColor(0xFFFF);
        println();

        // System info
        print("Arduino:\t");
        println("Nano");

        print("Clock:\t\t");
        println("16 MHz");

        print("RAM:\t\t");
        print(freeMemory());
        println(" bytes free");

        print("Uptime:\t\t");
        print(millis() / 1000);
        println(" seconds");

        println();

        // Status indicators
        setTextColor(0x07E0);
        println("* System operational");
        println("* Sensors active");
        setTextColor(0xFFE0);
        println("WARNING: Low memory warning");
        setTextColor(0xFFFF);
    }
};
```

### Auto-Paging Console Example

```cpp
class PagingConsole : public ConsoleScreen {
private:
    unsigned long lastMessageTime = 0;
    int messageCounter = 0;

protected:
    void _executeOnce() override {
        cls();
        setTextColor(0x07FF);
        println("=== PAGING DEMO CONSOLE ===");
        setTextColor(0xFFFF);
        println("Messages will auto-generate...");
        println("Console will pause when full");
        println("Press any button/joystick or wait for timeout");
        println("------------------------");
    }

public:
    PagingConsole() {
        setTitle("Paging Demo");

        // Configure paging for demo
        setPagingMode(PAGING_WAIT_BOTH);    // Button OR timeout
        setPagingTimeout(4000);             // 4 second auto-continue
    }

    void loop() override {
        // Generate messages periodically
        if (millis() - lastMessageTime > 800) {
            lastMessageTime = millis();

            // Different types of messages for variety
            if (messageCounter % 4 == 0) {
                setTextColor(0x07E0);
                print("[INFO] ");
            } else if (messageCounter % 4 == 1) {
                setTextColor(0xFFE0);
                print("[WARN] ");
            } else if (messageCounter % 4 == 2) {
                setTextColor(0xF800);
                print("[ERROR] ");
            } else {
                setTextColor(0x07FF);
                print("[DEBUG] ");
            }

            setTextColor(0xFFFF);
            print("Message #");
            print(messageCounter);
            print(" at ");
            print(millis() / 1000);
            println("s");

            messageCounter++;
        }

        ConsoleScreen::loop();  // Essential for paging system
    }

    // Method to demonstrate dynamic paging mode changes
    void changePagingMode(ConsolePagingMode newMode) {
        setPagingMode(newMode);

        setTextColor(0xF81F);
        print(">>> Paging mode changed to: ");

        switch (newMode) {
            case PAGING_AUTO_CLEAR:
                println("AUTO_CLEAR");
                break;
            case PAGING_WAIT_TIMEOUT:
                println("WAIT_TIMEOUT");
                break;
            case PAGING_WAIT_BUTTON:
                println("WAIT_BUTTON");
                break;
            case PAGING_WAIT_BOTH:
                println("WAIT_BOTH");
                break;
        }
        setTextColor(0xFFFF);
    }
};

// Usage in main program
PagingConsole console;

void setup() {
    // Console initializes automatically with paging enabled
}

void loop() {
    M1Shield.loop();    // Essential for button detection
    console.loop();     // Essential for paging system and message generation

    // Example: Change paging mode based on some condition
    static unsigned long lastModeChange = 0;
    if (millis() - lastModeChange > 20000) {  // Change mode every 20 seconds
        static int modeIndex = 0;
        ConsolePagingMode modes[] = {
            PAGING_WAIT_BOTH,
            PAGING_WAIT_TIMEOUT,
            PAGING_WAIT_BUTTON,
            PAGING_AUTO_CLEAR
        };

        console.changePagingMode(modes[modeIndex]);
        modeIndex = (modeIndex + 1) % 4;
        lastModeChange = millis();
    }
}
```

## Technical Details

### Print Interface Implementation

- Implements Arduino's `Print` class through `write(uint8_t)` method
- All Print methods automatically use the `write()` implementation
- Optimized `write(buffer, size)` method for bulk character output
- Full compatibility with Arduino ecosystem and third-party libraries
- Can be passed to any function expecting a `Print&` parameter

### Memory Management

- No internal text buffer - text is rendered directly to display
- Automatic screen clearing prevents memory accumulation
- Minimal RAM footprint regardless of output volume

### Text Positioning

- Uses pixel-based positioning internally
- Character width and height calculated based on text size
- Automatic line wrapping at content area boundaries

### Auto-Clear Behavior

- Triggers when next line would exceed content area bottom
- Clears entire console and resets cursor to top-left
- No partial scrolling - complete refresh for memory efficiency

### Performance Characteristics

- Very low memory usage
- Fast rendering with direct display writes
- No string storage or manipulation overhead

## Best Practices

### Print Interface Usage

- Leverage inherited Print methods for automatic data type handling
- Use base conversion for debugging: `console.print(value, HEX)`
- Take advantage of precision control: `console.print(3.14159, 2)`
- Pass console to functions expecting Print streams for code reuse
- Use `write()` method directly for single characters when performance matters

### Auto-Paging System

- **Always call `M1Shield.loop()` and `console.loop()`** in your main loop for proper paging operation
- Choose appropriate paging mode for your use case:
  - `PAGING_AUTO_CLEAR`: Production systems, continuous monitoring
  - `PAGING_WAIT_TIMEOUT`: User-friendly interfaces, demos
  - `PAGING_WAIT_BUTTON`: Interactive debugging, step-through operation
  - `PAGING_WAIT_BOTH`: Flexible systems accommodating user preferences
- Configure timeouts appropriately (2-3s for fast systems, 5-7s for reading, 10+s for debugging)
- Check `isWaitingForPaging()` before critical operations if needed
- Use `continuePaging()` for programmatic control when appropriate

### Efficient Output

- Use `print()` for building lines, `println()` to complete them
- Minimize color changes for better performance
- Clear screen periodically in long-running applications

### Memory Management

- Let auto-clear handle memory - don't manually clear unless needed
- Avoid storing console content in variables
- Use for streaming output, not persistent display
- Paging adds minimal memory overhead (~50 bytes)

### Color Usage

- Set colors before text output
- Use consistent color schemes for message types
- Reset to default colors after special formatting

### One-Time Initialization

- Use `_executeOnce()` for setup that should happen only once
- Keep initialization fast to avoid blocking
- Set title and initial state in constructor

The `ConsoleScreen` class provides a simple, efficient solution for scrolling text output with automatic memory management, comprehensive auto-paging capabilities, and full Arduino Print interface compatibility. The configurable paging system allows for flexible user interaction patterns, from continuous automatic operation to interactive step-through debugging, making it ideal for debugging interfaces, logging systems, demonstration applications, and any application requiring continuous text display while maintaining seamless integration with the Arduino ecosystem.
