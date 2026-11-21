# M1Shield Class

The `M1Shield` class provides a comprehensive hardware abstraction layer for the TRS-80 Model I Arduino Shield. It manages multi-display support through the DisplayProvider system, input handling (buttons and joystick), LED control, and screen management with a unified API that simplifies shield hardware interaction.

## Table of Contents

- [Constructor](#constructor)
- [Initialization](#initialization)
- [Display Provider System](#display-provider-system)
- [Display Management](#display-management)
  - [Display Access](#display-access)
  - [Screen Dimensions](#screen-dimensions)
  - [Display Update](#display-update)
  - [Color Conversion](#color-conversion)
- [Input Handling](#input-handling)
  - [Button Input](#button-input)
  - [Joystick Input](#joystick-input)
- [LED Control](#led-control)
- [Render Targets](#render-targets)
- [Buzzer](#buzzer)
- [Screen Management](#screen-management)
- [SD Card Detection](#sd-card-detection)
- [Cassette Interface](#cassette-interface)
- [Main Loop](#main-loop)
- [Hardware Status](#hardware-status)
- [Notes](#notes)
- [Example](#example)

## Constructor

```cpp
M1Shield()
```

Creates a new `M1Shield` instance. The shield is not initialized until `begin()` is called with a DisplayProvider.

## Initialization

### `bool begin()`

Initializes the shield hardware that does not depend on a display: button pins
with internal pull-ups, the analog joystick pins, the RGB LED pins and the
buzzer pin. Returns `true`.

This is the library's standard no-argument initialization entry point. It is
always safe to call, and shared setup added here in future releases reaches
existing sketches without changing their call sites. It does not initialize the
display - use `begin(DisplayProvider &)` for that, which calls this first.

### `bool begin(DisplayProvider &provider)`

Initializes all M1Shield hardware components using the specified display provider:

- Display subsystem (via DisplayProvider architecture)
- Button input pins with internal pull-ups
- Analog joystick pins
- RGB LED control pins
- Buzzer pin
- Hardware abstraction layer setup

```cpp
#include <Display_ILI9341.h>
#include <M1Shield.h>

Display_ILI9341 displayProvider;

void setup() {
    M1Shield.begin(displayProvider);
    // Hardware is now ready for use
}
```

Returns `true` when the panel was created and registered as the primary render target. Returns `false` when the panel could not be created (no memory for its driver, or a panel that does not answer) or could not be registered (no memory, or eight render targets registered already). One error line in the log then names the provider and the reason, and no line reports success.

After a `false` the shield has no display. Buttons, joystick, LEDs and buzzer work as after `begin()`. `isDisplayInitialized()` is `false`, and `getGFX()` and `getDisplayProvider()` hand out stand-ins that draw nothing (see [Display Access](#display-access)).

Calling `begin(provider)` again replaces the primary panel. The panel that was registered before is given up first, also when the new one then fails: creating a panel resets the one on the display pins.

## Display Provider System

The M1Shield uses a DisplayProvider architecture for flexible display support. Each display type has an optimized provider class:

### Available Display Providers

**TFT Color Displays:**

- **`Display_ST7789_240x240`** - Square ST7789 240x240 displays
- **`Display_ST7789_320x170`** - Wide ST7789 320x170 displays
- **`Display_ST7789_320x240`** - Landscape ST7789 320x240 displays
- **`Display_ST7735`** - Smaller ST7735 128x160 displays
- **`Display_ILI9341`** - ILI9341 240x320 displays (landscape: 320x240)
- **`Display_ST7796`** - Large ST7796 320x480 displays (landscape: 480x320)
- **`Display_HX8357`** - Large HX8357 320x480 displays
- **`Display_ILI9325`** - Parallel ILI9325 240x320 displays

**OLED Monochrome Displays:**

- **`Display_SSD1306`** - I2C/SPI SSD1306 128x64 OLED displays
- **`Display_SH1106`** - I2C/SPI SH1106 128x64 OLED displays

### Display Provider Benefits

- **Automatic Configuration**: Each provider handles optimal initialization, rotation, and color settings
- **Type Safety**: Compile-time verification of display compatibility
- **Performance**: Display-specific optimizations
- **Extensibility**: Easy to add new display types

### Example Display Provider Usage

```cpp
// Select your display provider (example using ILI9341)
#include <Display_ILI9341.h>
Display_ILI9341 displayProvider;

void setup() {
    // Initialize with provider
    M1Shield.begin(displayProvider);

    // Get display information
    Serial.print("Display: ");
    Serial.println(displayProvider.getName());        // "ILI9341 240x320"
    Serial.print("Size: ");
    Serial.print(displayProvider.getScreenWidth());         // 320 (after rotation)
    Serial.print("x");
    Serial.println(displayProvider.getScreenHeight());      // 240 (after rotation)
}
```

## Display Management

### Display Access

- **`Adafruit_GFX& getGFX()`** - Returns reference to graphics library for direct drawing
- **`DisplayProvider& getDisplayProvider()`** - Returns reference to the display provider instance

Both are safe to call without a display, that is, before `begin(provider)` and after one that returned `false`. `getGFX()` then returns a graphics context of 0 by 0 pixels: everything drawn to it is clipped away, and `width()` and `height()` are 0. `getDisplayProvider()` returns a provider named `"None"` that reports 0 by 0 pixels, whose `create()` and `display()` return `false` and whose `getGFX()` is that same empty context. `getDisplayProvider()` also returns it when the primary render target is not a display panel. The first such call logs one error; later ones are silent.

### Screen Dimensions

- **`uint16_t getScreenWidth()`** - Returns display width in pixels
- **`uint16_t getScreenHeight()`** - Returns display height in pixels

### Display Update

- **`bool display()`** - Updates the display (pushes framebuffer for OLED, validates for TFT)
- **`bool isDisplayInitialized()`** - Returns true if display initialization was successful

### Color Conversion

- **`uint16_t convertColor(uint16_t color)`** - Converts 16-bit RGB565 color values to the optimal format for the current display
- **`bool isMonochrome() const`** - Returns true if the current display only has lit and unlit pixels (SSD1306, SH1106); during `renderAll()` it answers for the target being drawn

### Display Updates and OLED Compatibility

The `display()` method is **REQUIRED** for OLED displays (SSD1306, SH1106) and optional for TFT displays:

- **OLED Displays**: Use a framebuffer architecture where drawing operations update RAM, and `display()` transfers the framebuffer to the physical screen
- **TFT Displays**: Drawing operations update the screen immediately, so `display()` simply returns `true`

**When display() is called automatically:**

- Screen opening (`Screen::open()`)
- Screen refreshing (`Screen::refresh()`)
- After drawing operations in built-in screen classes
- After text output in console/terminal/logger screens
- After menu navigation changes

**When you must call display() manually:**

- Custom drawing operations outside of screen classes
- Direct GFX operations in your application code

```cpp
// Example: Manual display update required
Adafruit_GFX& gfx = M1Shield.getGFX();

// Draw operations only update OLED framebuffer
gfx.fillRect(10, 10, 100, 50, M1Shield.convertColor(0xFFFF));
gfx.setTextColor(M1Shield.convertColor(0x0000));
gfx.setCursor(15, 25);
gfx.print("Hello OLED");

// REQUIRED: Push framebuffer to OLED display
M1Shield.display();
```

### Color Conversion System

The M1Shield provides automatic color conversion to ensure compatibility across different display types and color depths:

- `uint16_t convertColor(uint16_t color)`: Converts 16-bit RGB565 color values to the optimal format for the current display

**Why use convertColor():**

- **Display Compatibility**: Automatically handles different color depths (16-bit TFT vs 1-bit OLED)
- **Monochrome Support**: Converts RGB colors to appropriate monochrome values for OLED displays
- **Future Compatibility**: Ensures your code works with different display providers
- **Performance**: Optimized conversions per display type

**Color Conversion Examples:**

```cpp
Adafruit_GFX& gfx = M1Shield.getGFX();

// Always use convertColor() for cross-display compatibility
gfx.fillScreen(M1Shield.convertColor(0x0000));        // Black background
gfx.setTextColor(M1Shield.convertColor(0xFFFF));      // White text
gfx.fillRect(10, 10, 50, 30, M1Shield.convertColor(0xF800));  // Red rectangle
gfx.fillRect(70, 10, 50, 30, M1Shield.convertColor(0x07E0));  // Green rectangle
gfx.fillRect(130, 10, 50, 30, M1Shield.convertColor(0x001F)); // Blue rectangle

// Color conversion works with any RGB565 color
gfx.setTextColor(M1Shield.convertColor(0xFFE0));      // Yellow text
gfx.fillCircle(50, 100, 20, M1Shield.convertColor(0x07FF));   // Cyan circle
```

**Common RGB565 Color Values:**

- `0x0000` - Black
- `0xFFFF` - White
- `0xF800` - Red
- `0x07E0` - Green
- `0x001F` - Blue
- `0xFFE0` - Yellow
- `0xF81F` - Magenta
- `0x07FF` - Cyan

### Display Types

## Input Handling

### Button Input

Seven buttons are supported: Menu, Select, Up, Down, Left, Right, and the
joystick push button.

**Current State Methods (continuous reading):**

- **`bool isMenuPressed()`** - Menu/center button
- **`bool isSelectPressed()`** - Select button (activates the current item)
- **`bool isUpPressed()`** - Up directional button
- **`bool isDownPressed()`** - Down directional button
- **`bool isLeftPressed()`** - Left directional button
- **`bool isRightPressed()`** - Right directional button
- **`bool isJoystickPressed()`** - Joystick center button (push down)

**Event Detection Methods (one-shot, consuming):**

- **`bool wasMenuPressed()`** - Menu button was pressed since last call
- **`bool wasSelectPressed()`** - Select button was pressed since last call
- **`bool wasUpPressed()`** - Up button was pressed since last call
- **`bool wasDownPressed()`** - Down button was pressed since last call
- **`bool wasLeftPressed()`** - Left button was pressed since last call
- **`bool wasRightPressed()`** - Right button was pressed since last call
- **`bool wasJoystickPressed()`** - Joystick button was pressed since last call

**Timing:**

- **Debounce (40 ms on both edges)**: The first reading that finds a button down is its press. From then on the button counts as held until it has read up for 40 ms, so contacts that bounce as it goes down or as it comes up are one press. Taps are each reported as long as the button is let go for 40 ms between two of them.
- **Hold-to-repeat**: Up, Down, Left and Right repeat while they are held. `M1Shield.loop()` sends the action of such a button to the screen's `actionTaken()` on its press, again after 400 ms and then every 120 ms until it is let go: the delay and the rate of the joystick. Menu, Select and the joystick push button are sent once per press, however long they are held.
- **`was...Pressed()` never repeats**: it reports each press once, however long the button is held. A press it has reported is not sent to the screen and does not repeat there. `is...Pressed()` is the level of the pin at that moment and is not debounced.
- **Screen changes**: A button, or a direction of the joystick, that is still held when a new screen takes over sends nothing to that screen. It acts again once it has been let go (the joystick: has been at the center) and is pressed anew.

### Joystick Input

Analog joystick with direction detection, activation control, and raw value access:

- **`void activateJoystick()`** - Enable joystick for screen actions
- **`void deactivateJoystick()`** - Disable joystick for screen actions
- **`bool isJoystickActive()`** - Check if the joystick is enabled for screen actions
- **`JoystickDirection getJoystickDirection()`** - Get current direction
- **`bool isJoystickCentered()`** - Check if joystick is centered
- **`uint8_t getJoystickX()`** - Raw X value (0-255, 128 = center)
- **`uint8_t getJoystickY()`** - Raw Y value (0-255, 128 = center)

**Joystick Activation:**

By default, joystick input is **disabled** for screen actions. You can still read joystick values and button states, but they won't be sent to screens via `actionTaken()`. To enable joystick for screen navigation:

```cpp
void setup() {
    M1Shield.begin(displayProvider);

    // Enable joystick for screen actions (optional)
    M1Shield.activateJoystick();

    M1Shield.setScreen(new MyScreen());
}
```

When activated, joystick movements and button presses are sent to the current screen as `ActionTaken` flags.

**JoystickDirection Enum:**

- `CENTER` - Joystick is centered
- `UP` - Joystick moved up
- `DOWN` - Joystick moved down
- `LEFT` - Joystick moved left
- `RIGHT` - Joystick moved right
- `UP_LEFT` - Diagonal up-left
- `UP_RIGHT` - Diagonal up-right
- `DOWN_LEFT` - Diagonal down-left
- `DOWN_RIGHT` - Diagonal down-right

**Example Usage:**

```cpp
void loop() {
    JoystickDirection dir = M1Shield.getJoystickDirection();

    if (dir != CENTER) {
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

        Serial.print(" (X: ");
        Serial.print(M1Shield.getJoystickX());
        Serial.print(", Y: ");
        Serial.print(M1Shield.getJoystickY());
        Serial.println(")");
    }
}
```

## LED Control

RGB LED with predefined color constants:

- **`void setLEDColor(LEDColor color, uint8_t intensity = 255)`** - Set LED color using predefined constants with optional intensity
- **`void setLEDColor(uint8_t r, uint8_t g, uint8_t b)`** - Set LED color using custom RGB values

**LEDColor Constants:**

- `COLOR_OFF` - LED turned off
- `COLOR_RED` - Red color (errors, alerts)
- `COLOR_GREEN` - Green color (success, ready)
- `COLOR_BLUE` - Blue color (information, processing)
- `COLOR_YELLOW` - Yellow color (warnings)
- `COLOR_MAGENTA` - Magenta color (special states)
- `COLOR_CYAN` - Cyan color (active operations)
- `COLOR_WHITE` - White color (maximum brightness)

**Example Usage:**

```cpp
void updateLEDStatus() {
    if (M1Shield.isJoystickPressed()) {
        M1Shield.setLEDColor(COLOR_WHITE);
    } else if (M1Shield.isMenuPressed()) {
        M1Shield.setLEDColor(COLOR_CYAN);
    } else if (M1Shield.isLeftPressed() || M1Shield.isRightPressed()) {
        M1Shield.setLEDColor(COLOR_BLUE);
    } else if (!M1Shield.isJoystickCentered()) {
        M1Shield.setLEDColor(COLOR_MAGENTA);
    } else {
        M1Shield.setLEDColor(COLOR_OFF);
    }
}

void setup() {
    M1Shield.begin(displayProvider);

    // Optional: Enable joystick for screen actions
    // M1Shield.activateJoystick();

    M1Shield.setScreen(new MyScreen());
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

```cpp
RenderManager& getRenderManager();
```

```cpp
bool addDisplay(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst = -1);
template <typename F> void renderAll(F draw);
```

`begin(provider)` wraps the display provider in a `DisplayRenderTarget` and registers it as the primary render target. `getGFX()`, `getScreenWidth()`, `getScreenHeight()` and `convertColor()` resolve to whichever target is currently being drawn, so `renderAll()` can run one drawing operation across every enabled target **without any screen code changing**.

`addDisplay()` initializes an additional panel on its own pins and registers it. It refuses a panel that fails to initialize, a target that is registered already and a ninth target, and logs one error that names the panel and the reason.

It also refuses, before anything is driven, a chip-select, data/command or reset pin that already has a use: a pin of the Model I bus (see [Pin Mapping](PinMapping.md)), pin 17, which the shield wires to edge pin 39, and every pin the shield uses itself (buttons, joystick, LEDs, buzzer, cassette lines, SD card select, the SPI bus on 50 to 52, and the primary display's pins 8, 9 and 38). Creating a panel makes its pins outputs, so such a pin would be driven into the Model I or into the shield's own hardware; the primary's reset pin would reset the primary panel and leave it blank. The error names the pin and what it is. That leaves pins 5, 6, 7, 20, 21 and 53. Pass `-1` for a pin the panel does not have, for example chip select and data/command of an I2C panel, or a reset line that is not connected.

`renderAll()` switches text wrap off on each target before it draws to it, as `begin(provider)` and `addDisplay()` do when they create a panel. The UI cuts its own text off at the edge of a region, and a target that wraps would spill it onto the row below. A sketch that wants wrapped text on a target has to switch it on again after each pass.

The number of registered targets, the primary panel, panels added with `addDisplay()` and any other target together, is `M1Shield.getRenderManager().getRenderTargetCount()`.

See [RenderTarget](RenderTarget.md) for the interface and for writing a custom target.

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
