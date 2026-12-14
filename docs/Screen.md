# Screen

`Screen` is the abstract base class of every screen of the UI. [M1Shield](M1Shield.md) shows one screen at a time: it draws it to every display, sends it the buttons and the joystick, calls its `loop()`, and deletes it when the next screen takes over. A sketch derives a class from `Screen` to draw the whole display itself, or from [ContentScreen](ContentScreen.md) to get a header, a footer and a progress bar around its content. It creates the object with `new (std::nothrow)` and hands it to `M1Shield.setScreen()`, after `M1Shield.begin(displayProvider)` has brought up the display.

`Screen.h` does not bring the Adafruit GFX Library into a build; `M1Shield.h`, which every sketch with a screen includes, does.

## Table of Contents

- [Constructor](#constructor)
- [Lifecycle](#lifecycle)
  - [virtual bool open()](#virtual-bool-open)
  - [virtual void close()](#virtual-void-close)
  - [bool isActive() const](#bool-isactive-const)
  - [virtual void loop() = 0](#virtual-void-loop--0)
- [Drawing](#drawing)
  - [virtual void _drawScreen() = 0](#virtual-void-_drawscreen--0)
  - [void refresh()](#void-refresh)
  - [Drawing a Part of the Screen](#drawing-a-part-of-the-screen)
  - [bool isSmallDisplay() const](#bool-issmalldisplay-const)
- [Input](#input)
  - [virtual Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) = 0](#virtual-screen-actiontakenactiontaken-action-int8_t-offsetx-int8_t-offsety--0)
  - [ActionTaken](#actiontaken)
  - [Repeats](#repeats)
- [Navigation](#navigation)
- [Title Management](#title-management)
- [Logging](#logging)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
Screen();
virtual ~Screen();
Screen(const Screen &) = delete;
Screen &operator=(const Screen &) = delete;
```

`Screen` has three pure virtual methods, `_drawScreen()`, `loop()` and `actionTaken()`, so only a class that implements them can be created. The constructor leaves the screen inactive and without a title, and gives it the logger `M1Shield` has at that moment (see [Logging](#logging)). The destructor frees the title. A screen cannot be copied or assigned.

A derived class names its parent's constructor in its initializer list:

```cpp
class SplashScreen : public Screen {
protected:
    void _drawScreen() override {
        Adafruit_GFX &gfx = M1Shield.getGFX();

        gfx.fillScreen(M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setTextSize(isSmallDisplay() ? 1 : 2);
        gfx.setCursor(4, 4);
        gfx.print(F("TRS-80 Model I"));
    }

public:
    SplashScreen() : Screen() {
        setTitleF(F("Splash"));
    }

    void loop() override {}

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        return nullptr; // Stay on this screen
    }
};

void showSplash() {
    // Created where it is handed over: M1Shield owns the screen from here on
    if (!M1Shield.setScreen(new (std::nothrow) SplashScreen())) {
        Serial.println(F("Screen failed to open"));
    }
}
```

Create a screen with `new (std::nothrow)` at the place where it is handed to `M1Shield`, never as a global object and never in the initializer of a global pointer. Both run before `setup()`, when `M1Shield` has neither a display nor a logger, and `M1Shield` deletes each screen it is given once the next one takes over. One that does not lie on the heap, a global or a local object, is taken with an error in the log and never deleted, which a global one survives; a local one of `setup()` is gone once `setup()` returns ([M1Shield](M1Shield.md#bool-setscreenscreen-screen)). `new (std::nothrow)` returns `nullptr` when there is no memory for the screen, and `setScreen()` refuses a `nullptr` with `false`.

## Lifecycle

`M1Shield` calls `open()`, `close()` and `loop()`; a sketch overrides them and does not call them itself. When a screen takes over, the screen before it is closed and deleted first, and then the new one is opened. From then on every `M1Shield.loop()` calls `actionTaken()`, if there is input, and then `loop()`.

### `virtual bool open()`

Activates the screen and draws it: `isActive()` is `true` from here on, and `_drawScreen()` runs once for every enabled [render target](RenderTarget.md), each of which is then pushed to its display. A screen that is active already is not drawn again. `Screen::open()` always returns `true`.

Override it to prepare what the screen needs while it is shown. Call the parent's `open()` first and pass a `false` from it on. Return `false` yourself when the screen cannot do what it was created for. Only `Screen::open()` makes a screen active: an override that returns `true` without it leaves a screen that draws nothing and takes no input, and `M1Shield` logs one error, `M1Shield: setScreen(): screen '...' is not active; its open() has to call the open() of its parent class first` (`loop()` in place of `setScreen()` where the switch is made there). The screen is left as it is.

`M1Shield` does not delete a screen whose `open()` returned `false`, and it cannot go back, because the screen before it is gone. The screen stays the current one: `M1Shield` activates and draws it as it is, logs an error, and goes on sending it input, so that it can be left again. When `setScreen()` was called from the sketch, it returns that `false`.

### `virtual void close()`

Deactivates the screen: `isActive()` is `false` afterwards. `M1Shield` calls it right before it deletes the screen. Override it to give back what `open()` took, and call the parent's `close()` last.

### `bool isActive() const`

Returns `true` between `open()` and `close()`. A screen that is not active is not on the display: `refresh()` does nothing for it, and neither do the drawing methods of the classes derived from `Screen`.

### `virtual void loop() = 0`

`M1Shield.loop()` calls it once in every pass while the screen is the current one, after `actionTaken()` when that pass had input. There is no fixed rate: it runs as often as the sketch's `loop()` comes around. The buttons are only read between two calls, so do not wait in it.

A class that derives from [ContentScreen](ContentScreen.md) or one of its subclasses calls the parent's `loop()` first, because those do their own work there.

```cpp
// Shows a message and moves on to the splash screen after three seconds
class NoticeScreen : public Screen {
private:
    unsigned long _openedAt;

protected:
    void _drawScreen() override {
        Adafruit_GFX &gfx = M1Shield.getGFX();

        gfx.fillScreen(M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setTextSize(1);
        gfx.setCursor(4, 4);
        gfx.print(F("Bus released"));
    }

public:
    NoticeScreen() : Screen(), _openedAt(0) {}

    bool open() override {
        if (!Screen::open()) { // Parent first: activates and draws
            return false;
        }
        _openedAt = millis();
        M1Shield.setLEDColor(COLOR_BLUE); // Lit while this screen is shown
        return true;
    }

    void close() override {
        M1Shield.setLEDColor(COLOR_OFF);
        Screen::close(); // Parent last
    }

    void loop() override {
        if (millis() - _openedAt >= 3000) {
            _openedAt = millis(); // Without memory for the next screen, try again in three seconds

            // Takes over once this loop() has returned; this screen is deleted then
            M1Shield.setScreen(new (std::nothrow) SplashScreen());
        }
    }

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        return nullptr;
    }
};
```

## Drawing

### `virtual void _drawScreen() = 0`

Protected. Draws the whole screen on the display that is being drawn. `open()` and `refresh()` call it once for every enabled render target and push each one afterwards, so it does not call `M1Shield.display()` itself.

During each call `M1Shield.getGFX()`, `getScreenWidth()`, `getScreenHeight()`, `convertColor()` and `isMonochrome()` answer for the target of that call. Ask them inside `_drawScreen()` every time, and do not keep an answer in a member: with a second display the next call is for another size. Pass every color as RGB565 through `M1Shield.convertColor()`. The method can run several times in a row, so it only draws and changes nothing.

### `void refresh()`

Draws the whole screen again: `_drawScreen()` for every enabled render target, each of which is pushed. It does nothing while the screen is not active. Call it after a change that affects all of the screen.

Called inside a render pass, from the function given to `M1Shield.renderAll()`, it draws on the target of that pass alone and pushes nothing: the pass that is running pushes the frame when it has drawn the rest of it, as with `M1Shield.display()` at its end.

### Drawing a Part of the Screen

To change a part of the screen from `loop()` or `actionTaken()`, run the drawing in [`M1Shield.renderAll()`](M1Shield.md#void-renderalldrawfn-draw) and end it with `M1Shield.display()`. The drawing then reaches every display, and a buffered display such as an OLED shows it.

```cpp
class ClockScreen : public Screen {
private:
    unsigned long _seconds;

    // Draws the time on the display that is being drawn
    void _drawTime() {
        Adafruit_GFX &gfx = M1Shield.getGFX(); // Resolved for each display

        gfx.fillRect(0, 0, M1Shield.getScreenWidth(), 8, M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setTextSize(1);
        gfx.setCursor(0, 0);
        gfx.print(_seconds);
    }

protected:
    void _drawScreen() override {
        M1Shield.getGFX().fillScreen(M1Shield.convertColor(0x0000));
        _drawTime();
    }

public:
    ClockScreen() : Screen(), _seconds(0) {}

    void loop() override {
        if (millis() / 1000 != _seconds) {
            _seconds = millis() / 1000;
            M1Shield.renderAll([this] {
                _drawTime();
                M1Shield.display(); // Pushes the display that was just drawn
            });
        }
    }

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        return nullptr;
    }
};
```

Drawing through `M1Shield.getGFX()` without `renderAll()` reaches the primary display only, and a buffered display shows nothing of it until `M1Shield.display()` is called.

### `bool isSmallDisplay() const`

Returns `true` when the width or the height of the display is 128 pixels or less, as on a 128x64 OLED and on a 160x128 ST7735. The screens of the library use it to choose a layout: a small display gets text of size 1 and no footer, except under a `ButtonScreen`, which keeps its bar of buttons. It answers for the render target that is being drawn and for the primary display otherwise. Without a display the size is 0 by 0, and the answer is `true`.

## Input

### `virtual Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) = 0`

`M1Shield.loop()` calls it once in every pass that has a press of a button, a repeat of a held one or a direction of the joystick, with all of them combined in `action`.

**Parameters:**

- `action`: one or more of the [`ActionTaken`](#actiontaken) flags. Test them with `&`: `action & BUTTON_MENU`.
- `offsetX`, `offsetY`: where the joystick stands relative to its center, from -127 to 127. X grows to the right and Y grows downward. Both are 0 while the joystick is not active. They are not coordinates on the display.

**Returns:** `nullptr` to stay on this screen, or the screen to switch to; see [Navigation](#navigation).

```cpp
class InputScreen : public Screen {
protected:
    void _drawScreen() override {
        M1Shield.getGFX().fillScreen(M1Shield.convertColor(0x0000));
    }

public:
    InputScreen() : Screen() {}

    void loop() override {}

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_SELECT) {
            M1Shield.setLEDColor(COLOR_GREEN); // Once per press
        }

        if (action & LEFT_ANY) {
            M1Shield.setLEDColor(COLOR_BLUE); // Left button, or the joystick to the left
        }

        // Either of the two buttons
        if (action & (BUTTON_UP | BUTTON_DOWN)) {
            M1Shield.setLEDColor(COLOR_YELLOW);
        }

        // Both in the same call
        if ((action & (BUTTON_UP | BUTTON_DOWN)) == (BUTTON_UP | BUTTON_DOWN)) {
            M1Shield.setLEDColor(COLOR_WHITE);
        }

        if (action & JOYSTICK_ANY) {
            Serial.print(offsetX); // How far the stick is out
            Serial.print(' ');
            Serial.println(offsetY);
        }

        return nullptr;
    }
};
```

Two buttons arrive in one call only when both presses are found in the same pass of `M1Shield.loop()`. Buttons that are pressed a moment apart arrive in two calls, so do not build on combinations.

### `ActionTaken`

`enum ActionTaken : uint16_t` has one bit for each input, so that several can be reported together.

| Flag                  | Value | Sent for                           |
| --------------------- | ----- | ---------------------------------- |
| `NONE`                | 0     | Nothing; `M1Shield` never sends it |
| `JOYSTICK_LEFT`       | 1     | Joystick to the left               |
| `JOYSTICK_RIGHT`      | 2     | Joystick to the right              |
| `JOYSTICK_UP`         | 4     | Joystick up                        |
| `JOYSTICK_DOWN`       | 8     | Joystick down                      |
| `JOYSTICK_UP_LEFT`    | 16    | Joystick diagonally up and left    |
| `JOYSTICK_UP_RIGHT`   | 32    | Joystick diagonally up and right   |
| `JOYSTICK_DOWN_LEFT`  | 64    | Joystick diagonally down and left  |
| `JOYSTICK_DOWN_RIGHT` | 128   | Joystick diagonally down and right |
| `BUTTON_MENU`         | 256   | Menu button                        |
| `BUTTON_LEFT`         | 512   | Left button                        |
| `BUTTON_RIGHT`        | 1024  | Right button                       |
| `BUTTON_UP`           | 2048  | Up button                          |
| `BUTTON_DOWN`         | 4096  | Down button                        |
| `BUTTON_JOYSTICK`     | 8192  | Push button of the joystick        |
| `BUTTON_SELECT`       | 16384 | Select button                      |

The joystick flags and `BUTTON_JOYSTICK` are only sent after `M1Shield.activateJoystick()`. A call carries at most one joystick flag: a diagonal is a flag of its own, not two flags.

The masks combine flags for a test with `&`:

| Mask                 | Flags it holds                                                               |
| -------------------- | ---------------------------------------------------------------------------- |
| `JOYSTICK_ANY`       | The eight joystick directions                                                |
| `BUTTON_ANY`         | The seven buttons                                                            |
| `BUTTON_DIRECTIONAL` | `BUTTON_LEFT`, `BUTTON_RIGHT`, `BUTTON_UP`, `BUTTON_DOWN`                    |
| `LEFT_ANY`           | `BUTTON_LEFT`, `JOYSTICK_LEFT`, `JOYSTICK_UP_LEFT`, `JOYSTICK_DOWN_LEFT`     |
| `RIGHT_ANY`          | `BUTTON_RIGHT`, `JOYSTICK_RIGHT`, `JOYSTICK_UP_RIGHT`, `JOYSTICK_DOWN_RIGHT` |
| `UP_ANY`             | `BUTTON_UP`, `JOYSTICK_UP`, `JOYSTICK_UP_LEFT`, `JOYSTICK_UP_RIGHT`          |
| `DOWN_ANY`           | `BUTTON_DOWN`, `JOYSTICK_DOWN`, `JOYSTICK_DOWN_LEFT`, `JOYSTICK_DOWN_RIGHT`  |

A diagonal of the joystick is in two of the direction masks: `JOYSTICK_UP_LEFT` answers both `UP_ANY` and `LEFT_ANY`.

### Repeats

Left, Right, Up and Down and the directions of the joystick repeat while they are held: `actionTaken()` is called for the press, again after 400 ms and then every 120 ms. A repeat looks exactly like a press, so a held Down scrolls a list. Menu, Select and the push button of the joystick are sent once per press, however long they are held: what has to happen once belongs on one of them.

A button or a direction that is still held when a screen takes over sends nothing to that screen until it has been let go and is pressed again. A screen opened from outside `M1Shield.loop()`, by a `setScreen()` in `setup()` or after sketch code that blocks, is the exception for one that went down since the inputs were last read, such as a button held while the board resets: that one reaches it as a press. [Input Timing](M1Shield.md#input-timing) says how a sketch avoids it, and has the debounce and the other rules.

## Navigation

What `actionTaken()` returns decides which screen is shown next:

- **`nullptr`**: this screen stays. It is the value to return for that. `M1Shield` also ignores `this`, a request for the screen that is current already.
- **A new screen**: `M1Shield` takes ownership of it. As soon as `actionTaken()` has returned, it closes and deletes the current screen and then opens the new one.

```cpp
class SecondScreen : public Screen {
protected:
    void _drawScreen() override {
        M1Shield.getGFX().fillScreen(M1Shield.convertColor(0x001F));
    }

public:
    SecondScreen() : Screen() {}

    void loop() override {}

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        return nullptr;
    }
};

class FirstScreen : public Screen {
protected:
    void _drawScreen() override {
        M1Shield.getGFX().fillScreen(M1Shield.convertColor(0xF800));
    }

public:
    FirstScreen() : Screen() {}

    void loop() override {}

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_SELECT) {
            // Without memory this is nullptr, and the screen stays
            return new (std::nothrow) SecondScreen();
        }
        return nullptr;
    }
};
```

Rules that follow from the ownership:

- **Return only a screen that was just created with `new`.** `M1Shield` deletes the screen it is given once the next one takes over. A pointer to a global or a local object must not be returned: it is taken with an error in the log and never deleted, and a local object is gone once its function has returned ([M1Shield](M1Shield.md#bool-setscreenscreen-screen)).
- **There is no way back to a screen that was left.** It has been deleted. To go back, create it again: `return new (std::nothrow) MainMenu();`. The screens derived from `ContentScreen` take a function that does this, see [Back Navigation](ContentScreen.md#back-navigation).
- **`M1Shield.setScreen()` from inside a screen is deferred.** Called from `actionTaken()`, `loop()`, `open()` or `close()`, or from the destructor of a screen that `M1Shield` deletes, it returns `true` at once and the switch happens when `M1Shield`'s call into the screen has returned. The screen is whole until then and can go on using its members. Of several requests the last one wins, a screen returned from `actionTaken()` included; the others are deleted without having been opened, each with an info line in the log that names it and the screen asked for after it.
- **A screen that fails to open stays.** See [`open()`](#virtual-bool-open).

[Screen Management](M1Shield.md#screen-management) describes `setScreen()` and `getScreen()` from the side of the sketch.

## Title Management

```cpp
void setTitle(const char *title);
void setTitle(String title);
void setTitleF(const __FlashStringHelper *title);
void clearTitle();
const char *getTitle() const;
```

A screen can have a title. `Screen` only stores it; [ContentScreen](ContentScreen.md#header) shows it in its header, and the log lines of `M1Shield` and of the screens name a screen by it.

- `setTitle()` keeps a copy of the text on the heap. `nullptr` and an empty text clear the title. The `String` form takes the text of an Arduino `String`, so that a title can be built at run time. A `String` without text, as one that found no memory or one made from `nullptr`, which the board cannot tell apart, clears the title as `nullptr` does, and an error in the log says that a `String` argument has no text, while 800 bytes are free between the heap and the stack.
- `setTitleF()` takes a text from flash: `setTitleF(F("Settings"))`. It is read from flash straight into the copy that is kept. That copy is in RAM as well; the gain is that the sketch holds no second copy there.
- `clearTitle()` frees the title.
- `getTitle()` returns the stored text, or `nullptr` when there is none. The pointer is valid until the title is set or cleared again.

Setting a title does not draw anything. Call `refresh()` when the screen is open and shows its title. Without memory for the copy the screen keeps the title it had, and an error is logged.

```cpp
void nameScreen(Screen &screen, uint8_t drive) {
    screen.setTitle("Drive");                // A text from RAM
    screen.setTitleF(F("Drive"));            // The same from flash
    screen.setTitle(String("Drive ") + drive); // Built at run time

    const char *title = screen.getTitle();
    if (title != nullptr) {
        Serial.println(title);
    }
}
```

## Logging

```cpp
void setLogger(ILogger &logger);
ILogger *getLogger() const;

const char *_logName() const;
void _logAllocFailure(const __FlashStringHelper *format) const;
void _logAllocFailure(const __FlashStringHelper *format, int index) const;
```

A screen logs through an [ILogger](ILogger.md), and logs nothing when it has none. `getLogger()` returns the logger, or `nullptr`. A screen gets its logger in one of these ways:

- At construction it takes the logger `M1Shield` has at that moment. Call `M1Shield.setLogger()` before the first screen is created, so that what the constructors log is not lost.
- A screen that still has none when it is passed to `M1Shield.setScreen()` is given the logger of `M1Shield` there. The current screen, if it has none, is given it when `M1Shield.setLogger()` is called.
- `setLogger()` gives the screen a logger of its own, which replaces the one it has.

The screen keeps a pointer to the logger and does not own it: the logger has to exist for as long as the screen does. Declare it as a global of the sketch.

For a derived class, protected:

- `_logName()` returns the name the log lines of the library carry for a screen: its [title](#title-management), or `Unknown` while it has none.
- `_logAllocFailure()` logs an error for an allocation that failed, and does nothing without a logger. `format` is a text in flash with a `%s` for that name, as in `_logAllocFailure(F("PlotScreen[%s]: open(): cannot allocate the samples"))`. The second form takes a format that also has a `%d` behind the name, for `index`: the item of several that found no memory, or how many items did not. The line is skipped while less than `ALLOC_FAILURE_LOG_STACK` (800) bytes are free between the heap and the stack, because the frames of a log line would then reach into the heap; the skipped lines are counted, and the next line that has room is preceded by `utils: canLogAllocFailure(): lines about a failed allocation skipped for want of memory: N`. It is a call that tests for a logger inside: where the format is chosen at run time, as by `?:`, put the call behind `if (ILogger::isSet(getLogger()))`, or a large sketch without a logger keeps every text it may pass.

```cpp
SerialLogger logger;

void showSplashWithLog() {
    M1Shield.setLogger(logger); // Before the screen is created
    M1Shield.setScreen(new (std::nothrow) SplashScreen());
}
```

## Notes

- **Ownership**: `M1Shield` owns the current screen and deletes it when the next one takes over. There is one screen at a time, on the heap. The outgoing screen is deleted before the new one is opened, so what a screen allocates in `open()` does not have to fit beside the screen before it; what it allocates in its constructor does.
- **Memory**: A `Screen` object by itself takes 7 bytes, as the compiler counts them; the classes derived from it add their own members. A title takes its length plus one byte on the heap.
- **Time**: `loop()`, `actionTaken()` and `_drawScreen()` run inside `M1Shield.loop()`. While one of them runs, no button is read and nothing else is drawn.
- **Several displays**: With more than one render target, `_drawScreen()` runs once for each of them on every `open()` and `refresh()`.
- **Not from an interrupt**: Call the methods of a screen from `setup()`, `loop()` and the screen itself.

## Example

Counts up once a second and draws only the count again. Up and Down change the count and repeat while they are held; Menu starts a new counter at 0.

```cpp
#include <new>
#include <M1Shield.h>

// The provider of your panel; DisplayProvider.md lists them all
#include <Display_ST7789_320x240.h>
Display_ST7789_320x240 displayProvider;
// #include <Display_SSD1306.h>
// Display_SSD1306 displayProvider;

class CounterScreen : public Screen {
private:
    int16_t _count;
    unsigned long _lastTick;

    // Draws the count on the display that is being drawn
    void _drawCount() {
        Adafruit_GFX &gfx = M1Shield.getGFX(); // Resolved for each display
        const uint8_t size = isSmallDisplay() ? 2 : 4;

        gfx.fillRect(0, 20, M1Shield.getScreenWidth(), 8 * size, M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFE0));
        gfx.setTextSize(size);
        gfx.setCursor(4, 20);
        gfx.print(_count);
    }

    // Changes the count and draws it again on every display
    void _setCount(int16_t count) {
        _count = count;
        M1Shield.renderAll([this] {
            _drawCount();
            M1Shield.display(); // Pushes the display that was just drawn
        });
    }

protected:
    void _drawScreen() override {
        Adafruit_GFX &gfx = M1Shield.getGFX();

        gfx.fillScreen(M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setTextSize(1);
        gfx.setCursor(4, 4);
        gfx.print(getTitle());
        _drawCount();
    }

public:
    explicit CounterScreen(int16_t start) : Screen(), _count(start), _lastTick(0) {
        setTitleF(F("Counter"));
    }

    bool open() override {
        if (!Screen::open()) {
            return false;
        }
        _lastTick = millis();
        return true;
    }

    void loop() override {
        if (millis() - _lastTick >= 1000) {
            _lastTick += 1000;
            _setCount(_count + 1);
        }
    }

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_MENU) {
            // M1Shield deletes this screen once actionTaken() has returned
            return new (std::nothrow) CounterScreen(0);
        }

        if (action & UP_ANY) {
            _setCount(_count + 10); // Again and again while Up is held
        } else if (action & DOWN_ANY) {
            _setCount(_count - 10);
        }

        return nullptr; // Stay on this screen
    }
};

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }

    M1Shield.activateJoystick(); // The stick counts like Up and Down

    if (!M1Shield.setScreen(new (std::nothrow) CounterScreen(0))) {
        Serial.println(F("Screen failed to open"));
    }
}

void loop() {
    M1Shield.loop();
}
```

## See Also

- [M1Shield](M1Shield.md) - `setScreen()`, the input timing and `renderAll()`
- [ContentScreen](ContentScreen.md) - a screen with header, footer, progress bar, notifications and dialogs
- [MenuScreen](MenuScreen.md) - a list of items to choose from
- [ConsoleScreen](ConsoleScreen.md) - text output like a terminal
- [RenderTarget](RenderTarget.md) - what a screen is drawn to, and the rule behind `isSmallDisplay()`
- [DisplayProvider](DisplayProvider.md) - the panels and how their colors are converted
- [ILogger](ILogger.md) - what `setLogger()` takes
