# M1Shield

`M1Shield` is the object for the hardware on the shield: the display, the buttons and the joystick, the RGB LED and the activity LED, the buzzer, the cassette lines and the SD card slot. It also holds the current [screen](Screen.md) and the [render targets](RenderTarget.md) the UI is drawn to. A sketch does not create one: `M1Shield.h` declares the global object `M1Shield`. In `setup()`, call `M1Shield.setLogger()` first if you want to read what `begin()` reports, which is optional, then `M1Shield.begin(displayProvider)`, before the other methods. Call `M1Shield.loop()` in every pass of `loop()` in a sketch that sets a screen, or that takes the bus with `Model1.activateTestSignal()` and shows it on the activity LED. A sketch that only reads the buttons through the `is...Pressed()` and `was...Pressed()` methods, drives the RGB LED or uses the cassette lines works without it.

> **Warning:** CR1 and CR2, the cassette remote lines, can be connected to each other inside the Model I. Two outputs on them can damage the Arduino. Read [Cassette Interface](#cassette-interface) before you call `setCR1Mode()` or `setCR2Mode()`.

## Table of Contents

- [Global Instance](#global-instance)
- [Initialization](#initialization)
  - [bool begin()](#bool-begin)
  - [bool begin(DisplayProvider &provider)](#bool-begindisplayprovider-provider)
- [Logging](#logging)
- [Display Management](#display-management)
  - [Display Access](#display-access)
  - [Display Update](#display-update)
  - [Color Conversion](#color-conversion)
- [Render Targets](#render-targets)
  - [RenderManager &getRenderManager()](#rendermanager-getrendermanager)
  - [bool addDisplay(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst = -1)](#bool-adddisplaydisplayrendertarget-target-int8_t-cs-int8_t-dc-int8_t-rst---1)
  - [void renderAll(DrawFn draw)](#void-renderalldrawfn-draw)
- [Screen Management](#screen-management)
  - [bool setScreen(Screen *screen)](#bool-setscreenscreen-screen)
  - [Screen *getScreen() const](#screen-getscreen-const)
  - [void loop()](#void-loop)
- [Input Handling](#input-handling)
  - [Button Input](#button-input)
  - [Joystick Input](#joystick-input)
  - [Input Timing](#input-timing)
  - [Input Kernel](#input-kernel)
- [LED Control](#led-control)
  - [RGB LED](#rgb-led)
  - [LED Intensity and the Model1 Refresh Timers](#led-intensity-and-the-model1-refresh-timers)
  - [Activity LED](#activity-led)
- [Buzzer](#buzzer)
- [Cassette Interface](#cassette-interface)
  - [CR1 and CR2 Can Be Connected](#cr1-and-cr2-can-be-connected)
  - [Pin Assignments](#pin-assignments)
  - [Cassette Remote Lines](#cassette-remote-lines)
  - [Cassette Audio Lines](#cassette-audio-lines)
  - [Connecting the Cassette Lines](#connecting-the-cassette-lines)
- [SD Card](#sd-card)
  - [bool isSDCardInserted() const](#bool-issdcardinserted-const)
  - [SDCardStatus getSDCardStatus() const](#sdcardstatus-getsdcardstatus-const)
  - [uint8_t getSDCardSelectPin() const](#uint8_t-getsdcardselectpin-const)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Global Instance

```cpp
extern M1ShieldClass M1Shield;
```

`M1Shield` is the object of the class `M1ShieldClass` that the library defines. The class cannot be copied or assigned. Do not create a second object: the screens of the library draw and log through the global one, and on the board the class has no destructor, as the global is never destroyed, so a second object that went out of scope would not free its screen or its panel. Its constructor touches no pin; `begin()` sets the hardware up.

`M1Shield.h` includes `Adafruit_GFX.h`, `M1Version.h`, `Screen.h`, `DisplayProvider.h`, `RenderManager.h`, `DisplayRenderTarget.h`, `ILogger.h` and `InputKernel.h`, so a sketch that includes it has their names as well. Including it brings the Adafruit GFX Library, with BusIO, Wire and SPI, into the build, and with it the display code and the screens of the library; a sketch that uses only `Model1` does not include it and compiles none of that ([Compatibility](Compatibility.md#dependencies)). The header of the display provider is included separately.

## Initialization

### `bool begin()`

Sets up the hardware that does not depend on a display and returns `true`:

- the activity LED pin as an output, LED off
- the three pins of the RGB LED as outputs, LED off
- the pins of Menu, Select, Left, Right, Down, Up and the joystick button as inputs with pull-up, so that a pressed button reads LOW
- the two axis pins of the joystick as inputs
- the buzzer pin as an output
- the chip select pin of the SD card, 49, as an output at HIGH, so that the card is deselected before a panel shares SCK and MOSI with it. The level is set before the direction, so the pin never drives LOW.

The display and the cassette pins are not touched, and the SD card is not mounted.

This is the library's standard no-argument initialization entry point. It is always safe to call, and shared setup added here in future releases reaches existing sketches without changing their call sites. It does not initialize the display: use `begin(DisplayProvider &)` for that, which calls this first. No `USE_...` define selects a panel; the provider object does.

### `bool begin(DisplayProvider &provider)`

Calls `begin()`, then brings up the panel of the [display provider](DisplayProvider.md) on the display pins of the shield (chip select 9, data/command 8, reset 38) and registers it as the primary [render target](#render-targets). The reset line is held low for 50 ms and released for 50 ms before the provider creates the panel. The panel is then filled in the background of the screens, black, and pushed, so that until the first screen draws it shows neither the noise of its memory after power-up nor the picture of the run before a reset.

The provider is not copied and not owned. It has to exist for as long as the shield draws through it, so declare it as a global of the sketch.

```cpp
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>

Display_ST7789_320x240 displayProvider;

void setup()
{
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }
}

void loop()
{
    M1Shield.loop();
}
```

Returns `true` when the panel was created and registered as the primary render target. Returns `false` when the panel could not be created (no memory for its driver, a driver whose own `begin()` reports a failure, or an SSD1306 or SH1106 on I2C that does not answer at its address) or could not be registered (no memory, eight render targets registered already, or a provider that an added render target draws through already: each panel needs a provider of its own). Given again the provider of the panel it replaces, it is taken. One error line in the log then names the provider and the reason, and ends in the version of the library, `; library ` followed by `M1_VERSION_STRING`, so that the log of a display that did not come up says which copy of the library wrote it; no line reports success. The lines for a render target that could not be allocated and for a panel that could not be created, which may have found no memory for its driver or its framebuffer, are lines about a failed allocation: while less than 800 bytes are free between the heap and the stack they are skipped and counted, and the next such line that has room comes behind the count.

The drivers of the color TFT panels cannot tell whether a panel is connected: with such a provider the result is `true` also when nothing is wired to the display pins. The same holds for an SSD1306 or SH1106 on SPI.

After a `false` the shield has no display. Buttons, joystick, LEDs and buzzer work as after `begin()`. `isDisplayInitialized()` is `false`, and `getGFX()` and `getDisplayProvider()` hand out stand-ins that draw nothing (see [Display Access](#display-access)).

Calling `begin(provider)` again replaces the primary panel. The panel that was registered before is given up first, also when the new one then fails: creating a panel resets the one on the display pins. The new panel becomes target 0 again, in front of the targets that were registered in the meantime. Given another provider than before, the call does not free the driver of the earlier one: that provider is an object of the sketch and keeps its driver, for an OLED with its framebuffer of 1024 bytes, until the sketch calls its `destroy()`. The same provider given again frees and creates its own driver.

## Logging

```cpp
void setLogger(ILogger &logger);
ILogger *getLogger() const;
```

`setLogger()` attaches a logger, and `getLogger()` returns it, or `nullptr` when there is none. Without a logger nothing is reported: a `begin(provider)` or an `addDisplay()` that fails only returns `false`. Set the logger before `begin(provider)` to read why a panel did not come up, with the version of the library, and the line of a `begin(provider)` that succeeds: `M1Shield: begin(): display '...' initialized (320x240), library ` followed by `M1_VERSION_STRING`, the version of the library. Any [ILogger](ILogger.md) works: `SerialLogger`, `SDCardLogger`, the adapter of a `LoggerScreen`, `*screen->asLogger()` once it has been tested for `nullptr` (see [ILogger Compatibility](LoggerScreen.md#ilogger-compatibility)), or a `CompositeLogger` that passes each line on to several.

A screen takes the logger of `M1Shield` when it has none of its own: at its construction, when it is passed to `setScreen()`, and, for the screen that is active at that moment, when `setLogger()` is called. A screen that already has a logger keeps it. `Model1` has its own `setLogger()`; the logger of `M1Shield` does not reach it.

```cpp
#include <M1Shield.h>
#include <SerialLogger.h>

SerialLogger logger;

void setup() {
    Serial.begin(115200);
    M1Shield.setLogger(logger);
    M1Shield.begin();
}

void loop() {
    M1Shield.loop();
}
```

## Display Management

The panel is chosen by the provider passed to `begin(provider)`; [DisplayProvider](DisplayProvider.md#available-providers) lists the providers that come with the library. The methods of this section answer for the active render target: inside [`renderAll()`](#void-renderalldrawfn-draw) that is the target being drawn, everywhere else the primary one, target 0. With no target registered, as after `getRenderManager().clearRenderTargets()`, they answer for the panel of `begin(provider)`, and `display()` pushes it.

### Display Access

```cpp
bool isDisplayInitialized() const;
Adafruit_GFX &getGFX();
DisplayProvider &getDisplayProvider() const;
uint16_t getScreenWidth() const;
uint16_t getScreenHeight() const;
```

- `isDisplayInitialized()` is `true` when the active target reports a width and a height above 0, as it does after a `begin(provider)` that returned `true`. It is `false` before `begin(provider)` and after one that returned `false`, as long as no other render target was registered either.
- `getGFX()` returns the `Adafruit_GFX` to draw with.
- `getDisplayProvider()` returns the provider of the active target. When that target is not a display panel, it returns the provider of the primary panel of `begin(provider)`, which is the one given there unless the panel was given another with `setDisplayProvider()`, or the stand-in below when there is none.
- `getScreenWidth()` and `getScreenHeight()` return the size of the active target in pixels, as the panel is oriented. Without a display both are 0.

`getGFX()` and `getDisplayProvider()` are safe to call without a display, that is, before `begin(provider)` and after one that returned `false`. `getGFX()` then returns a graphics context of 0 by 0 pixels: everything drawn to it is clipped away, and its `width()` and `height()` are 0. `getDisplayProvider()` returns a provider named `"None"` that reports 0 by 0 pixels, whose `create()` and `display()` return `false` and whose `getGFX()` is that same empty context. The first such call with a logger attached, or the first [`display()`](#display-update) without a render target, logs one error; later ones are silent.

### Display Update

```cpp
bool display();
```

Pushes what was drawn to the panel. A color TFT shows every drawing call at once, and `display()` only reports that the panel has a driver. An SSD1306 or SH1106 draws into a framebuffer in RAM and shows nothing until `display()` has transferred it (see [Monochrome Panels](DisplayProvider.md#monochrome-panels)).

Inside `renderAll()` it pushes only the target being drawn. Outside it pushes every enabled render target, also those behind one that failed, and returns `true` when none of them failed. When one failed it returns `false` and logs an error that names the first that failed, at every such call: `M1Shield: display(): cannot update render target 'ST7789 320x240'`. A target that fails inside `renderAll()`, where the screens push on every pass, is logged once in the life of the sketch: `M1Shield: display(): cannot update render target 'ST7789 320x240' in a render pass; further failures in a render pass are not logged`. With no render target registered it pushes the panel of `begin(provider)` that was taken out of the registry, the one `getGFX()` draws on then, and returns what that push returns. Without such a panel it returns `false` and logs the error of a missing display, once in the life of the sketch and only when `getGFX()` or `getDisplayProvider()` has not logged it before (see [Display Access](#display-access)).

`Screen::open()` and `Screen::refresh()` draw the screen to every enabled target and push each one. Code that draws through `getGFX()` on its own has to call `display()` when it is done:

```cpp
void drawReady() {
    Adafruit_GFX &gfx = M1Shield.getGFX();

    gfx.fillRect(10, 10, 100, 30, M1Shield.convertColor(0xFFFF));
    gfx.setTextColor(M1Shield.convertColor(0x0000));
    gfx.setCursor(15, 20);
    gfx.print(F("Ready"));

    M1Shield.display(); // An OLED shows nothing before this
}
```

Called like this, outside a screen, the drawing reaches the primary target only. [`renderAll()`](#void-renderalldrawfn-draw) takes it to every target.

### Color Conversion

```cpp
uint16_t convertColor(uint16_t color) const;
bool isMonochrome() const;
```

`convertColor()` turns a 16-bit RGB565 color (`0x0000` black, `0xFFFF` white, `0xF800` red, `0x07E0` green, `0x001F` blue) into the value the active target draws with. The color TFT providers return it unchanged. The monochrome providers return the driver's value for a lit or an unlit pixel; [Color Conversion](DisplayProvider.md#color-conversion) has the rule. Without a display the color comes back unchanged. Pass every color through it, so that the same drawing code works on each panel.

`isMonochrome()` is `true` when the active target only has lit and unlit pixels, as the SSD1306 and the SH1106 do, and `false` without a display.

## Render Targets

`begin(provider)` wraps the display provider in a [DisplayRenderTarget](DisplayRenderTarget.md) and registers it as the primary render target. `getGFX()`, `getScreenWidth()`, `getScreenHeight()`, `convertColor()`, `isMonochrome()`, `getDisplayProvider()` and `isDisplayInitialized()` resolve to whichever target is being drawn, so `renderAll()` can run one drawing operation across every enabled target without the drawing code changing.

### `RenderManager &getRenderManager()`

Returns the [RenderManager](RenderManager.md) of the shield, the registry of its render targets. Its `addRenderTarget()` neither checks pins nor calls `begin()` on a target: use it for a target that manages itself, such as a serial mirror, and `addDisplay()` for a display panel. The number of registered targets, the primary panel included, is `M1Shield.getRenderManager().getRenderTargetCount()`.

### `bool addDisplay(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst = -1)`

Brings up an additional panel on its own pins and registers it behind the targets there are, so that the UI is drawn to it as well. The panel starts blank, filled in the background of the screens and pushed, as in `begin(provider)`; the screen shown is drawn on it with the next pass. The caller owns the target and its provider; neither is deleted by `M1Shield`. [DisplayRenderTarget](DisplayRenderTarget.md#example) has a sketch.

Returns `false`, registers nothing and logs one error that names the panel and the reason when:

- a pin already has a use (see below)
- a pin is given twice: the chip select is the data/command pin, or the reset pin is one of them; the error says `pin 5 is given twice`
- the target is registered already, or eight targets are
- its provider is the one another render target draws through, the primary panel's included: a provider owns one driver, and the new panel would take it from the other one. The error says `its provider draws another render target already; give each panel a provider of its own`, and the panel is not touched
- the panel could not be created; while less than 800 bytes are free between the heap and the stack this line is skipped and counted, as in `begin(provider)`

A chip-select, data/command or reset pin that already has a use is refused before anything is driven: a pin of the Model I bus (see [Pin Mapping](PinMapping.md)), pin 17, which the shield wires to edge pin 39, every pin the shield uses itself (buttons, joystick, LEDs, buzzer, cassette lines, SD card select, the SPI bus on 50 to 52, and the primary display's pins 8, 9 and 38), and every number from 70 up, which is not a pin of the board. Pins 0 and 1 are refused while the Serial port is switched on, from `Serial.begin()` to `Serial.end()`, and pins 20 and 21 while the I2C bus is, as after `Wire.begin()`; the error says `pin 0 is used by the Serial port` or `pin 20 is on the I2C bus`. Creating a panel makes its pins outputs, so such a pin would be driven into the Model I or into the shield's own hardware; the primary's reset pin would reset the primary panel and leave it blank.

That leaves pins 5, 6, 7 and 53, and 0, 1, 20 and 21 in a sketch that uses neither Serial nor I2C. Pin 53 is the SPI select pin of the Mega, which every mount of the SD card makes an output driven HIGH; use 5, 6 and 7. Pass `-1` for a pin the panel does not have: chip select and data/command of an I2C panel, or a reset line that is not connected. `-1` may stand for any number of the three. A panel on SPI needs its data/command pin, and `Display_SSD1306` on SPI, its default bus, also its chip select: given `-1` there, the provider does not create the panel, and the error says `cannot create the panel`.

> **Warning:** These pins carry 5 V. The dividers of the shield serve the primary panel on header J4 and no other pin, so a panel made for 3.3 V that is added needs a divider or a level shifter on its chip-select, data/command and reset lines, and on SCK and MOSI unless they come from pins 3 and 4 of J4. Wired straight to the Mega pins it gets 5 V on its inputs, which can damage it. See [Shield Headers](PinMapping.md#shield-headers).

### `void renderAll(DrawFn draw)`

```cpp
template <typename DrawFn> void renderAll(DrawFn draw);
```

Runs `draw`, a lambda or another callable without arguments, once for every enabled render target. For the length of each call the display accessors of `M1Shield` answer for that target. The targets are visited from the highest index down to target 0, the primary, which comes last. A target that is not enabled is skipped: it is neither drawn nor pushed.

- The callable pushes what it drew: end it with `M1Shield.display()`, which inside the pass pushes only the target being drawn.
- Resolve `getGFX()`, the size and the colors inside the callable. A reference or a value taken outside belongs to the primary target, and the code compiles all the same; do not capture one. A local that the callable captures by reference to collect a result over the targets is safe: the callable runs before `renderAll()` returns.
- Text wrap is switched off on each target before it is drawn, as `begin(provider)` and `addDisplay()` do when they create a panel. The UI cuts its own text off at the edge of a region, and a target that wraps would spill it onto the row below. A sketch that wants wrapped text has to switch it on again: inside the callable for what it draws there, and after every pass, those of `Screen::open()` and `Screen::refresh()` included, for what it draws outside.
- A `renderAll()` inside the callable does not start a second pass: its callable runs once, for the target of the pass that is running.

```cpp
void drawBanner() {
    M1Shield.renderAll([] {
        Adafruit_GFX &gfx = M1Shield.getGFX(); // Resolved for each target

        gfx.fillRect(0, 0, M1Shield.getScreenWidth(), 10, M1Shield.convertColor(0xFFFF));
        M1Shield.display(); // Pushes this target
    });
}
```

[The Render Pass](RenderManager.md#the-render-pass) describes what happens underneath.

## Screen Management

`M1Shield` shows one [Screen](Screen.md) at a time, sends it the input and deletes it when the next one takes over. Create a screen with `new (std::nothrow)` at the place where it is handed over, never as a global object: a global is constructed before `setup()` runs, and `M1Shield` deletes the screen it owns. A screen that does not lie on the heap, a global one or a local one of a function, is taken with an error in the log and never deleted, since deleting it would corrupt the heap; a local one still stops existing when its function returns.

### `bool setScreen(Screen *screen)`

Makes `screen` the current screen and takes ownership of it. A screen without a logger gets the logger of `M1Shield`. `nullptr` is refused with an error in the log and the result `false`, and the current screen stays: this is what happens when `new (std::nothrow)` could not allocate the screen. The error is a line about a failed allocation, so while less than 800 bytes are free between the heap and the stack it is skipped and counted, and the next such line that has room comes behind the count.

A screen that does not lie on the heap, because it was not made with `new`, is taken all the same, with one error in the log: `M1Shield: setScreen(): screen 'Menu' is not on the heap: it is taken and never deleted, and a local one is gone once its function returns; make screens with new`. `M1Shield` closes it at the next switch, and when a screen asked for after it overtakes it unopened, but never deletes it. A global screen therefore survives a switch; a local one of `setup()` does not survive `setup()`, and the first `M1Shield.loop()` calls into what is left of it. Without a logger nothing is checked but the delete.

What has happened when it returns depends on where it is called from:

- **From the sketch** (`setup()`, `loop()`): the outgoing screen has been closed and deleted, and after that the new screen was opened. The result is that of the new screen's `open()`.
- **From inside the current screen** (its `actionTaken()`, `loop()`, `open()`, `close()`, its destructor while `M1Shield` deletes it, the function that frees its back context, or anything they call, while `M1Shield` is the caller of that method): nothing has changed yet and the result is `true`. The current screen stays whole until `M1Shield`'s call into it has returned; then it is closed and deleted, and the new screen is opened. A second request made before that replaces the first, which is deleted without having been opened: an info line in the log says so, `M1Shield: setScreen(): screen 'A' is deleted unopened; 'B' was asked for after it`.
- **A screen returned from `actionTaken()`** is treated like the case before: the switch happens as soon as `actionTaken()` has returned.

Passing the current screen, or returning `this` from `actionTaken()`, changes nothing and counts as success. A screen whose `open()` returns `false` is not deleted: it stays the current screen, is activated and drawn as it is, and keeps receiving input, so that it can be left again; an error is logged. A screen whose `open()` returns `true` without calling `Screen::open()`, which alone makes a screen active, is left inactive, and an error in the log says so ([`open()`](Screen.md#virtual-bool-open)). The outgoing screen is always closed and deleted before the new one opens, so what the new screen allocates in `open()` does not have to fit beside the old screen.

A button or a direction of the joystick that is still held when a screen takes over is not sent to that screen. The exception is a screen opened from outside `M1Shield.loop()`, by a `setScreen()` in `setup()` or after sketch code that blocks: there a button held since before the inputs were last read, such as one held while the board resets, reaches the new screen as a press. [Input Timing](#input-timing) says why and how a sketch avoids it.

### `Screen *getScreen() const`

Returns the current screen, or `nullptr` when none was set. `M1Shield` keeps owning it and deletes it when the next screen takes over. Do not `delete` the pointer and do not keep it across a `setScreen()` or a `loop()`, either of which can switch screens. A screen that was asked for from inside the current screen is returned once it has taken over.

### `void loop()`

Call it once in every pass of the sketch's `loop()`. Each call:

1. sets the [activity LED](#activity-led)
2. stops here when there is no screen
3. reads the joystick, if it is active, and all buttons, and works out what they amount to (see [Input Timing](#input-timing))
4. when there is a press, a repeat or a direction of the stick, calls the screen's `actionTaken()` once with all of them combined, and switches to the screen it returns
5. calls the screen's `loop()`, and switches to a screen that was asked for with `setScreen()`

```cpp
#include <new>
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>

Display_ST7789_320x240 displayProvider;

// Fills the panel with one color; Menu moves on to a screen of the other color
class ColorScreen : public Screen {
private:
    uint16_t _color;

protected:
    void _drawScreen() override {
        M1Shield.getGFX().fillScreen(M1Shield.convertColor(_color));
    }

public:
    explicit ColorScreen(uint16_t color) : _color(color) {}

    void loop() override {}

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_MENU) {
            // M1Shield deletes this screen once actionTaken() has returned
            return new (std::nothrow) ColorScreen(_color == 0xF800 ? 0x07E0 : 0xF800);
        }
        return nullptr; // Stay on this screen
    }
};

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }

    // Created here, not as a global: M1Shield owns the screen from now on
    if (!M1Shield.setScreen(new (std::nothrow) ColorScreen(0xF800))) {
        Serial.println(F("Screen failed to open"));
    }
}

void loop() {
    M1Shield.loop();
}
```

## Input Handling

The shield has seven buttons: Menu, Select, Left, Right, Up, Down and the push button of the joystick. With a screen set, `loop()` reads them and tells the screen through `actionTaken()`; [Screen](Screen.md) lists the `ActionTaken` flags. The methods here read the inputs directly.

### Button Input

```cpp
bool isMenuPressed() const;
bool isSelectPressed() const;
bool isLeftPressed() const;
bool isRightPressed() const;
bool isUpPressed() const;
bool isDownPressed() const;
bool isJoystickPressed() const;
```

`is...Pressed()` is the level of the pin at that moment: `true` while the button reads as held down. It is not debounced and changes nothing.

```cpp
bool wasMenuPressed();
bool wasSelectPressed();
bool wasLeftPressed();
bool wasRightPressed();
bool wasUpPressed();
bool wasDownPressed();
bool wasJoystickPressed();
```

`was...Pressed()` reports a press once: `true` on the first call that finds the button down, then `false` until the button has been let go and is pressed again. It never repeats, however long the button is held. It reads the pin when it is called, so a tap that begins and ends between two calls is not seen.

`was...Pressed()` and `loop()` share the state of a button. A press that `was...Pressed()` has reported is not sent to the screen and does not repeat there, and a press that `loop()` has sent to the screen is not reported by `was...Pressed()`. For one button, use the one or the other.

`isJoystickPressed()` and `wasJoystickPressed()` work whether or not the joystick is active.

### Joystick Input

```cpp
void activateJoystick();
void deactivateJoystick();
bool isJoystickActive() const;
void dropHeldInput();
JoystickDirection getJoystickDirection() const;
JoystickDirection wasJoystickMoved();
bool isJoystickCentered() const;
uint8_t getJoystickX() const;
uint8_t getJoystickY() const;
```

The joystick is not active until `activateJoystick()` is called. While it is not active, `loop()` does not read the stick, does not send its push button to the screen, and passes 0 for both offsets to `actionTaken()`. Once it is active, `loop()` sends the direction of the stick as one of the `JOYSTICK_...` flags and its push button as `BUTTON_JOYSTICK`. `deactivateJoystick()` switches that off again, and `isJoystickActive()` tells which of the two holds. The four reading methods below work either way. `dropHeldInput()` has a button or a direction of the stick that is held at that moment, as the inputs were last read, send nothing more to the screen until it has been let go, the stick until it has been at the center; see [Input Timing](#input-timing).

- `getJoystickX()` and `getJoystickY()` return the position on one axis from 0 to 255: the analog reading of the pin divided by 4. X grows to the right and Y grows downward.
- `getJoystickDirection()` turns the two readings into a direction. A reading below 100 is left or up, one above 155 is right or down, and anything between counts as the center of that axis. Both axes off-center give a diagonal.
- `isJoystickCentered()` is `true` when that direction is `CENTER`.
- `wasJoystickMoved()` returns a direction the stick has newly entered and takes it, as `wasLeftPressed()` takes a press: the stick takes the step `loop()` would take, with the [hysteresis](#input-timing) of `loop()`, but the direction is not repeated and is not sent to the screen, and nothing more comes until the stick has been at the center. A direction that `loop()` has sent already is not taken while the stick stays in it. It returns `CENTER`, which is 0, when there is none, and always while the joystick is not active. A [ConsoleScreen](ConsoleScreen.md#how-a-page-waits) reads the stick in the same way while a page waits inside a `print()`, and so does a [confirmation](ContentScreen.md#confirmations) while it waits for its answer; these two take only a direction with a left or right part, so straight up or down is not taken there, and a push that leans from it into the diagonal beside it answers at the lean.

| `JoystickDirection` | X reading | Y reading |
| ------------------- | --------- | --------- |
| `CENTER`            | 100-155   | 100-155   |
| `LEFT`              | below 100 | 100-155   |
| `RIGHT`             | above 155 | 100-155   |
| `UP`                | 100-155   | below 100 |
| `DOWN`              | 100-155   | above 155 |
| `UP_LEFT`           | below 100 | below 100 |
| `UP_RIGHT`          | above 155 | below 100 |
| `DOWN_LEFT`         | below 100 | above 155 |
| `DOWN_RIGHT`        | above 155 | above 155 |

The offsets that `actionTaken()` receives are the two readings less 127, from -127 to 127.

The axis pins are inputs without pull-up. On a shield without a stick fitted nothing drives them, so leave the joystick inactive there (not tried on such a shield).

```cpp
#include <M1Shield.h>

void setup() {
    Serial.begin(115200);
    M1Shield.begin();
}

void loop() {
    if (!M1Shield.isJoystickCentered()) {
        Serial.print(F("X: "));
        Serial.print(M1Shield.getJoystickX());
        Serial.print(F(" Y: "));
        Serial.println(M1Shield.getJoystickY());
    }

    if (M1Shield.wasJoystickPressed()) {
        Serial.println(F("Joystick button"));
    }

    delay(50);
}
```

### Input Timing

The times are constants in `src/InputKernel.cpp`:

| What                     | Time or value | Meaning                                                                   |
| ------------------------ | ------------- | ------------------------------------------------------------------------- |
| Debounce after a press   | 40 ms         | The button counts as pressed for this long, whatever it reads             |
| Debounce after a release | 40 ms         | The button has to read up for this long to count as let go                |
| Repeat delay             | 400 ms        | Hold time before Up, Down, Left, Right or a stick direction is sent again |
| Repeat rate              | 120 ms        | Interval between repeats after that                                       |
| Joystick center          | 100 to 155    | Readings (0 to 255) between these count as the center of an axis          |

- **Debounce (40 ms on both edges)**: The first reading that finds a button down is its press. From then on the button counts as held until it has read up for 40 ms, so contacts that bounce as it goes down or as it comes up are one press. Taps are each reported as long as the button is let go for 40 ms between two of them.
- **Hold-to-repeat**: Up, Down, Left and Right repeat while they are held. `M1Shield.loop()` sends the action of such a button to the screen's `actionTaken()` on its press, again after 400 ms and then every 120 ms until it is let go. Menu, Select and the joystick push button are sent once per press, however long they are held.
- **Joystick**: A direction of the stick is sent when the stick enters it, again after 400 ms and then every 120 ms while the stick stays there. A change to another direction is sent at once and starts the delay anew. A push that leans a little off an axis therefore sends a straight direction and the diagonal beside it, or the other way round; `MenuScreen`, `FileBrowser` and `ButtonScreen` take such a turn within one push as no step of its own (see [`_itemStepOf()`](ContentScreen.md#item-selection-helpers)).
- **Joystick hysteresis**: A direction is entered below 100 or above 155, as `getJoystickDirection()` says, but left only once the reading is back between 110 and 145, so that a stick resting at the edge of the center sends nothing new. For 50 ms after the stick has left a direction, a direction on the other side of the center counts as the center: the spring of the stick carries it past the center as it is let go. A direction that is still held after that is sent then. A turn straight to the other side between two readings counts as a return to the center.
- **Screen changes**: A button, or a direction of the joystick, that is still held when a new screen takes over sends nothing to that screen. It acts again once it has been let go (the joystick: has been at the center) and is pressed anew. `dropHeldInput()` does the same for a screen that stays: a `FileBrowser` calls it when it changes folders, so that a button held on a folder enters it once and does not go on to act on the entries of the new folder. `alert()`, `confirm()` and a console page that waits inside `print()` call it as their wait begins and as it ends, so that what was held through them is not repeated to the screen afterwards. Both go by what the inputs were last read as, which for a screen that `actionTaken()` or `loop()` of the screen before asked for is everything held. A screen opened from outside `M1Shield.loop()`, by a `setScreen()` in `setup()` or in the sketch's `loop()` after code that blocks, is the exception: a button or a direction that went down since the inputs were last read, such as one held while the board resets, is read for the first time after the switch, so the new screen gets it as a press and a direction repeats. A sketch that has to rule that out reads the inputs once just before such a `setScreen()`: each of the seven `was...Pressed()` and, with the joystick active, `wasJoystickMoved()`. What they find held is then held already as the screen takes over, and is dropped. The same holds for `alert()`, `confirm()` and a console page that waits in a `print()` made from outside `M1Shield.loop()`: a button that went down since the inputs were last read counts in their wait as a press, and the same reads just before the call rule it out.
- **The clock is the sketch's loop**: The inputs are read when `M1Shield.loop()` or a `was...Pressed()` runs, and at no other time. A `loop()` pass that takes longer than these times stretches them, and `buzz()` or any other wait stops them for its length.

### Input Kernel

`InputKernel.h`, which `M1Shield.h` includes, holds the rules above as functions on plain values. They read no pin and no clock: the caller passes the level of every button, the two readings of the stick and the time, which is why the same code also runs in the tests on a computer. `M1Shield` calls them; a sketch only needs them to build its own input handling on the same rules.

```cpp
JoystickDirection inputJoystickDirection(uint8_t x, uint8_t y);
bool inputButtonStep(InputState &state, InputButton button, bool down, uint16_t now);
void inputDropHeld(InputState &state);
JoystickDirection inputStickStep(InputState &state, uint8_t x, uint8_t y, uint16_t now, bool repeats, bool sidesOnly = false);
InputEvents inputPoll(InputState &state, uint8_t buttonsDown, bool joystickActive, uint8_t joystickX, uint8_t joystickY, uint16_t now);
```

- `inputJoystickDirection()` is the rule behind `getJoystickDirection()`.
- `inputButtonStep()` advances one button by one reading and returns `true` on the reading that is its press. It is what `was...Pressed()` calls. A value outside `InputButton`, `INPUT_BUTTON_COUNT` or above, is no press and leaves the state as it was.
- `inputDropHeld()` makes everything that the state holds as held at that moment send nothing more until it has been let go. A button or a direction that went down after the last step that read it is not in the state yet. `M1Shield` calls it when a screen takes over.
- `inputStickStep()` advances the stick alone by one reading and returns the direction it sends, `CENTER` when none. With `repeats` it is the step a pass takes; without, a held direction is not sent again and the direction sent counts as taken until the stick has been at the center. It is what `wasJoystickMoved()` calls. With `sidesOnly` as well, for a caller that takes only a direction with a left or right part, straight up or down is followed and neither sent nor taken, so that a push that leans from it into the diagonal beside it is sent at the lean; any step without `sidesOnly`, a pass among them, takes a followed direction as taken. A confirmation and a console page read the stick so while they wait.
- `inputPoll()` advances every button and the stick by one pass and returns what the pass amounts to, with the hysteresis of the stick. It is what `loop()` calls.

`now` is `millis()` cut to 16 bits.

`InputButton` numbers the buttons in the order they are polled: `INPUT_BUTTON_JOYSTICK`, `INPUT_BUTTON_MENU`, `INPUT_BUTTON_SELECT`, `INPUT_BUTTON_LEFT`, `INPUT_BUTTON_RIGHT`, `INPUT_BUTTON_UP`, `INPUT_BUTTON_DOWN`, and `INPUT_BUTTON_COUNT` for their number. `buttonsDown` and the bit fields below have bit `1 << button` for each of them.

`InputState` is what the kernel remembers between two passes, 32 bytes. An `InputState` of all zeros is a shield that nobody touches.

| Field of `InputState` | Meaning                                                                                                                                                       |
| --------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `holdUntil`           | Per button, the time up to which it counts as pressed whatever it reads                                                                                       |
| `repeatSent`          | Per direction button, Left first, when it was last sent                                                                                                       |
| `directionSent`       | When the direction the stick is held in was entered or last sent                                                                                              |
| `centeredAt`          | When the stick last left a direction                                                                                                                          |
| `pressed`             | Bit per button that counts as pressed                                                                                                                         |
| `repeatArmed`         | Bit per button that is sent again while it stays down                                                                                                         |
| `repeatRunning`       | Bit per button among those that has been sent again before                                                                                                    |
| `direction`           | The `JoystickDirection` the stick is held in                                                                                                                  |
| `repeat`              | How far the repeat of that direction has come: sent once, repeating, dropped, or followed without being sent (straight up or down in a step with `sidesOnly`) |
| `reboundFrom`         | The direction the stick last left, for 50 ms after that; `CENTER` otherwise                                                                                   |

`InputEvents` is what one pass amounts to.

| Field of `InputEvents` | Meaning                                                             |
| ---------------------- | ------------------------------------------------------------------- |
| `pressed`              | Bit per button whose press this pass reports                        |
| `repeated`             | Bit per button that is held and sent again by this pass             |
| `direction`            | Direction of the stick this pass sends, `CENTER` when it sends none |
| `offsetX`, `offsetY`   | Stick position relative to its center, 0 while it is not active     |
| `dispatch`             | Whether the pass has a press, a repeat or a direction for a screen  |

## LED Control

### RGB LED

```cpp
void setLEDColor(LEDColor color, uint8_t intensity = 255) const;
void setLEDColor(uint8_t r, uint8_t g, uint8_t b) const;
```

The first form lights one of the colors below. Each channel the color is made of gets `intensity`, from 0 (off) to 255 (full), and the other channels are off. The second form sets the red, green and blue channel separately, each from 0 to 255.

| `LEDColor`      | Channels lit     |
| --------------- | ---------------- |
| `COLOR_OFF`     | none             |
| `COLOR_RED`     | red              |
| `COLOR_GREEN`   | green            |
| `COLOR_BLUE`    | blue             |
| `COLOR_YELLOW`  | red, green       |
| `COLOR_MAGENTA` | red, blue        |
| `COLOR_CYAN`    | green, blue      |
| `COLOR_WHITE`   | red, green, blue |

```cpp
void showResult(bool ok) {
    if (ok) {
        M1Shield.setLEDColor(COLOR_GREEN);
    } else {
        M1Shield.setLEDColor(COLOR_RED, 128); // Half intensity
    }
}
```

### LED Intensity and the Model1 Refresh Timers

The LED channels are PWM outputs of two timers of the Mega: red (pin 12) and green (pin 11) belong to Timer 1, blue (pin 10) to Timer 2. `Model1.begin(1)` and `Model1.begin(2)` give one of these timers to memory refresh, and PWM on its pins would change the refresh period. `setLEDColor()` therefore asks `Model1.getRefreshTimer()` and drives the channels of a selected refresh timer without PWM:

| Model1 was started with  | Channels switched on and off | Channels that keep PWM |
| ------------------------ | ---------------------------- | ---------------------- |
| `begin()` or `begin(-1)` | none                         | red, green, blue       |
| `begin(1)`               | red, green                   | blue                   |
| `begin(2)`               | blue                         | red, green             |

- A switched channel is on at an intensity of 128 or more and off below it. Intensities of 0 and 255 look the same with and without PWM, so the predefined colors at full intensity do not change.
- This holds from `Model1.begin(1)` or `Model1.begin(2)` until `Model1.end()` or the next `Model1.begin()`, whether or not refresh is running at that moment.
- A color that mixes switched and dimmed channels changes its hue: after `begin(1)`, `setLEDColor(COLOR_WHITE, 100)` is a dim blue, and `setLEDColor(COLOR_WHITE, 200)` is full red and green with a dimmed blue.
- Selecting or releasing a refresh timer does not update the LED. A channel on that timer that was dimmed goes back to the last on or off level it was given, so set the color again after `Model1.begin()` and `Model1.end()`.

See [Refresh Timers, PWM and the RGB LED](Model1.md#refresh-timers-pwm-and-the-rgb-led) for the Model1 side.

### Activity LED

The activity LED on pin 13 has no method of its own. `begin()` switches it off, and every `M1Shield.loop()` sets it: on while this board holds TEST* low, that is, between `Model1.activateTestSignal()` and `Model1.deactivateTestSignal()`, and off otherwise. TEST* is only looked at once it is an output, which `Model1.begin()` makes it. In a sketch that never calls `Model1.begin()`, and after `Model1.end()`, the LED stays off.

The LED shows what `loop()` found the last time it ran. Code that takes the bus and releases it again without returning to the sketch's `loop()` in between does not light it.

## Buzzer

```cpp
void buzzerOn() const;
void buzzerOff() const;
void buzz(unsigned int durationMs) const;
```

`buzzerOn()` switches the buzzer pin (4) high and returns; the buzzer sounds until `buzzerOff()` switches the pin low. `buzz()` does both with a `delay()` of `durationMs` milliseconds in between. It blocks for that long: `M1Shield.loop()` does not run, no input is read and no screen is updated. The pin is only switched on and off; the library does not generate a tone on it.

```cpp
void confirm() {
    M1Shield.buzz(50); // Returns after 50 ms
}
```

The Arduino `tone()` function is not a way to a pitch in a sketch that uses `Model1.begin(2)`. On the Mega `tone()` runs on Timer 2 and brings its own `ISR(TIMER2_COMPA_vect)`, the interrupt function such a sketch has to define for the memory refresh, and the build stops at the linker with "multiple definition of `__vector_13`" ([Troubleshooting](Troubleshooting.md#multiple-definition-of-__vector_13)).

## Cassette Interface

> **Warning:** This is an advanced feature. Incorrect usage can permanently damage your Arduino.

`M1Shield` gives direct access to four lines of the Model I's cassette port: the two cassette remote lines, CR1 and CR2, and the two audio lines. `begin()` does not touch any of the four pins. The [Cassette](Cassette.md) class is something else: it works the cassette port of the Model I through the bus.

### CR1 and CR2 Can Be Connected

CR1 and CR2 are the two cassette remote lines. On the Model I they are the two contacts of the cassette motor relay, so they are joined whenever that relay is closed. The shield wires them straight to two Arduino pins, with no resistor in between.

- **Never configure both pins as OUTPUT.** If the pins are joined and the two outputs are at different levels (one HIGH, one LOW), the outputs short against each other
- This can cause permanent damage to your Arduino
- One pin as OUTPUT and the other as INPUT is safe: an input does not drive the line
- Both pins as INPUT is safe. This is the state the pins are in until you call `setCR1Mode(true)` or `setCR2Mode(true)`; `M1Shield.begin()` does not touch them
- The library refuses it: `setCR1Mode(true)` does nothing while CR2 is an output, and `setCR2Mode(true)` nothing while CR1 is one, apart from one error in the log, `M1Shield: setCR2Mode(): CR2 not made an output; CR1 is one, and the relay of the Model I can join them`. The pin is read from the data direction register of its port, so a pin made an output with `pinMode()` counts as well. Making a pin an input is never refused
- The connection can appear while your sketch is running, when the relay closes. Finding the pins separate once, with a multimeter or with the test below, does not make two outputs safe
- When changing which pin drives, make the old output an INPUT first, so that there is never a moment with two outputs
- When in doubt, leave both pins as INPUT

### Pin Assignments

These are the pins the code uses (`PIN_CR1`, `PIN_CR2`, `PIN_CASS_IN` and `PIN_CASS_OUT` in `src/M1Shield.cpp`). Pins 2 and 3 are not cassette pins: they carry the RAS* and CAS* bus signals.

| Arduino Pin | Function                | Direction    | Model I Connection      |
| ----------- | ----------------------- | ------------ | ----------------------- |
| Pin 43      | CR1 (Cassette Remote 1) | Configurable | Cassette Remote Control |
| Pin 42      | CR2 (Cassette Remote 2) | Configurable | Cassette Remote Control |
| A14         | Cassette Input          | Output       | Model I Cassette Input  |
| A15         | Cassette Output         | Input        | Model I Cassette Output |

### Cassette Remote Lines

```cpp
void setCR1Mode(bool isOutput) const;
void setCR2Mode(bool isOutput) const;
void writeCR1(bool value) const;
void writeCR2(bool value) const;
bool readCR1() const;
bool readCR2() const;
```

- `setCR1Mode()` and `setCR2Mode()` make the pin an output (`true`) or an input without pull-up (`false`). A pin becomes an output only while the other one is an input; otherwise the call logs one error and leaves both pins as they are (see [CR1 and CR2 Can Be Connected](#cr1-and-cr2-can-be-connected)).
- `writeCR1()` and `writeCR2()` drive the pin HIGH (`true`) or LOW (`false`). Make the pin an output first.
- `readCR1()` and `readCR2()` return `true` while the pin reads HIGH.

```cpp
#include <M1Shield.h>

// Reports whether CR1 and CR2 are connected at this moment.
// It uses one output and one input, which is safe either way.
void testCRConnection() {
    M1Shield.setCR2Mode(false); // CR2 as input first
    M1Shield.setCR1Mode(true);  // then CR1 as output

    M1Shield.writeCR1(true);
    delay(10);
    bool highTest = M1Shield.readCR2();

    M1Shield.writeCR1(false);
    delay(10);
    bool lowTest = M1Shield.readCR2();

    if (highTest && !lowTest) {
        Serial.println(F("WARNING: CR1 and CR2 are connected!"));
        Serial.println(F("Use only one as output to prevent damage!"));
    } else {
        Serial.println(F("CR1 and CR2 are not connected right now"));
        Serial.println(F("They can still become connected: use only one as output!"));
    }

    // Back to the safe state
    M1Shield.setCR1Mode(false);
    M1Shield.setCR2Mode(false);
}

void setup() {
    Serial.begin(115200);
    M1Shield.begin();

    testCRConnection();

    // One output at most: CR2 becomes an input first, then CR1 an output
    M1Shield.setCR2Mode(false);
    M1Shield.setCR1Mode(true);
}

void loop() {
    M1Shield.writeCR1(true);
    delay(1000);
    M1Shield.writeCR1(false);
    delay(1000);
}
```

CR2 is read as an input without pull-up. While nothing is connected to it, what it reads is not defined, so the test can report a connection that is not there.

### Cassette Audio Lines

```cpp
void writeCassetteIn(uint8_t value) const;
uint16_t readCassetteOut() const;
```

The names are from the Model I's point of view: `writeCassetteIn()` writes to the cassette input of the Model I, and `readCassetteOut()` reads its cassette output.

- `writeCassetteIn()` sets a digital level, not an analog one. It calls `analogWrite()` on A14, a pin without PWM on the Mega, and there `analogWrite()` makes the pin an output and drives it LOW for a value below 128 and HIGH for 128 and above. The first call is what makes A14 an output.
- `readCassetteOut()` returns the analog reading of A15, from 0 to 1023.

```cpp
// A square wave on the cassette input of the Model I, for tones from 100 Hz up
void sendSquareWave(uint16_t frequency, uint16_t durationMs) {
    const uint16_t halfPeriodUs = (uint16_t)(500000UL / frequency);
    const uint32_t cycles = (uint32_t)frequency * durationMs / 1000;

    for (uint32_t i = 0; i < cycles; i++) {
        M1Shield.writeCassetteIn(255); // HIGH
        delayMicroseconds(halfPeriodUs);
        M1Shield.writeCassetteIn(0); // LOW
        delayMicroseconds(halfPeriodUs);
    }
}

// Whether the cassette output of the Model I is above half of the range
bool isCassetteOutHigh() {
    return M1Shield.readCassetteOut() > 512;
}
```

What the Model I makes of these levels, and what levels its cassette output delivers, was not measured.

### Connecting the Cassette Lines

The four lines of the cassette header J2 are the Mega pins themselves: the shield puts no resistor, divider or protection on them ([Shield Headers](PinMapping.md#shield-headers)). What is connected there has to keep within the 0 to 5 V of a Mega pin, and the grounds of the two machines are joined. Measure a line before you connect it.

## SD Card

The slot is read through the [SDCard](SDCard.md) object, which mounts the card and opens files. These three methods pass its answers on.

`isSDCardInserted()` and `getSDCardStatus()` need `#include <SDCard.h>` in the sketch. The include brings the SD library into the build, and the library compiles its SD code only into a sketch that has it. Without it the sketch does not link, and the error names `sketch_needs_include_SDCard_h_for_the_SD_card()` ([SDCard](SDCard.md#the-sd-library-in-a-build)). `getSDCardSelectPin()` works in every sketch.

### `bool isSDCardInserted() const`

Initializes the card anew, whatever is remembered about it, and returns whether one was mounted. It logs the outcome on every call, as a debug line. With an empty slot it takes about two seconds, so do not call it in a loop. A `File` the sketch holds open across a card swap writes into the card the call mounts: close it before the call when the card may have been swapped ([Card Swaps](SDCard.md#card-swaps)).

```cpp
void reportCard() {
    if (M1Shield.isSDCardInserted()) {
        Serial.println(F("SD card ready"));
    } else {
        Serial.println(F("No SD card, or one that cannot be used"));
    }
}
```

### `SDCardStatus getSDCardStatus() const`

Returns what the card in the slot amounts to, so that a sketch can tell a missing card from one it cannot use. It is the value of [`SDCard.getStatus()`](SDCard.md#card-status).

**Returns:** One of the `SDCardStatus` values. They are defined in `SDCard.h`; include it to name them.

- `SD_CARD_STATUS_OK`: a card is mounted
- `SD_CARD_STATUS_NO_CARD`: nothing answers, there is no card in the slot
- `SD_CARD_STATUS_CARD_ERROR`: a card answers, but does not get through its initialisation
- `SD_CARD_STATUS_NO_FAT_VOLUME`: the card works, but holds no FAT16 or FAT32 volume that the SD library reads, as an exFAT or an unformatted card or one with a GUID partition map ([SD Cards](Compatibility.md#sd-cards))

While a card is mounted the answer is `SD_CARD_STATUS_OK` and the card is not touched. Otherwise the card is asked, which takes about two seconds when the slot is empty, and a card that turns out to be usable is mounted. To ask about the card as it is now, call `isSDCardInserted()` first.

```cpp
#include <M1Shield.h>
#include <SDCard.h> // The SD_CARD_STATUS_ values

void reportCardProblem() {
    if (!M1Shield.isSDCardInserted()) {
        switch (M1Shield.getSDCardStatus()) {
        case SD_CARD_STATUS_NO_CARD:
            Serial.println(F("No SD card"));
            break;
        case SD_CARD_STATUS_CARD_ERROR:
            Serial.println(F("SD card does not answer correctly"));
            break;
        case SD_CARD_STATUS_NO_FAT_VOLUME:
            Serial.println(F("SD card is not formatted as FAT16 or FAT32"));
            break;
        case SD_CARD_STATUS_OK:
            break; // A card was put in between the two calls
        }
    }
}
```

### `uint8_t getSDCardSelectPin() const`

Returns the chip select pin of the SD card slot, 49. It is the value of `SDCard.getSelectPin()`, and needs no SD library in the build: `M1Shield.begin()` drives the pin high in every sketch, so that the card takes no part in the display's traffic on the shared SPI bus.

## Notes

- **Pins**: [M1Shield Pins](PinMapping.md#m1shield-pins) lists every pin the shield uses. They are fixed in `src/M1Shield.cpp`; the display and the SD card share the SPI bus of the Mega.
- **Keep `loop()` turning**: The current screen and its inputs are served only by `M1Shield.loop()`; the `is...Pressed()`, `was...Pressed()` and joystick methods read the pins when they are called. Anything that holds the sketch up, `buzz()` and `delay()` included, holds them up as well.
- **Time in `begin(provider)`**: The reset pulse takes 100 ms, and the provider adds what its panel needs; the SH1106 provider waits a second or more (see [Display_SH1106](DisplayProvider.md#display_sh1106)). Counted from the `delay()` calls in the code. Filling the panel blank adds a fill of the whole panel, about 150 ms on a 320x240 TFT at the SPI clock of its driver and about twice that on 480x320, and on an OLED one push of its framebuffer; those figures are estimates, not timed on a board, and `addDisplay()` adds the same for its panel.
- **Memory**: Screens live on the heap, one at a time. The `M1Shield` object takes 61 bytes of SRAM, as the compiler counts them; 19 of those are the registry of render targets and 32 the input state, whether or not they are used.
- **Not from an interrupt**: Call these methods from `setup()` and `loop()`. `begin(provider)` and `buzz()` wait with `delay()`, which does not work inside an interrupt function.
- **One shield**: The pins are fixed, and the library defines the only `M1Shield` object.

## Example

```cpp
#include <new>
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>
#include <SerialLogger.h>

Display_ST7789_320x240 displayProvider;
SerialLogger logger;

// Shows the name and the size of the panel. Up and Down set the LED, Select beeps, Menu switches the LED off.
class StatusScreen : public Screen {
protected:
    void _drawScreen() override {
        Adafruit_GFX &gfx = M1Shield.getGFX();

        gfx.fillScreen(M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setTextSize(1);
        gfx.setCursor(0, 0);
        gfx.print(M1Shield.getDisplayProvider().getName());
        gfx.setCursor(0, 12);
        gfx.print(M1Shield.getScreenWidth());
        gfx.print('x');
        gfx.print(M1Shield.getScreenHeight());
    }

public:
    void loop() override {}

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_SELECT) {
            M1Shield.buzz(50);
        }

        if (action & UP_ANY) {
            M1Shield.setLEDColor(COLOR_GREEN);
        } else if (action & DOWN_ANY) {
            M1Shield.setLEDColor(COLOR_BLUE);
        } else if (action & BUTTON_MENU) {
            M1Shield.setLEDColor(COLOR_OFF);
        }

        return nullptr; // Stay on this screen
    }
};

void setup() {
    Serial.begin(115200);
    M1Shield.setLogger(logger); // First, so that begin() can say what failed

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
        M1Shield.setLEDColor(COLOR_RED);
    }

    M1Shield.activateJoystick(); // Stick up and down count like the buttons

    if (!M1Shield.setScreen(new (std::nothrow) StatusScreen())) {
        Serial.println(F("Screen failed to open"));
    }
}

void loop() {
    M1Shield.loop();
}
```

## See Also

- [Screen](Screen.md) - what `setScreen()` takes, and the `ActionTaken` flags
- [DisplayProvider](DisplayProvider.md) - the panels there are a provider for, and how to add one
- [RenderTarget](RenderTarget.md) - the interface behind every destination the UI is drawn to
- [RenderManager](RenderManager.md) - the registry behind `getRenderManager()` and the render pass
- [DisplayRenderTarget](DisplayRenderTarget.md) - the target `addDisplay()` takes
- [Pin Mapping](PinMapping.md) - the pins of the shield and of the Model I bus
- [SDCard](SDCard.md) - mounting the card and opening files
- [Model1](Model1.md) - the bus, the TEST* signal behind the activity LED, and the refresh timers
- [ILogger](ILogger.md) - what `setLogger()` takes
