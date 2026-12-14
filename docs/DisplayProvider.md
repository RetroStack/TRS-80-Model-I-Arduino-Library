# DisplayProvider

`DisplayProvider` is the interface between the library and one display panel. A provider creates the Adafruit driver of its panel, hands out the `Adafruit_GFX` to draw with, reports the name and the size of the panel and converts colors for it. The library comes with a provider class for every panel in the table below. A sketch declares one as a global, for example `Display_ST7789_320x240 displayProvider;`, and passes it to [`M1Shield.begin(displayProvider)`](M1Shield.md#bool-begindisplayprovider-provider), which creates the panel on the display pins of the shield.

## Table of Contents

- [Available Providers](#available-providers)
- [Using a Provider](#using-a-provider)
- [Wiring](#wiring)
- [Provider Interface](#provider-interface)
- [Monochrome Panels](#monochrome-panels)
  - [Display Updates](#display-updates)
  - [Color Conversion](#color-conversion)
  - [Display_SSD1306](#display_ssd1306)
  - [Display_SH1106](#display_sh1106)
- [Base Classes](#base-classes)
  - [DisplayProviderBase](#displayproviderbase)
  - [DisplayProviderTFTCore](#displayprovidertftcore)
  - [DisplayProviderTFT](#displayprovidertft)
  - [DisplayProviderMono](#displayprovidermono)
- [Adding a Display](#adding-a-display)
  - [A Color TFT](#a-color-tft)
  - [A Monochrome Panel](#a-monochrome-panel)
  - [Adding It to the Library](#adding-it-to-the-library)
- [Troubleshooting](#troubleshooting)
  - [Nothing on the Panel](#nothing-on-the-panel)
  - [Compilation Errors](#compilation-errors)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Available Providers

Each class is declared in a header of its own name, `Display_ILI9341.h` for `Display_ILI9341`. Every cell is what that header says.

| Provider class           | Panel   | Size as oriented | Rotation | Pixels     | Bus                  | `getName()`                                    | Driver header        |
| ------------------------ | ------- | ---------------- | -------- | ---------- | -------------------- | ---------------------------------------------- | -------------------- |
| `Display_ST7789_240x240` | ST7789  | 240 x 240        | 0        | color      | SPI                  | `"ST7789 240x240"`                             | `Adafruit_ST7789.h`  |
| `Display_ST7789_320x170` | ST7789  | 320 x 170        | 3        | color      | SPI                  | `"ST7789 320x170"`                             | `Adafruit_ST7789.h`  |
| `Display_ST7789_320x240` | ST7789  | 320 x 240        | 3        | color      | SPI                  | `"ST7789 320x240"`                             | `Adafruit_ST7789.h`  |
| `Display_ST7735`         | ST7735  | 160 x 128        | 3        | color      | SPI                  | `"ST7735 160x128"`                             | `Adafruit_ST7735.h`  |
| `Display_ILI9341`        | ILI9341 | 320 x 240        | 3        | color      | SPI                  | `"ILI9341 320x240"`                            | `Adafruit_ILI9341.h` |
| `Display_ILI9325`        | ILI9325 | 320 x 240        | 3        | color      | SPI                  | `"ILI9325 320x240"`                            | `Adafruit_ILI9325.h` |
| `Display_ST7796`         | ST7796S | 480 x 320        | 1        | color      | SPI                  | `"ST7796S 480x320"`                            | `Adafruit_ST7796S.h` |
| `Display_HX8357`         | HX8357D | 320 x 480        | 0        | color      | SPI                  | `"HX8357D 320x480"`                            | `Adafruit_HX8357.h`  |
| `Display_SSD1306`        | SSD1306 | 128 x 64         | none set | monochrome | SPI (default) or I2C | `"SSD1306 128x64 SPI"`, `"SSD1306 128x64 I2C"` | `Adafruit_SSD1306.h` |
| `Display_SH1106`         | SH1106  | 128 x 64         | none set | monochrome | I2C (default) or SPI | `"SH1106 128x64 I2C"`, `"SH1106 128x64 SPI"`   | `Adafruit_SH110X.h`  |

- **Size as oriented** is width by height as `getScreenWidth()` and `getScreenHeight()` return them, which is the size of the drawing area after the provider has set the rotation in the next column. `Display_HX8357` is the only panel taller than wide.
- The UI switches to its small layout when either side is 128 pixels or less (see [RenderTarget](RenderTarget.md#small-displays)): that is `Display_ST7735`, `Display_SSD1306` and `Display_SH1106`.
- The two monochrome providers take the bus, and the address it has on I2C, as constructor arguments: see [Display_SSD1306](#display_ssd1306) and [Display_SH1106](#display_sh1106).
- **Driver header** is the Adafruit header the provider includes. The `depends` line of `library.properties` names the libraries these headers come from, next to the Adafruit GFX Library: Adafruit ST7735 and ST7789 Library (which has the ST7796S driver as well), Adafruit HX8357 Library, Adafruit ILI9341, Adafruit SSD1306 and Adafruit SH110X. `Adafruit_ILI9325.h` is not in one of those; a sketch that includes `Display_ILI9325.h` needs its driver installed as well.

## Using a Provider

1. Include the header of the provider that matches the panel, then `M1Shield.h`. For an OLED the constructor chooses the bus: [`Display_SSD1306`](#display_ssd1306) is on SPI and [`Display_SH1106`](#display_sh1106) on I2C unless it is told otherwise.
2. Declare one provider object as a global, one for each panel. `M1Shield` keeps a pointer to it, and a provider cannot be copied. A provider owns the one driver it draws through: `M1Shield.addDisplay()` and `begin()` refuse a provider that another render target draws through already.
3. Pass it to `M1Shield.begin()` in `setup()` and check the result.
4. Draw through `M1Shield.getGFX()`, pass every color through `M1Shield.convertColor()`, and finish with `M1Shield.display()`.

The [Example](#example) does all four. A sketch that uses the screen classes only needs the first three: the screens draw and update the panel themselves.

The provider can be asked directly as well. `getName()`, `getScreenWidth()` and `getScreenHeight()` answer at any time; `getGFX()` only once `begin()` has created the panel:

```cpp
void printPanel() {
    Serial.print(displayProvider.getName()); // "ST7789 320x240"
    Serial.print(F(": "));
    Serial.print(displayProvider.getScreenWidth()); // 320
    Serial.print('x');
    Serial.println(displayProvider.getScreenHeight()); // 240
}
```

## Wiring

`M1Shield.begin(provider)` creates the panel on fixed pins, the display pins in `src/M1Shield.cpp` and the SPI and I2C pins of the Mega:

| Line              | Arduino Mega pin | Used by                                 |
| ----------------- | ---------------- | --------------------------------------- |
| Chip select (CS)  | 9                | SPI panels                              |
| Data/command (DC) | 8                | SPI panels                              |
| Reset (RST)       | 38               | every panel; pulsed low before creation |
| SPI data (MOSI)   | 51               | SPI panels; shared with the SD card     |
| SPI clock (SCK)   | 52               | SPI panels; shared with the SD card     |
| I2C data (SDA)    | 20               | I2C panels                              |
| I2C clock (SCL)   | 21               | I2C panels                              |

These are the pins of the Mega, and they carry 5 V. The shield brings them to a panel on two headers. An SPI panel goes on J4, which supplies +3.3V and passes SCK, MOSI, reset, data/command and chip select through dividers, so that the panel gets about 3.0 V on them. An I2C panel goes on J5, which supplies +5V and has SDA and SCL as the Mega drives them. [Shield Headers](PinMapping.md#shield-headers) has the pin order of both.

> **Warning:** A panel made for 3.3 V must not be wired to the Mega pins of the table directly. Without the dividers of J4 it gets 5 V on its inputs, which can damage it.

An I2C panel ignores the chip-select and data/command pins it is given. A panel on SPI needs its data/command pin, and `Display_SSD1306` on SPI its chip select as well: given `-1` for one of them, `create()` returns `false` without making a driver, because the driver would look `-1` up in the pin tables of the Arduino core and write to whatever address it found there. A panel that is added to the primary one gets its own pins through [`M1Shield.addDisplay()`](M1Shield.md#bool-adddisplaydisplayrendertarget-target-int8_t-cs-int8_t-dc-int8_t-rst---1). [Pin Mapping](PinMapping.md#m1shield-pins) has every pin of the shield.

## Provider Interface

```cpp
virtual bool create(int8_t cs, int8_t dc, int8_t rst) = 0;
virtual void destroy() = 0;
virtual Adafruit_GFX &getGFX() = 0;
virtual bool display() = 0;
virtual uint16_t convertColor(uint16_t color) = 0;
virtual bool isMonochrome() const;
virtual const char *getName() const = 0;
virtual uint16_t getScreenWidth() const = 0;
virtual uint16_t getScreenHeight() const = 0;
```

- `create()` allocates the driver for the pins given and initializes the panel, rotation included. It returns `true` when the panel is ready to be drawn on. A sketch does not call it: `M1Shield.begin(provider)` and `M1Shield.addDisplay()` do, after they have pulsed the reset pin if there is one. The providers of the library free a driver from an earlier `create()` before they allocate the new one, and return `false` when there is no memory for it, and on SPI when the data/command pin is `-1`, or for `Display_SSD1306` the chip select. The monochrome ones also return `false` when the `begin()` of their driver fails, and on I2C when no panel answers at the address, and are then left without a driver: `Display_SH1106` learns that from its driver, `Display_SSD1306` asks the address itself once its driver has started. SPI has no answer to ask for, so a monochrome panel on SPI is not noticed when it is missing. The drivers of the color TFTs report nothing either, so those providers return `true` whether or not a panel is connected.
- `destroy()` frees the driver. Without one it does nothing. The providers of the library call it from their destructors, and the destructor of the interface is virtual.
- `getGFX()` returns the driver as the `Adafruit_GFX` to draw with. Without a driver, before a `create()` that returned `true` and after `destroy()`, the providers of the library hand out a surface of 0 by 0 pixels that draws nothing, the one `M1Shield.getGFX()` hands out when there is no display, so a panel whose `create()` failed draws nowhere. A provider of your own that derives from any of the [base classes](#base-classes) (`DisplayProviderBase`, `DisplayProviderTFTCore`, `DisplayProviderTFT`, `DisplayProviderMono`) does the same, as `DisplayProviderBase` implements it; one that implements `getGFX()` itself has to check.
- `display()` pushes what was drawn to the panel and returns whether that was done. A color TFT has nothing to push; its provider returns whether it has a driver. See [Display Updates](#display-updates) for the monochrome panels.
- `convertColor()` turns a 16-bit RGB565 color into the value the panel draws with. The color TFT providers return it unchanged; see [Color Conversion](#color-conversion) for the monochrome ones.
- `isMonochrome()` says whether the panel only has lit and unlit pixels. It is `false` unless a provider overrides it; `Display_SSD1306` and `Display_SH1106` return `true`.
- `getName()` returns the name of the panel as text, which the log lines of `M1Shield` use.
- `getScreenWidth()` and `getScreenHeight()` return the size of the drawing area in pixels, as the provider orients the panel. They are constants of the provider and do not need a created panel.

Before version 2.0.0, `getName()`, `getScreenWidth()` and `getScreenHeight()` were called `name()`, `width()` and `height()`. A provider written for an earlier version has to rename its overrides; the 2.0.0 entry of `CHANGELOG.md` has the details.

## Monochrome Panels

### Display Updates

`Display_SSD1306` and `Display_SH1106` draw into a framebuffer that their driver keeps in RAM: 128 x 64 pixels at one bit each, 1024 bytes on the heap from `create()` on. Drawing only changes that buffer. `display()` sends the whole buffer to the panel, and returns `false` when the provider has no driver.

- Nothing appears before `display()`. The screen classes of the library call `M1Shield.display()` after they have drawn; code that draws through `getGFX()` itself has to do it.
- Draw everything that belongs together first and call `display()` once. Every call transfers all 1024 bytes.
- On a color TFT each drawing call shows at once and `display()` transfers nothing, so code written for a monochrome panel works there unchanged.

### Color Conversion

`convertColor()` of the monochrome providers returns the driver's value for a lit pixel when the color has a luminance of 32 or more on a scale of 0 to 255, and the value for an unlit pixel below that. The luminance is the one of ITU-R BT.709: 0.2126 red, 0.7152 green and 0.0722 blue, each channel widened to 8 bits.

The threshold is low on purpose. A UI is light text on a dark background, and a saturated color has to stay visible:

| RGB565 color   | Luminance | Pixel |
| -------------- | --------- | ----- |
| `0xFFFF` white | 255       | lit   |
| `0x07E0` green | 182       | lit   |
| `0xF800` red   | 54        | lit   |
| `0x001F` blue  | 18        | unlit |
| `0x0000` black | 0         | unlit |

Pure blue is the one primary color that stays dark. Text or a shape that has to show on a monochrome panel needs a color with some red or green in it.

### Display_SSD1306

```cpp
explicit Display_SSD1306(bool useSPI = true, uint8_t i2cAddress = 0x3C);
bool createI2C(uint8_t i2cAddress = 0x3C, int8_t rst = -1);
```

A 128 x 64 SSD1306 panel on SPI or on I2C. The constructor chooses the bus: SPI by default, I2C with `false` as the first argument. A panel on I2C needs that `false`: without it the provider is on SPI, and `M1Shield.addDisplay(target, -1, -1)` is refused with `cannot create the panel`, because SPI needs a chip select and a data/command pin. The second argument is the I2C address, which the driver only reads in I2C mode. `getName()` returns `"SSD1306 128x64 SPI"` or `"SSD1306 128x64 I2C"` to match.

On I2C, `create()` asks the address once the driver has started the panel, with an empty transmission as an I2C scanner sends it, and returns `false` when nothing acknowledges: no panel on J5, or a panel at the other address. `M1Shield.begin(displayProvider)` then returns `false` and logs `cannot create the panel`, and the sketch draws on the stand-in that draws nothing, as with an SH1106 that does not answer. The question comes after the driver's `begin()`, which pulses the reset pin, so the panel is out of reset when it is asked. On SPI nothing is asked: `create()` returns `true` with or without a panel.

```cpp
#include <Display_SSD1306.h>
#include <M1Shield.h>

Display_SSD1306 displayProvider(false); // I2C at 0x3C; (false, 0x3D) for the other address

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("SSD1306 failed to initialize"));
    }

    Serial.println(displayProvider.getName()); // "SSD1306 128x64 I2C"
}

void loop() {
    M1Shield.loop();
}
```

`createI2C()` switches a provider to I2C at the given address at run time and creates the panel right away, with the reset pin given and no chip-select or data/command pin. The provider stays on I2C at that address when `M1Shield.begin()` or `addDisplay()` creates it again. Those calls pass their own reset pin, so a reset pin given to `createI2C()` only applies to that one call. With `M1Shield`, the constructor argument is all that is needed.

### Display_SH1106

```cpp
explicit Display_SH1106(bool useSPI = false, uint8_t i2cAddress = 0x3C);
bool createI2C(uint8_t i2cAddress = 0x3C, int8_t rst = -1);
```

A 128 x 64 SH1106 panel on I2C or on SPI. The default is the other way round than for the SSD1306: I2C without an argument, SPI with `true`. The second argument is the I2C address, 0x3C unless another is given, which the provider only uses in I2C mode: `Display_SH1106 displayProvider(false, 0x3D);` for a panel strapped to 0x3D. Two SH1106 panels on I2C need two addresses. `getName()` returns `"SH1106 128x64 I2C"` or `"SH1106 128x64 SPI"`. `create()` returns `false` when the driver finds no room for its 1024-byte framebuffer, from Adafruit SH110X 2.1.15 on; older versions of the driver go on without it and draw through a null pointer, see [Compatibility](Compatibility.md#dependencies). `createI2C()` works as it does for the [SSD1306](#display_ssd1306).

```cpp
#include <Display_SH1106.h>
#include <M1Shield.h>

Display_SH1106 displayProvider(true); // SPI; without the argument it is I2C

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("SH1106 failed to initialize"));
    }

    Serial.println(displayProvider.getName()); // "SH1106 128x64 SPI"
}

void loop() {
    M1Shield.loop();
}
```

`create()` of this provider waits for the panel to power up: one second on SPI and a little over one and a half on I2C, by the `delay()` calls in `Display_SH1106.h`. `M1Shield.begin(provider)` takes that long.

A provider cannot be copied, so `Display_SH1106 displayProvider = Display_SH1106(true);` does not compile. Write `Display_SH1106 displayProvider(true);`.

## Base Classes

Four class templates hold what the providers of the library have in common. A provider derives from `DisplayProviderTFT`, `DisplayProviderTFTCore` or `DisplayProviderMono` and adds what is its own.

### DisplayProviderBase

`DisplayProviderBase<TDisplay>`, in `DisplayProviderBase.h`, derives from `DisplayProvider` and owns the one driver object, of the type `TDisplay`.

- `_display` (protected) is the pointer to the driver, `nullptr` until `create()` has set it.
- `bool _reset(TDisplay *created)` (protected) frees the driver there is, takes over `created` and returns whether it is not null. Call it at the start of `create()`, after any test of the pins, before anything is called through the pointer, with a driver allocated by `new (std::nothrow)`: plain `new` on AVR runs the constructor on a null pointer when memory is out. The new driver is allocated before `_reset()` runs, so call `destroy()` before it, as the providers of the library do, or the old driver and the new one are on the heap together for a moment.
- `getGFX()` returns `*_display`, or the surface of 0 by 0 pixels while there is no driver, and `destroy()` deletes the driver and sets the pointer back to `nullptr`.
- The copy constructor and the copy assignment are deleted: a driver has one owner.
- There is no destructor. The class that derives from it has to call `destroy()` from its own.

### DisplayProviderTFTCore

`DisplayProviderTFTCore<TDisplay>`, in `DisplayProviderTFT.h`, derives from `DisplayProviderBase<TDisplay>` and is the base of seven of the eight color providers, all but `Display_ILI9325`.

- `display()` returns whether there is a driver.
- `convertColor()` returns the color unchanged: these panels take RGB565 as it is.
- It has no destructor, for the reason `DisplayProviderBase` has none: a destructor in a template keeps the vtable of that template, 26 bytes of RAM, in the sketch.

That leaves `create()`, `getName()`, `getScreenWidth()`, `getScreenHeight()` and a destructor that calls `destroy()` to the provider.

### DisplayProviderTFT

`DisplayProviderTFT<TDisplay>`, in `DisplayProviderTFT.h`, derives from `DisplayProviderTFTCore<TDisplay>` and is the base of `Display_ILI9325`.

- Its destructor calls `destroy()`, so a provider that derives from it needs none. That costs the 26 bytes of RAM above.

That leaves `create()`, `getName()`, `getScreenWidth()` and `getScreenHeight()` to the provider. A provider of your own can derive from it, as in [A Color TFT](#a-color-tft), or from `DisplayProviderTFTCore` with a destructor of its own that calls `destroy()`, which saves the 26 bytes.

### DisplayProviderMono

`DisplayProviderMono<TDisplay, litColor, unlitColor>`, in `DisplayProviderMono.h`, derives from `DisplayProviderBase<TDisplay>` and is the base of the two monochrome providers. `litColor` and `unlitColor` are the `uint16_t` values the driver calls a lit and an unlit pixel. `TDisplay` has to have the methods `display()` and `clearDisplay()`.

- `bool _started(bool begun)` (protected) is the last step of `create()`. `begun` says whether there is a driver and its `begin()` succeeded. If not, the driver is freed and the result is `false`; otherwise the framebuffer is cleared and the result is `true`.
- `display()` sends the framebuffer to the panel and returns `false` when there is no driver.
- `convertColor()` returns `litColor` or `unlitColor` by the rule in [Color Conversion](#color-conversion).
- `isMonochrome()` returns `true`.

That leaves `create()`, `getName()`, `getScreenWidth()`, `getScreenHeight()` and a destructor that calls `destroy()` to the provider.

## Adding a Display

A panel on a controller that an Adafruit driver exists for takes one small class. Both classes below compile as they stand against the drivers named in them, which are installed together with this library; neither was tried on a panel.

### A Color TFT

Derive from `DisplayProviderTFT`. This provider is for a 240 x 280 ST7789 panel turned to landscape, a size the library has no provider for:

```cpp
#include <Adafruit_ST7789.h>
#include <DisplayProviderTFT.h>
#include <M1Shield.h>

class Display_ST7789_280x240 : public DisplayProviderTFT<Adafruit_ST7789> {
public:
    bool create(int8_t cs, int8_t dc, int8_t rst) override {
        // The driver of an earlier create() goes first, so that the heap never holds two
        destroy();

        // The driver looks up the data/command pin in the pin tables of the core, which have no entry for -1.
        // With std::nothrow: nothing below runs without a driver
        if (dc < 0 || !_reset(new (std::nothrow) Adafruit_ST7789(cs, dc, rst))) {
            return false;
        }

        _display->init(240, 280, SPI_MODE0); // The size of the panel as it is built
        _display->setRotation(3);            // Landscape
        return true;
    }

    const char *getName() const override {
        return "ST7789 280x240";
    }

    // The size after the rotation above
    uint16_t getScreenWidth() const override {
        return 280;
    }

    uint16_t getScreenHeight() const override {
        return 240;
    }
};

Display_ST7789_280x240 displayProvider;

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

The `init()` of this driver returns nothing, so there is no result to check. Where the `begin()` of a driver does return one, hand it on as the monochrome provider below does.

The test of `dc` comes before the driver is made, as in the providers of the library. A driver on SPI looks its pins up in the pin tables of the Arduino core, which have no entry for `-1`: given one, it writes to whatever address it finds there. So a provider on SPI returns `false` without making a driver when such a pin is `-1`: the data/command pin always, and the chip select too where the driver looks that one up, as `Adafruit_SSD1306` does. `M1Shield.begin(provider)` always passes pin 8, but [`M1Shield.addDisplay()`](M1Shield.md#bool-adddisplaydisplayrendertarget-target-int8_t-cs-int8_t-dc-int8_t-rst---1) passes on the `-1` it is given.

### A Monochrome Panel

Derive from `DisplayProviderMono` and name the driver and its two pixel values. This provider is for a 128 x 128 SH1107 panel on I2C; its framebuffer takes 2048 bytes of the heap:

```cpp
#include <Wire.h>
#include <Adafruit_SH110X.h>
#include <DisplayProviderMono.h>
#include <M1Shield.h>

class Display_SH1107 : public DisplayProviderMono<Adafruit_SH1107, SH110X_WHITE, SH110X_BLACK> {
public:
    bool create(int8_t cs, int8_t dc, int8_t rst) override {
        destroy();
        _display = new (std::nothrow) Adafruit_SH1107(128, 128, &Wire, rst);

        // Frees the driver again when it is missing or its begin() fails
        return _started(_display && _display->begin(0x3C, true));
    }

    const char *getName() const override {
        return "SH1107 128x128 I2C";
    }

    uint16_t getScreenWidth() const override {
        return 128;
    }

    uint16_t getScreenHeight() const override {
        return 128;
    }

    // DisplayProviderMono leaves the release of the driver to the provider
    ~Display_SH1107() override {
        destroy();
    }
};

Display_SH1107 displayProvider;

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

An I2C panel has no chip-select and no data/command line, so `cs` and `dc` go unused here.

### Adding It to the Library

A provider that is to become part of the library goes into `src/` as `Display_<Name>.h`, as a header only: the Arduino build compiles every `.cpp` in `src/`, so a `.cpp` would fail in every sketch for which its driver is not installed. A color provider derives from `DisplayProviderTFTCore` rather than `DisplayProviderTFT`, and a monochrome one from `DisplayProviderMono`; each declares a destructor that calls `destroy()`, which saves the 26 bytes of RAM of `DisplayProviderTFT`'s vtable. Its `create()` calls `destroy()` first and makes the driver with `new (std::nothrow)`, as the two classes above do: a color provider hands it to `_reset()`, a monochrome one assigns it to `_display` and returns `_started()`. On SPI it returns `false` before it makes the driver when a pin the driver looks up is `-1`: the data/command pin, and the chip select where the driver looks that one up too, as the color TFT above does. These places name it:

- `keywords.txt`: the class name, one tab, `KEYWORD1`
- `Code-Structure.md`: the class and its methods; `extras/tools/index-check.py` reports what is missing in either
- the table in [Available Providers](#available-providers), and the tables of [Display Providers](Compatibility.md#display-providers) and [Fitting a Panel](Compatibility.md#fitting-a-panel) in Compatibility
- `.github/workflows/build.yml`: the `provider` matrix of the provider job, which compiles a sketch for each provider; the column "In the CI provider job" of Compatibility says whether it is in it
- a driver package that is new to the library, at one version, in `LIBRARIES` of the workflow, in `depends=` of `library.properties`, in `lib_deps` of `platformio.ini` and in the Dependencies table of Compatibility; `extras/tools/deps-check.py` compares the four. In `LIBRARIES` it goes where the install order keeps every pin, as the comment there says
- the driver table of [Troubleshooting](Troubleshooting.md#a-display-driver-is-missing), with the header the provider includes
- the panel-selection block at the top of the example sketches, changed in all of them with one scripted replacement; `extras/tools/panels-check.py` reports a copy that differs, and a provider of `src/` that the block, the three tables or the matrix leave out, which for the matrix is only `Display_ILI9325`

It does not go into `includes=` of `library.properties`. That line names `Model1.h` and `M1Shield.h` alone, and a sketch includes the header of the provider it uses itself.

## Troubleshooting

### Nothing on the Panel

1. Check that the provider matches the panel. No provider notices a panel of another kind: its `create()` succeeds all the same, on I2C as soon as anything answers at the address.
2. Check the result of `M1Shield.begin(displayProvider)`, and attach a logger first (see [Logging](M1Shield.md#logging)): the error line names the provider and the reason. Only `Display_SSD1306` and `Display_SH1106` on I2C notice a missing panel. With a color TFT, and with those two on SPI, the result is `true` even when no panel is connected.
3. Check the pins against [Wiring](#wiring).
4. On a monochrome panel, check that the bus the provider was constructed for is the one the panel is wired to, and that `display()` is called after drawing.

### Compilation Errors

- **"cannot declare variable 'displayProvider' to be of abstract type 'DisplayProvider'"**: `DisplayProvider` is the interface. Declare one of the classes in [Available Providers](#available-providers).
- **"Adafruit_....h: No such file or directory"**: the library of the driver that the provider includes is not installed.
- **"use of deleted function"** at a line that copies a provider: providers cannot be copied. Pass them by reference.

## Notes

- **Memory**: A color provider object is 4 bytes, `Display_SH1106` 24 and `Display_SSD1306` 25, as the compiler counts them. `create()` allocates the driver on the heap, and for a monochrome panel the driver allocates its framebuffer there too (1024 bytes for 128 x 64, by the allocation in the driver's source).
- **Creating a panel again**: `create()` frees the driver of an earlier `create()` before it allocates the new one, except in `Display_ILI9325`, which allocates first, so that for a moment the heap holds both.
- **`Display_ILI9325` is the stated exception** to `new (std::nothrow)`: its `create()` allocates the driver with a plain `new`. On AVR a plain `new` that finds no memory runs the constructor on a null pointer, so creating this panel without memory to spare can crash. The header is left as it is: its driver is not published, and no build of this repository can compile a change to it.
- **Time**: `create()` of `Display_SH1106` waits 1 s on SPI and 1.55 s on I2C (counted from the `delay()` calls in its header).
- **No detection on a TFT or on SPI**: the color providers, and `Display_SSD1306` and `Display_SH1106` on SPI, cannot tell a missing panel from a working one. On I2C those two return `false` from `create()` when no panel answers at the address.
- **Not measured**: drawing and update speeds of the panels were not measured for this page.

## Example

```cpp
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>

Display_ST7789_320x240 displayProvider;

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
        return;
    }

    Serial.println(displayProvider.getName()); // "ST7789 320x240"

    Adafruit_GFX &gfx = M1Shield.getGFX();

    gfx.fillScreen(M1Shield.convertColor(0x0000));
    gfx.setTextColor(M1Shield.convertColor(0xFFFF));
    gfx.setCursor(10, 10);
    gfx.print(F("Hello World!"));

    M1Shield.display(); // A monochrome panel shows nothing before this
}

void loop() {
    M1Shield.loop();
}
```

## See Also

- [M1Shield](M1Shield.md) - `begin(provider)`, `getGFX()`, `convertColor()` and `display()`
- [DisplayRenderTarget](DisplayRenderTarget.md) - the render target that wraps a provider, and a second panel
- [RenderTarget](RenderTarget.md) - the interface the UI draws through, and the small-display rule
- [Pin Mapping](PinMapping.md) - the pins of the shield
- [Screen](Screen.md) - screens that draw on whatever panel the provider is for
