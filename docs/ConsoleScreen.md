# ConsoleScreen

`ConsoleScreen` is a [ContentScreen](ContentScreen.md) whose content area works like a terminal: text is printed line after line, and a full page is turned. It is an Arduino `Print`, so `print()` and `println()` write to it. It keeps no copy of what it shows. A sketch creates a `ConsoleScreen`, or a class derived from it that prints in `_executeOnce()`, with `new (std::nothrow)` and hands it to `M1Shield.setScreen()`; nothing can be printed before that, because the screen has to be open.

## Table of Contents

- [Constructor](#constructor)
- [Printing](#printing)
  - [Print Interface](#print-interface)
  - [void cls()](#void-cls)
  - [void clearScreen()](#void-clearscreen)
- [Colors and Text](#colors-and-text)
- [First Output](#first-output)
- [Paging](#paging)
  - [Paging Modes](#paging-modes)
  - [How a Page Waits](#how-a-page-waits)
  - [The Prompt](#the-prompt)
  - [Paging Methods](#paging-methods)
- [Auto-Forward](#auto-forward)
- [Screen Methods](#screen-methods)
- [Protected Helpers for Subclasses](#protected-helpers-for-subclasses)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
ConsoleScreen();
~ConsoleScreen() override;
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
using Print::write;
size_t write(unsigned long n);
size_t write(long n);
size_t write(unsigned int n);
size_t write(int n);
using Print::print;
using Print::println;
size_t print(const __FlashStringHelper *text);
size_t println(const __FlashStringHelper *text);
```

The first two are what `ConsoleScreen` implements of Arduino's `Print`. Every `print()` and `println()` of `Print` ends up in them, so a console takes a C-string, an Arduino `String`, a text from flash, a character, and numbers with a base or a number of decimals:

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

`write()` itself has the forms it has on `Serial`. `console.write("text")` prints the text, `console.write(buffer, size)` takes a buffer of `char` or of `uint8_t`, and `console.write('A')`, `console.write(65)` or `console.write(0)` writes one byte, the low byte of a wider number. `using Print::write;` and the four forms for a number are there for that: a class that implements the first two hides the others, and without the forms for a number the compiler could not tell `write(0)` from a text that is not there. A number is written as digits by `print()`, never by `write()`.

How text is laid out:

- A printable ASCII character (32 to 126) is drawn at the cursor, which moves on by one character. A character that does not fit on its line any more goes to the start of the next line; lines break between characters, not between words.
- `\n` moves the cursor to the start of the next line. `\t` moves it to the next tab stop, or to the next line when that stop is not on this one. Every other character is ignored, `\r` included, so the `\r\n` of `println()` is one line break.
- When the cursor reaches a line the page has no room for, the page is full, and the [paging mode](#paging) decides what happens. A line has room when its bottom edge does not lie below that of the page: a last line that ends exactly at the bottom is used.
- A larger text size takes effect at the cursor. A character that is higher than the line it stands on, and so would reach below the page, fills the page as well: it is drawn at the top of the next page, not left out.
- Nothing can be positioned: output is sequential. The cursor starts at the top left of the content area.

What to know about `write()`:

- It returns 0 and shows nothing while the screen is not active and for a buffer that is `nullptr`. Otherwise it returns `size`.
- Each call draws its text on every enabled display and pushes each one. Inside a render pass, as from a logger that draws while the screens are drawn, it draws on the display of that pass and leaves the push to the pass, as `refresh()` does. Print a line in one call where you can: one `print()` of a C-string, of a `String` or of a whole number is one call. `print(F("..."))` and `println(F("..."))` copy a text from flash into RAM in parts of up to 32 characters, each part one call, and `println()` puts its line end into the last part where it fits: a line of up to 30 characters is one call. The Arduino core for the Mega would write a text from flash one character at a time, each as a call of its own, which on a buffered OLED is slow; it still does where the console is handed on as a `Print &`, as to `Model1.printMemoryContents()`. The characters are laid out one by one either way, so what the console shows is the same.
- It can wait: with a paging mode that waits, a call that needs a new page does not return before the page was turned; see [How a Page Waits](#how-a-page-waits).
- The console keeps no copy of its text. Whatever draws the content area again clears it: `refresh()`, and `_refreshContent()` of `ContentScreen`.

A character cell is 6 by 8 pixels at text size 1. That gives these pages at size 1, worked out from the layout of [ContentScreen](ContentScreen.md#regions):

| Display | Columns | Lines                                 |
| ------- | ------- | ------------------------------------- |
| 480x320 | 79      | 31                                    |
| 320x480 | 53      | 51                                    |
| 320x240 | 53      | 21                                    |
| 240x240 | 39      | 21                                    |
| 320x170 | 53      | 14                                    |
| 160x128 | 26      | 14, or 13 in a paging mode that waits |
| 128x64  | 21      | 6, or 5 in a paging mode that waits   |

### `void cls()`

Clears the console and puts the cursor back to the top left. On an open screen the content area is filled with the console background on every display, and each one is pushed; inside a render pass only the display of that pass is cleared, and the pass pushes it. A page that waits to be turned counts as turned, and its prompt goes.

### `void clearScreen()`

The same as `cls()`.

## Colors and Text

```cpp
void setTextColor(uint16_t foreground);
void setTextColor(uint16_t foreground, uint16_t background);
void setBackgroundColor(uint16_t color);
void setConsoleBackground(uint16_t color);
void setTextSize(uint8_t size);
void setTabSize(uint8_t size);

uint16_t getTextColor() const;
uint16_t getTextBackgroundColor() const;
bool hasTextBackgroundColor() const;
uint16_t getBackgroundColor() const;
uint8_t getTextSize() const;
uint8_t getTabSize() const;
```

All of them apply to what is printed afterwards; nothing that is on the screen changes.

- **Colors are raw RGB565 values.** The console stores them as they are given and converts them for each display when it draws, so pass `0x07E0` and not `M1Shield.convertColor(0x07E0)`. A color that was converted before is converted twice, which on a monochrome OLED can turn white text black.
- `setTextColor(foreground)` sets the color of the text. The text is drawn on the console background, whichever color that is when the text is printed.
- `setTextColor(foreground, background)` gives the text a background of its own as well, behind every character. It stays until `setTextColor(foreground)` is called. A background of the same color as the text is not drawn, on any panel: the GFX library draws no background behind text of its own color, so after `setTextColor(c, c)` the text lies on the console background.
- `setBackgroundColor()` sets the color the console is cleared with; `setConsoleBackground()` is the same call under its older name. It shows from the next `cls()` or page turn on; text without a background of its own is drawn on it at once.
- A 1-bit panel such as the SSD1306 lights a pixel for a color or leaves it dark, so two colors can come out alike there. Text whose background comes out as its color is drawn without it, as the GFX library draws text on a background of its own color, and lies on the console background. Where that comes out the same as well, which with a console background such as `0x4208` is the case for white text, the console draws the text in black or white, whichever reads on it. Every other combination, and every color panel, keeps the colors as they are set.
- `setTextSize()` sets the text size, 1 or more; 0 counts as 1. A console whose primary display is small shows size 1, whatever is set; on several displays every display draws the size of the primary's layout, see [Notes](#notes).
- `setTabSize()` sets the distance of the tab stops in characters, 1 or more; 0 counts as 1.
- The getters return what was set: `getTextColor()` and `getBackgroundColor()` the raw RGB565 values, `getTextSize()` the size that was asked for, also where a small primary display draws size 1, and `getTabSize()` the distance of the tab stops. `getTextBackgroundColor()` is the color text is drawn on: the background given to `setTextColor(foreground, background)`, or the console background after `setTextColor(foreground)`. `hasTextBackgroundColor()` tells the two apart, so that colors read before a passage can be set again afterwards with the matching form of `setTextColor()`.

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

## First Output

```cpp
virtual void _executeOnce();
```

Protected. `ConsoleScreen::loop()` calls it once, in the first pass that finds the screen open for 100 ms. Override it for the output a console starts with. The default does nothing.

It runs inside `loop()`. While it runs, `M1Shield.loop()` is waiting for it: no other screen is drawn, and the buttons are only read where the console polls them for a page that waits. A long listing in `_executeOnce()` with a paging mode that waits therefore stops at every full page, for the timeout or until a button is pressed.

## Paging

### Paging Modes

```cpp
enum ConsolePagingMode { PAGING_AUTO_CLEAR, PAGING_WAIT_TIMEOUT, PAGING_WAIT_BUTTON, PAGING_WAIT_BOTH };
```

The paging mode says what happens to a full page. **The default is `PAGING_WAIT_BOTH` with a timeout of 5000 ms.**

| Mode                  | A full page                                                                                 | Turned by                                                   |
| --------------------- | ------------------------------------------------------------------------------------------- | ----------------------------------------------------------- |
| `PAGING_AUTO_CLEAR`   | Stays until more text arrives. That text clears it and is printed at the top. Nothing waits | The next character that needs room                          |
| `PAGING_WAIT_TIMEOUT` | Stays until more text arrives. Then shows the prompt with a countdown and waits             | The timeout, or Right. Left holds the timeout               |
| `PAGING_WAIT_BUTTON`  | Stays until more text arrives. Then shows the prompt and waits, without a time limit        | Any of the seven buttons                                    |
| `PAGING_WAIT_BOTH`    | Stays until more text arrives. Then shows the prompt with a countdown and waits             | The timeout, or any button but Left. Left holds the timeout |

- **Left holds the timeout.** In the two modes with a timeout, the first press of Left stops the countdown: the page then stays until a button turns it. A second press of Left does nothing. In `PAGING_WAIT_BUTTON` there is no timeout, and Left turns the page like every other button.
- **Right always turns the page.**
- **The other buttons**, Menu, Select, Up, Down and the push button of the joystick, turn the page in `PAGING_WAIT_BUTTON` and `PAGING_WAIT_BOTH`, also while the timeout is held. In `PAGING_WAIT_TIMEOUT` they do not, and a press of one of them during the wait is used up. Menu leads back there if a back screen is set: it ends the wait and clears the page, the rest of the text of the `print()` that waited is not shown, nor is anything printed after it, and the console goes to the back screen at its next `loop()`, see [How a Page Waits](#how-a-page-waits). Without a back screen Menu does nothing there. The push button turns the page inside a `write()` that waits whether or not the joystick is active, and through `M1Shield.loop()` and `actionTaken()` only once `M1Shield.activateJoystick()` has been called.
- **The joystick pushed left or right** acts as Left or Right, a diagonal with the side it leans to: it holds the timeout or turns the page as that button does. Pushed up or down it does not turn a page. That holds where `M1Shield.loop()` reports the input to `actionTaken()` and inside a `write()` that waits for a page, see [How a Page Waits](#how-a-page-waits). There only a direction the stick newly enters counts: a stick that was held over from before the wait does nothing until it has been at the center.

A full page stays on the screen, in every mode, until a character needs room on it. A mode that waits shows its prompt only then, in the `print()` that brings that character, and the page is cleared when its time is up or a button is pressed. Text that ends exactly on the last line of a page therefore stays, without a prompt, until more text follows.

### How a Page Waits

A page waits from the moment a character needs room on it, inside the `write()` that brings that character. The call does not return until the page was turned: it polls the buttons and the timeout itself, every 10 ms, and counts the prompt down. Neither `M1Shield.loop()` nor the sketch runs in that time. Where the joystick is active, the stick is read as well, as `M1Shield.wasJoystickMoved()` reads it: a direction it newly enters on the left or the right acts as Left or Right. Straight up or down does nothing and is not taken, so that a push that leans from it into the diagonal beside it acts at the lean. `ConsoleScreen::loop()` and `ConsoleScreen::actionTaken()` take the same steps for a page that is waiting when they run: `loop()` checks the timeout and counts the prompt down, and a press that holds the timeout or turns the page is used up by `actionTaken()`.

Every button is polled while a page waits, in every mode: a press of one that does nothing in that mode is used up as well. In `PAGING_WAIT_TIMEOUT` a press of Menu, where a back screen is set, ends the wait: the page is cleared and the `print()` that waited returns at once, without the rest of its text. Until the console is gone every `write()` returns at once and shows nothing, also one that a subclass makes after its call to `ConsoleScreen::loop()`. The next `ConsoleScreen::loop()` builds the back screen and switches to it, after `_executeOnce()` where that has not run yet; if the back screen is not built, the console stays and shows text again.

A button, or a direction of the joystick, that is held as the wait begins or as it ends sends nothing more until it has been let go, the joystick until it has been at the center: a Down held through the wait is not repeated to `actionTaken()` once the page is turned. A page that waits in a `print()` made from outside `M1Shield.loop()`, as from `setup()`, knows only what the inputs were last read as: a button that went down since then, such as a Right held while the board resets, acts in the wait as a press ([Input Timing](M1Shield.md#input-timing)).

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

A held prompt shows no count and is not drawn again until the page is turned. A notification takes the place of the prompt while it shows, also when the page fills while it shows: the prompt is not drawn over it, and follows it with the count of that moment. A notification ends on time also while `print()` waits for a page to be turned, and the prompt comes back then.

### Paging Methods

```cpp
void setPagingMode(ConsolePagingMode mode);
void setPagingTimeout(uint16_t timeoutMs);
ConsolePagingMode getPagingMode() const;
uint16_t getPagingTimeout() const;
bool isWaitingForPaging() const;
bool isPagingWaiting() const;
void continuePaging();
```

- `setPagingMode()` sets the mode. A page that is waiting at that moment is turned at once for `PAGING_AUTO_CLEAR`, and otherwise waits on with a fresh timeout and the prompt of the new mode.
- `setPagingTimeout()` sets the timeout in milliseconds. It is a `uint16_t`: the longest timeout is 65535 ms, about 65 seconds.
- `getPagingMode()` and `getPagingTimeout()` return what is set.
- `isWaitingForPaging()` is `true` while a full page waits to be turned. `isPagingWaiting()` is the same and is kept for sketches written for 1.3.2, where it had that name.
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

- **It needs a back screen.** The console calls its own `actionTaken(BUTTON_MENU, 0, 0)` and switches to the screen that returns. With `ConsoleScreen::actionTaken()` that is the screen of [`setBackScreen()`](ContentScreen.md#back-navigation). Without one nothing happens, a warning is logged, and the console does not try again.
- **Any input cancels it.** A button, or a direction of the joystick, that reaches `actionTaken()` before the delay is over cancels the pending auto-forward for good. The auto-forward is over once its call to `actionTaken()` has returned, also where an override handled Menu itself and did not pass it on: the next input is the user's, and cancels a delay that `setAutoForward(true)` started again.
- **The progress bar counts the delay down.** It fills in twenty steps while the delay runs and is empty again when the auto-forward went ahead or was cancelled. A sketch that uses the bar keeps it: while the bar holds a value from `setProgressValue()`, the console leaves it as it is.
- **Switched on later, it counts from then.** `setAutoForward(true)` after `_executeOnce()` has returned starts the delay at that call: also after an input cancelled the auto-forward, and long after `_executeOnce()`. Called again while the delay runs, it does not put it back.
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

## Screen Methods

```cpp
bool open() override;
void loop() override;
Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
```

`ConsoleScreen` implements the methods `M1Shield` calls. A sketch does not call them; a derived class that overrides one calls the parent's as well.

- `open()` opens the screen as [`ContentScreen`](ContentScreen.md) does and starts the 100 ms before `_executeOnce()`.
- `loop()` services a waiting page, calls `_executeOnce()`, leads back where Menu ended a page wait, runs the auto-forward and then calls `ContentScreen::loop()`. An override calls `ConsoleScreen::loop()` first.
- `actionTaken()` cancels a pending auto-forward, gives the press to a waiting page, and otherwise handles Menu: **Menu goes to the back screen if one is set with [`setBackScreen()`](ContentScreen.md#back-navigation), and does nothing if none is.** No other button does anything on a console. An override passes on what it does not handle itself, `return ConsoleScreen::actionTaken(action, offsetX, offsetY);`, or paging by button, back navigation and the cancelling of the auto-forward stop working.

The footer shows `[M] Back` while a back screen is set and is empty otherwise, unless the sketch gave it labels. The notifications, alerts and confirmations of `ContentScreen` work on a console, but the console cannot draw again what they covered: the lines of text under them come back empty, a line they cut in part included, and the text around them stays. A message of one line covers no text on a display with a footer, and up to two lines at the bottom of a display without one. Output goes on at the cursor as before; on a display without a footer, a notification that is showing is drawn again over the text after each call that prints, so that what is printed onto its lines does not cover it.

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

## Protected Helpers for Subclasses

```cpp
uint16_t _getTextColor() const;
uint16_t _getTextBackground() const;
bool _hasTextBackground() const;
uint16_t _getConsoleBackground() const;
void _setPagingBlocking(bool blocking);
bool _isPagingBlocking() const;
bool _isAtLineStart() const;
uint16_t _getPageLines();

void _drawContent() override;
void _drawFooter() override;
void _restoreOverlayContent(uint16_t top, uint16_t height) override;
```

- The three color getters return the colors as they were set, before any conversion. `_getTextBackground()` is the color text is drawn on: the one given to `setTextColor(foreground, background)`, or the console background after `setTextColor(foreground)`. `_hasTextBackground()` tells the two apart. A subclass that prints a passage in colors of its own reads them first and sets them again afterwards, with the form of `setTextColor()` that `_hasTextBackground()` calls for.
- `_setPagingBlocking(false)` lets a subclass print a long text without stopping in a mode that waits: text that needs room on a full page turns it at once instead of holding the caller. `LoggerScreen` replays its history that way. `_isPagingBlocking()` returns the setting, `true` unless a subclass changed it: read it before the passage and set it again with `_setPagingBlocking()` when done, as `LoggerScreen` does.
- `_isAtLineStart()` tells whether the cursor stands at the start of a line, so that what is written next starts in its first column. A subclass that lays its text out by columns, as `LoggerScreen` does, writes `\n` first where it does not.
- `_getPageLines()` returns how many lines of text a page holds, laid out at the text size and on the display as text written now would be, with the room the paging prompt takes on a display without a footer left out. It is one at least: a fresh page takes its first line whatever its height. `LoggerScreen` counts with it how many of its lines one page shows.
- `_drawContent()`, `_drawFooter()` and `_restoreOverlayContent()` are the console's implementations of the hooks of [ContentScreen](ContentScreen.md). `_drawContent()` fills the content area with the console background and starts a fresh page. `_drawFooter()` draws the paging prompt while a page waits and the footer otherwise. `_restoreOverlayContent()` fills the rows it is given with the console background, from the top of the line of text the first of them lies in. A subclass that overrides one of them calls the console's.

## Notes

- **No text buffer**: The console draws characters and forgets them. It cannot scroll back, and anything that draws the content area again shows an empty console.
- **Blocking**: In a paging mode that waits, `write()` holds its caller while a full page waits. `PAGING_AUTO_CLEAR` never does.
- **Memory**: A `ConsoleScreen` object takes 103 bytes, as the compiler counts them, on the heap like every screen. Printing allocates nothing.
- **Speed**: Every `write()` call draws on every enabled display and pushes each one. A TFT shows what is drawn anyway; an OLED transfers its whole framebuffer on each push. A page that text turns, in `PAGING_AUTO_CLEAR` or after a wait, is cleared without a push and pushed once with that text, so no empty page is pushed before the text.
- **Several displays**: Lines, pages and the text size are laid out for the primary display, so that every display breaks them at the same characters. A display with a smaller content area shows the part of the page that fits it.
- **Small displays**: A console whose primary display is small draws size 1 on every display; a small display beside a larger primary draws the size of the primary. Without a footer, the prompt and the notifications take the bottom of the content area.

## Example

A console that lists numbers page by page and then moves on to a second console by itself. Menu on the second one leads back to the first.

```cpp
#include <new>
#include <M1Shield.h>
#include <ConsoleScreen.h>

// The provider of your panel; DisplayProvider.md lists them all
#include <Display_ST7789_320x240.h>
Display_ST7789_320x240 displayProvider;
// #include <Display_SSD1306.h>
// Display_SSD1306 displayProvider;

Screen *buildListing(void *context);
Screen *buildSummary(void *context);

// Prints 60 lines. A full page waits 3 seconds, or for a button
class ListingScreen : public ConsoleScreen {
protected:
    void _executeOnce() override {
        for (uint8_t line = 1; line <= 60; line++) {
            setTextColor(line % 10 == 0 ? 0xFFE0 : 0xFFFF); // Every tenth line in yellow
            print("Line ");
            println(line);
        }

        setTextColor(0x07E0);
        println(F("Done"));
    }

public:
    ListingScreen() : ConsoleScreen() {
        setTitleF(F("Listing"));
        setPagingMode(PAGING_WAIT_BOTH);
        setPagingTimeout(3000);

        setBackScreen(buildSummary); // Where Menu and the auto-forward lead
        setAutoForward(true, 5000);  // Five seconds after the last line
    }
};

// Shows the result. Menu leads back to the listing
class SummaryScreen : public ConsoleScreen {
protected:
    void _executeOnce() override {
        println(F("60 lines printed"));
        setTextColor(0x0000, 0x07FF); // Black on cyan
        println(F("Menu lists them again"));
    }

public:
    SummaryScreen() : ConsoleScreen() {
        setTitleF(F("Summary"));
        setPagingMode(PAGING_AUTO_CLEAR);
        setBackScreen(buildListing);
    }
};

Screen *buildListing(void *context) {
    return new (std::nothrow) ListingScreen();
}

Screen *buildSummary(void *context) {
    return new (std::nothrow) SummaryScreen();
}

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }

    if (!M1Shield.setScreen(new (std::nothrow) ListingScreen())) {
        Serial.println(F("Screen failed to open"));
    }
}

void loop() {
    M1Shield.loop();
}
```

## See Also

- [ContentScreen](ContentScreen.md) - the layout, the footer, notifications, dialogs and back navigation
- [Screen](Screen.md) - the lifecycle and the input flags
- [LoggerScreen](LoggerScreen.md) - a console that formats log lines
- [M1Shield](M1Shield.md) - `setScreen()` and the buttons
- [TextFileViewer](TextFileViewer.md) - for text that has to be paged back and forth
