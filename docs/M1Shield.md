# M1Shield Class

The `M1Shield` class provides a comprehensive hardware abstraction layer for the TRS-80 Model I Arduino Shield. It manages multi-display support through the DisplayProvider system, input handling (buttons and joystick), LED control, and screen management with a unified API that simplifies shield hardware interaction.

## Table of Contents

- [Global Instance](#global-instance)
- [Initialization](#initialization)
  - [bool begin()](#bool-begin)
  - [bool begin(DisplayProvider &provider)](#bool-begindisplayprovider-provider)
- [Display Management](#display-management)
  - [Display Access](#display-access)
  - [Display Update](#display-update)
  - [Color Conversion](#color-conversion)
- [Input Handling](#input-handling)
  - [Button Input](#button-input)
  - [Joystick Input](#joystick-input)
  - [Input Timing](#input-timing)
  - [Input Kernel](#input-kernel)
- [LED Control](#led-control)
  - [RGB LED](#rgb-led)
  - [LED Intensity and the Model1 Refresh Timers](#led-intensity-and-the-model1-refresh-timers)
  - [Activity LED](#activity-led)
- [SD Card Detection](#sd-card-detection)
  - [bool isSDCardInserted()](#bool-issdcardinserted)
  - [SDCardStatus getSDCardStatus()](#sdcardstatus-getsdcardstatus)
- [Cassette Interface](#cassette-interface)
  - [WARNING: Critical Safety Warning](#warning-critical-safety-warning)
  - [Pin Assignments](#pin-assignments)
  - [Cassette Remote Control (CR1/CR2)](#cassette-remote-control-cr1cr2)
  - [Model I Audio Interface](#model-i-audio-interface)
  - [Hardware Considerations](#hardware-considerations)
- [Main Loop](#main-loop)
  - [Main Update Loop](#main-update-loop)
- [Render Targets](#render-targets)
  - [RenderManager &getRenderManager()](#rendermanager-getrendermanager)
  - [bool addDisplay(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst = -1)](#bool-adddisplaydisplayrendertarget-target-int8_t-cs-int8_t-dc-int8_t-rst---1)
  - [void renderAll(DrawFn draw)](#void-renderalldrawfn-draw)
- [Buzzer](#buzzer)
- [Screen Management](#screen-management)
- [Hardware Status](#hardware-status)
- [Display Support](#display-support)
  - [DisplayProvider Architecture](#displayprovider-architecture)
  - [Supported Display Types](#supported-display-types)
  - [Migration from Legacy System](#migration-from-legacy-system)
  - [Display Information Access](#display-information-access)
- [Notes](#notes)
- [Example](#example)
- [Logging](#logging)

## Global Instance

```cpp
extern M1ShieldClass M1Shield;
```

`M1Shield` is the object of the class `M1ShieldClass` that the library defines. The class cannot be copied or assigned. Do not create a second object: the screens of the library draw and log through the global one. Its constructor touches no pin; `begin()` sets the hardware up.

`M1Shield.h` includes `Screen.h`, `DisplayProvider.h`, `RenderManager.h`, `DisplayRenderTarget.h`, `ILogger.h` and `InputKernel.h`, so a sketch that includes it has their names as well. The header of the display provider is included separately.

## Initialization

### `bool begin()`

Sets up the hardware that does not depend on a display and returns `true`:

- the activity LED pin as an output, LED off
- the three pins of the RGB LED as outputs, LED off
- the pins of Menu, Select, Left, Right, Down, Up and the joystick button as inputs with pull-up, so that a pressed button reads LOW
- the two axis pins of the joystick as inputs
- the buzzer pin as an output

The display, the cassette pins and the SD card are not touched.

This is the library's standard no-argument initialization entry point. It is always safe to call, and shared setup added here in future releases reaches existing sketches without changing their call sites. It does not initialize the display: use `begin(DisplayProvider &)` for that, which calls this first. No `USE_...` define selects a panel; the provider object does.

### `bool begin(DisplayProvider &provider)`

Calls `begin()`, then brings up the panel of the [display provider](DisplayProvider.md) on the display pins of the shield (chip select 9, data/command 8, reset 38) and registers it as the primary [render target](#render-targets). The reset line is held low for 50 ms and released for 50 ms before the provider creates the panel.

The provider is not copied and not owned. It has to exist for as long as the shield draws through it, so declare it as a global of the sketch.

```cpp
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>

Display_ST7789_320x240 displayProvider;

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }
}

void loop() {
    M1Shield.loop();
}
```

Returns `true` when the panel was created and registered as the primary render target. Returns `false` when the panel could not be created (no memory for its driver, or a driver whose own `begin()` reports a failure) or could not be registered (no memory, or eight render targets registered already). One error line in the log then names the provider and the reason, and no line reports success.

The drivers of the color TFT panels cannot tell whether a panel is connected: with such a provider the result is `true` also when nothing is wired to the display pins.

After a `false` the shield has no display. Buttons, joystick, LEDs and buzzer work as after `begin()`. `isDisplayInitialized()` is `false`, and `getGFX()` and `getDisplayProvider()` hand out stand-ins that draw nothing (see [Display Access](#display-access)).

Calling `begin(provider)` again replaces the primary panel. The panel that was registered before is given up first, also when the new one then fails: creating a panel resets the one on the display pins. The new panel becomes target 0 again, in front of the targets that were registered in the meantime.

## Display Management

The panel is chosen by the provider passed to `begin(provider)`; [DisplayProvider](DisplayProvider.md#available-providers) lists the providers that come with the library. The methods of this section answer for the active render target: inside [`renderAll()`](#void-renderalldrawfn-draw) that is the target being drawn, everywhere else the primary one, target 0.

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
- `getDisplayProvider()` returns the provider of the active target. When that target is not a display panel, it returns the provider given to `begin(provider)`, or the stand-in below when there is none.
- `getScreenWidth()` and `getScreenHeight()` return the size of the active target in pixels, as the panel is oriented. Without a display both are 0.

`getGFX()` and `getDisplayProvider()` are safe to call without a display, that is, before `begin(provider)` and after one that returned `false`. `getGFX()` then returns a graphics context of 0 by 0 pixels: everything drawn to it is clipped away, and its `width()` and `height()` are 0. `getDisplayProvider()` returns a provider named `"None"` that reports 0 by 0 pixels, whose `create()` and `display()` return `false` and whose `getGFX()` is that same empty context. The first such call with a logger attached logs one error; later ones are silent.

### Display Update

```cpp
bool display();
```

Pushes what was drawn to the panel. A color TFT shows every drawing call at once, and `display()` only reports that the panel has a driver. An SSD1306 or SH1106 draws into a framebuffer in RAM and shows nothing until `display()` has transferred it (see [Monochrome Panels](DisplayProvider.md#monochrome-panels)).

Inside `renderAll()` it pushes only the target being drawn. Outside it pushes every enabled render target and returns `true` when none of them failed. It returns `false`, and logs a warning, when a target failed or when no render target is registered.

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
uint16_t convertColor(uint16_t color);
bool isMonochrome() const;
```

`convertColor()` turns a 16-bit RGB565 color (`0x0000` black, `0xFFFF` white, `0xF800` red, `0x07E0` green, `0x001F` blue) into the value the active target draws with. The color TFT providers return it unchanged. The monochrome providers return the driver's value for a lit or an unlit pixel; [Color Conversion](DisplayProvider.md#color-conversion) has the rule. Without a display the color comes back unchanged. Pass every color through it, so that the same drawing code works on each panel.

`isMonochrome()` is `true` when the active target only has lit and unlit pixels, as the SSD1306 and the SH1106 do, and `false` without a display.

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
JoystickDirection getJoystickDirection() const;
bool isJoystickCentered() const;
uint8_t getJoystickX() const;
uint8_t getJoystickY() const;
```

The joystick is not active until `activateJoystick()` is called. While it is not active, `loop()` does not read the stick, does not send its push button to the screen, and passes 0 for both offsets to `actionTaken()`. Once it is active, `loop()` sends the direction of the stick as one of the `JOYSTICK_...` flags and its push button as `BUTTON_JOYSTICK`. `deactivateJoystick()` switches that off again, and `isJoystickActive()` tells which of the two holds. The four reading methods below work either way.

- `getJoystickX()` and `getJoystickY()` return the position on one axis from 0 to 255: the analog reading of the pin divided by 4. X grows to the right and Y grows downward.
- `getJoystickDirection()` turns the two readings into a direction. A reading below 100 is left or up, one above 155 is right or down, and anything between counts as the center of that axis. Both axes off-center give a diagonal.
- `isJoystickCentered()` is `true` when that direction is `CENTER`.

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

- **Debounce (40 ms on both edges)**: The first reading that finds a button down is its press. From then on the button counts as held until it has read up for 40 ms, so contacts that bounce as it goes down or as it comes up are one press. Taps are each reported as long as the button is let go for 40 ms between two of them.
- **Hold-to-repeat**: Up, Down, Left and Right repeat while they are held. `M1Shield.loop()` sends the action of such a button to the screen's `actionTaken()` on its press, again after 400 ms and then every 120 ms until it is let go. Menu, Select and the joystick push button are sent once per press, however long they are held.
- **Joystick**: A direction of the stick is sent when the stick enters it, again after 400 ms and then every 120 ms while the stick stays there. A change to another direction is sent at once and starts the delay anew.
- **Screen changes**: A button, or a direction of the joystick, that is still held when a new screen takes over sends nothing to that screen. It acts again once it has been let go (the joystick: has been at the center) and is pressed anew.
- **The clock is the sketch's loop**: The inputs are read when `M1Shield.loop()` or a `was...Pressed()` runs, and at no other time. A `loop()` pass that takes longer than these times stretches them, and `buzz()` or any other wait stops them for its length.

### Input Kernel

`InputKernel.h`, which `M1Shield.h` includes, holds the rules above as functions on plain values. They read no pin and no clock: the caller passes the level of every button, the two readings of the stick and the time, which is why the same code also runs in the tests on a computer. `M1Shield` calls them; a sketch only needs them to build its own input handling on the same rules.

```cpp
JoystickDirection inputJoystickDirection(uint8_t x, uint8_t y);
bool inputButtonStep(InputState &state, InputButton button, bool down, uint16_t now);
void inputDropHeld(InputState &state);
InputEvents inputPoll(InputState &state, uint8_t buttonsDown, bool joystickActive, uint8_t joystickX, uint8_t joystickY, uint16_t now);
```

- `inputJoystickDirection()` is the rule behind `getJoystickDirection()`.
- `inputButtonStep()` advances one button by one reading and returns `true` on the reading that is its press. It is what `was...Pressed()` calls.
- `inputDropHeld()` makes everything that is held at that moment send nothing more until it has been let go. `M1Shield` calls it when a screen takes over.
- `inputPoll()` advances every button and the stick by one pass and returns what the pass amounts to. It is what `loop()` calls.

`now` is `millis()` cut to 16 bits.

`InputButton` numbers the buttons in the order they are polled: `INPUT_BUTTON_JOYSTICK`, `INPUT_BUTTON_MENU`, `INPUT_BUTTON_SELECT`, `INPUT_BUTTON_LEFT`, `INPUT_BUTTON_RIGHT`, `INPUT_BUTTON_UP`, `INPUT_BUTTON_DOWN`, and `INPUT_BUTTON_COUNT` for their number. `buttonsDown` and the bit fields below have bit `1 << button` for each of them.

`InputState` is what the kernel remembers between two passes, 29 bytes. An `InputState` of all zeros is a shield that nobody touches.

| Field of `InputState` | Meaning                                                                        |
| --------------------- | ------------------------------------------------------------------------------ |
| `holdUntil`           | Per button, the time up to which it counts as pressed whatever it reads        |
| `repeatSent`          | Per direction button, Left first, when it was last sent                        |
| `directionSent`       | When the direction the stick is held in was last sent                          |
| `pressed`             | Bit per button that counts as pressed                                          |
| `repeatArmed`         | Bit per button that is sent again while it stays down                          |
| `repeatRunning`       | Bit per button among those that has been sent again before                     |
| `direction`           | The `JoystickDirection` the stick is held in                                   |
| `repeat`              | How far the repeat of that direction has come: sent once, repeating or dropped |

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

## SD Card Detection

The M1Shield provides hardware-level SD card detection functionality to check if an SD card is properly inserted and accessible.

### `bool isSDCardInserted()`

Attempts to initialize the SD card and returns whether it was successful. This method provides a reliable way to detect if an SD card is present and accessible.

**Returns:** `true` if SD card is inserted and can be initialized, `false` otherwise.

**Note:** This method attempts SD card initialization which may take a moment. Use sparingly in time-critical code.

```cpp
// Check if SD card is available before file operations
if (M1Shield.isSDCardInserted()) {
    Serial.println("SD card detected and ready");
    // Proceed with file operations
} else {
    Serial.println("No SD card detected or initialization failed");
    // Handle missing SD card case
}
```

### `SDCardStatus getSDCardStatus()`

Returns what the card in the slot amounts to, so that a sketch can tell a missing card from one it cannot use. It is the value of [`SDCard.getStatus()`](SDCard.md#card-status).

**Returns:** One of the `SDCardStatus` values. They are defined in `SDCard.h`; include it to name them.

- `SD_CARD_STATUS_OK`: a card is mounted
- `SD_CARD_STATUS_NO_CARD`: nothing answers, there is no card in the slot
- `SD_CARD_STATUS_CARD_ERROR`: a card answers, but does not get through its initialisation
- `SD_CARD_STATUS_NO_FAT_VOLUME`: the card works, but holds no FAT16 or FAT32 volume, as an exFAT or an unformatted card

**Note:** While a card is mounted the answer is `SD_CARD_STATUS_OK` and the card is not touched. Otherwise the card is asked, which takes about two seconds when the slot is empty, and a card that turns out to be usable is mounted. To ask about the card as it is now, call `isSDCardInserted()` first.

```cpp
#include <M1Shield.h>
#include <SDCard.h> // The SD_CARD_STATUS_ values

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
```

## Cassette Interface

WARNING: **ADVANCED FEATURE: Incorrect usage can permanently damage your Arduino!**

The M1Shield provides direct access to the TRS-80 Model I cassette interface, including cassette remote control (CR1/CR2) and audio interface. This is an advanced feature that requires careful understanding of both TRS-80 and Arduino hardware limitations.

### WARNING: Critical Safety Warning

**CR1 and CR2 can be electrically connected to each other!**

CR1 and CR2 are the two cassette remote lines. On the Model I they are the two contacts of the cassette motor relay, so they are joined whenever that relay is closed. The shield wires them straight to two Arduino pins, with no resistor in between.

- **Never configure both pins as OUTPUT.** If the pins are joined and the two outputs are at different levels (one HIGH, one LOW), the outputs short against each other
- This can cause permanent damage to your Arduino
- One pin as OUTPUT and the other as INPUT is safe: an input does not drive the line
- Both pins as INPUT is safe. This is the state the pins are in until you call `setCR1Mode(true)` or `setCR2Mode(true)`; `M1Shield.begin()` does not touch them
- The library does not stop you: `setCR1Mode(true)` followed by `setCR2Mode(true)` makes both pins outputs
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

### Cassette Remote Control (CR1/CR2)

#### Configuration Methods

- **`void setCR1Mode(bool isOutput)`** - Configure CR1 as input (false) or output (true)
- **`void setCR2Mode(bool isOutput)`** - Configure CR2 as input (false) or output (true)

#### Digital I/O Methods

- **`void writeCR1(bool value)`** - Write HIGH/LOW to CR1 (when configured as output)
- **`void writeCR2(bool value)`** - Write HIGH/LOW to CR2 (when configured as output)
- **`bool readCR1()`** - Read HIGH/LOW from CR1 (when configured as input)
- **`bool readCR2()`** - Read HIGH/LOW from CR2 (when configured as input)

#### Safe Usage Example

```cpp
void setup() {
    M1Shield.begin(displayProvider);

    // Show whether CR1 and CR2 are connected right now
    testCRConnection();

    // One output at most: CR2 becomes an input first, then CR1 an output
    M1Shield.setCR2Mode(false);  // CR2 as input (never make both pins outputs!)
    M1Shield.setCR1Mode(true);   // CR1 as output for remote control
}

void controlCassette() {
    M1Shield.writeCR1(true);     // Start cassette
    delay(1000);
    M1Shield.writeCR1(false);    // Stop cassette
}

// Reports whether CR1 and CR2 are connected at this moment.
// It uses one output and one input, which is safe either way.
void testCRConnection() {
    M1Shield.setCR2Mode(false);  // CR2 as input first
    M1Shield.setCR1Mode(true);   // then CR1 as output

    M1Shield.writeCR1(true);
    delay(10);
    bool highTest = M1Shield.readCR2();

    M1Shield.writeCR1(false);
    delay(10);
    bool lowTest = M1Shield.readCR2();

    if (highTest && !lowTest) {
        Serial.println("WARNING: CR1 and CR2 are connected!");
        Serial.println("Use only one as output to prevent damage!");
    } else {
        Serial.println("CR1 and CR2 are not connected right now");
        Serial.println("They can still become connected: use only one as output!");
    }

    // Reset to safe state
    M1Shield.setCR1Mode(false);
    M1Shield.setCR2Mode(false);
}
```

### Model I Audio Interface

#### Audio Methods

- **`void writeCassetteIn(uint8_t value)`** - Send audio data TO Model I (0-255)
- **`uint16_t readCassetteOut()`** - Read audio data FROM Model I (0-1023)

**Note**: Method names are from the Model I's perspective:

- `writeCassetteIn()` - Arduino writes TO Model I's cassette input
- `readCassetteOut()` - Arduino reads FROM Model I's cassette output

#### Audio Interface Example

```cpp
// Send audio sample to Model I
void sendAudioSample(uint8_t sample) {
    M1Shield.writeCassetteIn(sample);  // 0-255 analog value
}

// Generate a simple tone for Model I
void generateTone(uint16_t frequency, uint16_t duration) {
    uint32_t halfPeriod = 500000 / frequency;  // microseconds
    uint32_t cycles = (uint32_t)frequency * duration / 1000;

    for (uint32_t i = 0; i < cycles; i++) {
        M1Shield.writeCassetteIn(255);  // High
        delayMicroseconds(halfPeriod);
        M1Shield.writeCassetteIn(0);    // Low
        delayMicroseconds(halfPeriod);
    }
}

// Read audio from Model I
void monitorAudio() {
    uint16_t level = M1Shield.readCassetteOut();  // 0-1023

    if (level > 512) {
        Serial.println("Audio signal detected from Model I");
    }
}
```

### Hardware Considerations

- Use appropriate pull-up/pull-down resistors for input pins
- Consider signal conditioning for audio applications
- Implement proper grounding between Arduino and Model I
- Use shielded cables for audio connections to reduce noise
- Add protection diodes if connecting to external circuits
- Test with multimeter before connecting any external devices

## Main Loop

### Main Update Loop

- **`void loop()`** - Main update loop for shield operations

This method handles all shield operations including:

- Input polling and debouncing
- Screen update calls
- Input event processing and screen navigation
- Hardware state management
- The activity LED (pin 13)

**Activity LED:** `loop()` lights the activity LED while this board holds TEST* low, that is, between `Model1.activateTestSignal()` and `Model1.deactivateTestSignal()`. TEST* is only looked at once it is an output, which `Model1.begin()` makes it. In a sketch that never calls `Model1.begin()`, and after `Model1.end()`, the LED stays off.

**Important:** Must be called regularly from main Arduino loop()

**Example Usage:**

```cpp
void loop() {
    M1Shield.loop();    // Handle input, screen updates, and transitions
}
```

## Render Targets

`begin(provider)` wraps the display provider in a [DisplayRenderTarget](DisplayRenderTarget.md) and registers it as the primary render target. `getGFX()`, `getScreenWidth()`, `getScreenHeight()`, `convertColor()`, `isMonochrome()`, `getDisplayProvider()` and `isDisplayInitialized()` resolve to whichever target is being drawn, so `renderAll()` can run one drawing operation across every enabled target without the drawing code changing.

### `RenderManager &getRenderManager()`

Returns the [RenderManager](RenderManager.md) of the shield, the registry of its render targets. Its `addRenderTarget()` neither checks pins nor calls `begin()` on a target: use it for a target that manages itself, such as a serial mirror, and `addDisplay()` for a display panel. The number of registered targets, the primary panel included, is `M1Shield.getRenderManager().getRenderTargetCount()`.

### `bool addDisplay(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst = -1)`

Brings up an additional panel on its own pins and registers it behind the targets there are, so that the UI is drawn to it as well. The caller owns the target and its provider; neither is deleted by `M1Shield`. [DisplayRenderTarget](DisplayRenderTarget.md#example) has a sketch.

Returns `false`, registers nothing and logs one error that names the panel and the reason when:

- a pin already has a use (see below)
- the target is registered already, or eight targets are
- the panel could not be created

A chip-select, data/command or reset pin that already has a use is refused before anything is driven: a pin of the Model I bus (see [Pin Mapping](PinMapping.md)), pin 17, which the shield wires to edge pin 39, every pin the shield uses itself (buttons, joystick, LEDs, buzzer, cassette lines, SD card select, the SPI bus on 50 to 52, and the primary display's pins 8, 9 and 38), and every number from 70 up, which is not a pin of the board. Creating a panel makes its pins outputs, so such a pin would be driven into the Model I or into the shield's own hardware; the primary's reset pin would reset the primary panel and leave it blank.

That leaves pins 0, 1, 5, 6, 7, 20, 21 and 53. Pins 0 and 1 are the serial port to the computer and pins 20 and 21 the I2C bus, which are not refused but are not free either; use 5, 6, 7 and 53. Pass `-1` for a pin the panel does not have, for example chip select and data/command of an I2C panel, or a reset line that is not connected.

### `void renderAll(DrawFn draw)`

```cpp
template <typename DrawFn> void renderAll(DrawFn draw);
```

Runs `draw`, a lambda or another callable without arguments, once for every enabled render target. For the length of each call the display accessors of `M1Shield` answer for that target. The targets are visited in reverse order of registration, the primary last. A target that is not enabled is skipped: it is neither drawn nor pushed.

- The callable pushes what it drew: end it with `M1Shield.display()`, which inside the pass pushes only the target being drawn.
- Resolve `getGFX()`, the size and the colors inside the callable. A reference or a value taken outside belongs to the primary target, and the code compiles all the same; do not capture by reference.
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

## Buzzer

A piezo buzzer is driven directly from the shield. `buzz()` blocks for the
requested duration; use `buzzerOn()`/`buzzerOff()` when the sketch needs to keep
running.

- **`void buzzerOn()`** - Start the buzzer and return immediately
- **`void buzzerOff()`** - Stop the buzzer
- **`void buzz(unsigned int durationMs)`** - Buzz for `durationMs` milliseconds, then stop

```cpp
// Short confirmation beep
M1Shield.buzz(50);

// Non-blocking: start here, stop from your own timing logic
M1Shield.buzzerOn();
// ... later ...
M1Shield.buzzerOff();
```

## Screen Management

Advanced screen management system for complex applications:

- **`bool setScreen(Screen* screen)`** - Set active screen; takes ownership of the pointer and deletes the outgoing screen
- **`Screen* getScreen()`** - Get the active screen, or `nullptr` when none was set
- **`void loop()`** - Process input, dispatch to the active screen and handle screen transitions. Call this once per sketch `loop()`.

What `setScreen()` has done when it returns depends on where it is called from:

- **From the sketch** (`setup()`, `loop()`): the outgoing screen has been closed and deleted, and after that the new screen was opened. The result is that of the new screen's `open()`.
- **From inside the current screen** (its `actionTaken()`, `loop()`, `open()`, `close()` or anything they call, while `M1Shield` is the caller of that method): nothing has changed yet and the result is `true`. The current screen stays whole until `M1Shield`'s call into it has returned; then it is closed and deleted, and the new screen is opened. A second request made before that replaces the first, which is deleted without having been opened.
- **A screen returned from `actionTaken()`** is treated like the case before: the switch happens as soon as `actionTaken()` has returned.

Passing the current screen, or returning `this` from `actionTaken()`, changes nothing. A screen whose `open()` returns `false` is not deleted: it stays the current screen, is activated and drawn as it is, and keeps receiving input, so that it can be left again. The outgoing screen is always released before the new one opens, so the two never hold their memory at the same time.

`getScreen()` does not hand the screen over: `M1Shield` keeps owning it and deletes it when the next screen takes over. Do not `delete` the pointer and do not keep it across a `setScreen()` or a `loop()`, either of which can switch screens. A screen that was asked for from inside the current screen is returned once it has taken over.

**Screen Lifecycle:**

1. Create screen instance
2. Call `setScreen()` to activate
3. M1Shield automatically calls screen's `open()`, `loop()`, and `actionTaken()` methods
4. Screen transitions handled automatically based on `actionTaken()` return values

**Example Usage:**

```cpp
#include "MenuScreen.h"
#include "GameScreen.h"
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>

Display_ST7789_320x240 displayProvider;
MenuScreen* mainMenu = new MenuScreen();
GameScreen* game = new GameScreen();

void setup() {
    M1Shield.begin(displayProvider);

    // Optional: Enable joystick input for screen actions
    // M1Shield.activateJoystick();

    M1Shield.setScreen(mainMenu);  // Start with main menu
}

void loop() {
    M1Shield.loop();    // Handle input, screen updates, and transitions
}
```

## Hardware Status

Query hardware initialization status:

```cpp
bool isDisplayInitialized()     // Display ready for use
```

**Example Usage:**

```cpp
Display_ST7789_320x240 displayProvider;

void setup() {
    M1Shield.begin(displayProvider);

    if (M1Shield.isDisplayInitialized()) {
        Serial.println("M1Shield ready!");
        M1Shield.setLEDColor(COLOR_GREEN);
    } else {
        Serial.println("M1Shield initialization failed!");
        M1Shield.setLEDColor(COLOR_RED);
    }
}
```

## Display Support

### DisplayProvider Architecture

The M1Shield uses a modern DisplayProvider system for flexible display support. Instead of compile-time defines, you select display providers at runtime:

```cpp
// Example: Using ST7789_320x240 display
#include <Display_ST7789_320x240.h>
#include "M1Shield.h"

Display_ST7789_320x240 displayProvider;

void setup() {
    M1Shield.begin(displayProvider);
}
```

### Supported Display Types

| Provider Class           | Display Controller | Resolution         | Notes                      |
| ------------------------ | ------------------ | ------------------ | -------------------------- |
| `Display_ST7789_240x240` | ST7789             | 240x240            | Square displays            |
| `Display_ST7789_320x170` | ST7789             | 320x170            | Wide displays              |
| `Display_ST7789_320x240` | ST7789             | 320x240            | Landscape displays         |
| `Display_ST7735`         | ST7735             | 128x160            | Smaller displays           |
| `Display_ILI9341`        | ILI9341            | 240x320 -> 320x240 | Alternative common display |
| `Display_ST7796`         | ST7796             | 320x480 -> 480x320 | Large displays, landscape  |
| `Display_HX8357`         | HX8357             | 320x480            | Large displays, portrait   |
| `Display_ILI9325`        | ILI9325            | 240x320 -> 320x240 | Parallel interface         |
| `Display_SSD1306`        | SSD1306            | 128x64             | OLED monochrome display    |
| `Display_SH1106`         | SH1106             | 128x64             | OLED monochrome display    |

### Migration from Legacy System

**Old way (deprecated):**

```cpp
#define USE_ST7789  // Compile-time selection
#include <M1Shield.h>
M1Shield.begin();
```

**New way (recommended):**

```cpp
#include <Display_ILI9341.h>  // Runtime selection
#include <M1Shield.h>
Display_ILI9341 displayProvider;
M1Shield.begin(displayProvider);
```

### Display Information Access

Get display information from the provider:

```cpp
#include <Display_ILI9341.h>
#include <M1Shield.h>

Display_ILI9341 displayProvider;
M1Shield.begin(displayProvider);

// Access display info
const char* name = displayProvider.getName();      // "ILI9341 240x320"
uint16_t width = displayProvider.getScreenWidth();       // 320 (after rotation)
uint16_t height = displayProvider.getScreenHeight();     // 240 (after rotation)

// Also available from M1Shield
uint16_t w = M1Shield.getScreenWidth();         // Same as provider.getScreenWidth()
uint16_t h = M1Shield.getScreenHeight();        // Same as provider.getScreenHeight()
```

## Notes

- **Single Instance**: Use the global `M1Shield` instance, don't create additional instances
- **Initialization Required**: Always call `begin()` before using any shield functions
- **Input Polling**: Button and joystick state is read when methods are called
- **Memory Management**: Screen transitions automatically handle memory cleanup
- **Thread Safety**: Designed for single-threaded Arduino main loop usage
- **Display Compatibility**: Automatically adapts to different display types and resolutions

## Example

```cpp
#include <Display_ILI9341.h>  // Select your display provider
#include <M1Shield.h>

// Create display provider instance
Display_ILI9341 displayProvider;

void setup() {
    Serial.begin(115200);

    // Initialize M1Shield hardware with display provider
    M1Shield.begin(displayProvider);

    // Optional: Enable joystick input for screen actions
    // M1Shield.activateJoystick();

    // Verify initialization
    if (M1Shield.isDisplayInitialized()) {
        Serial.print("Display ready: ");
        Serial.println(displayProvider.getName());
        Serial.print("Resolution: ");
        Serial.print(displayProvider.getScreenWidth());
        Serial.print("x");
        Serial.println(displayProvider.getScreenHeight());

        // Draw welcome message
        Adafruit_GFX& gfx = M1Shield.getGFX();
        gfx.fillScreen(M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setTextSize(2);
        gfx.setCursor(10, 10);
        gfx.print("M1Shield Ready!");

        // Show display provider info on screen
        gfx.setTextSize(1);
        gfx.setCursor(10, 40);
        gfx.print("Provider: ");
        gfx.print(displayProvider.getName());

        M1Shield.setLEDColor(COLOR_GREEN);
    } else {
        Serial.println("Display initialization failed!");
        M1Shield.setLEDColor(COLOR_RED);
    }
}

// Alternative way to access display provider later in your code
void displayInfo() {
    if (M1Shield.isDisplayInitialized()) {
        // Access display provider through M1Shield
        DisplayProvider& provider = M1Shield.getDisplayProvider();

        Serial.print("Current display: ");
        Serial.println(provider.getName());
        Serial.print("Dimensions: ");
        Serial.print(provider.getScreenWidth());
        Serial.print("x");
        Serial.println(provider.getScreenHeight());

        // You can also access the graphics context through the provider
        Adafruit_GFX& gfx = provider.getGFX();
        gfx.fillScreen(M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setCursor(10, 10);
        gfx.print("Display: ");
        gfx.println(provider.getName());

        // Update the display (important for OLED displays)
        if (provider.display()) {
            Serial.println("Display updated successfully");
        }
        // Alternative: M1Shield.display();
    }
}void loop() {
    // Test all inputs with LED feedback
    if (M1Shield.isJoystickPressed()) {
        M1Shield.setLEDColor(COLOR_WHITE);
        Serial.println("Joystick button pressed");
    } else if (M1Shield.isMenuPressed()) {
        M1Shield.setLEDColor(COLOR_CYAN);
        Serial.println("Menu button pressed");
    } else if (M1Shield.isLeftPressed() || M1Shield.isRightPressed() ||
               M1Shield.isUpPressed() || M1Shield.isDownPressed()) {
        M1Shield.setLEDColor(COLOR_BLUE);
        Serial.println("Directional button pressed");
    } else if (!M1Shield.isJoystickCentered()) {
        M1Shield.setLEDColor(COLOR_MAGENTA);

        JoystickDirection dir = M1Shield.getJoystickDirection();
        Serial.print("Joystick moved: ");

        // Convert direction to string manually
        switch (dir) {
            case UP: Serial.print("UP"); break;
            case DOWN: Serial.print("DOWN"); break;
            case LEFT: Serial.print("LEFT"); break;
            case RIGHT: Serial.print("RIGHT"); break;
            case UP_LEFT: Serial.print("UP_LEFT"); break;
            case UP_RIGHT: Serial.print("UP_RIGHT"); break;
            case DOWN_LEFT: Serial.print("DOWN_LEFT"); break;
            case DOWN_RIGHT: Serial.print("DOWN_RIGHT"); break;
            default: Serial.print("UNKNOWN"); break;
        }
        Serial.println();
    } else {
        M1Shield.setLEDColor(COLOR_OFF);
    }

    delay(50);  // Small delay to prevent overwhelming serial output
}
```

## Logging

```cpp
void setLogger(ILogger &logger);  // Attach a logger
ILogger *getLogger() const;       // The attached logger, or nullptr
```

With no logger attached, diagnostics are discarded silently -- this is the
first thing to set up when something is not behaving. Any `ILogger` works:
`SerialLogger`, `SDCardLogger`, `LoggerScreen`, or a `CompositeLogger` fanning
out to several at once.

A screen takes the logger of `M1Shield` when it has none of its own: at its
construction, when it is passed to `setScreen()`, and, for the screen that is
active at that moment, when `setLogger()` is called. A screen that already has
a logger keeps it. `Model1` has its own `setLogger()`, which covers `Video`,
`ROM`, `Keyboard` and `Cassette`; the logger of `M1Shield` does not reach it.

```cpp
SerialLogger logger;

void setup() {
    Serial.begin(115200);
    M1Shield.setLogger(logger);
}
```

`M1Shield` also exposes the card select pin the SD helpers use:

```cpp
uint8_t getSDCardSelectPin() const;
```
