# DisplayRenderTarget

`DisplayRenderTarget` is the [render target](RenderTarget.md) for a display panel: it draws through a [DisplayProvider](DisplayProvider.md). `M1Shield.begin(provider)` creates the one for the panel of the shield and registers it as target 0, so a sketch with one panel never names this class. A sketch with a second panel declares a provider and a `DisplayRenderTarget` for it as globals and hands the target to `M1Shield.addDisplay()`.

## Table of Contents

- [Constructor](#constructor)
- [Bringing Up the Panel](#bringing-up-the-panel)
- [Provider Access](#provider-access)
- [RenderTarget Methods](#rendertarget-methods)
- [Adding a Second Panel](#adding-a-second-panel)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
explicit DisplayRenderTarget(DisplayProvider &provider);
```

The provider is taken by reference and is required: a target with no surface to draw on has no valid meaning, so it cannot be constructed in that state. The target does not own the provider and does not copy it; the provider has to exist for as long as the target does. The constructor touches no pin, and the target starts enabled. The destructor leaves the provider alone.

## Bringing Up the Panel

```cpp
bool begin(int8_t cs, int8_t dc, int8_t rst = -1);
```

Resets the panel, creates it, switches its text wrap off and starts it blank:

1. With a reset pin, `rst` of 0 or more, the pin becomes an output and is held low for 50 ms and high for 50 ms.
2. The provider's `create(cs, dc, rst)` is called. When it fails, `begin()` returns `false`.
3. Text wrap is switched off on the provider's `Adafruit_GFX`.
4. The panel is filled in the background of the screens, black, and pushed, so that until the first screen draws it shows neither the noise of its memory after power-up nor the picture of the run before a reset. The result is `true`.

`M1Shield.begin(provider)` and `M1Shield.addDisplay()` call it. A sketch does not have to: `addDisplay()` checks the pins first and registers the target as well. Pass `-1` for `rst` when the panel has no reset line of its own.

Do not register a target whose `begin()` has not succeeded, as `RenderManager::addRenderTarget()` would let you. Its provider has no driver: with the providers of the library it draws nothing and its `display()` fails: [`M1Shield.display()`](M1Shield.md#display-update) logs an error that names it on every push the sketch makes outside `renderAll()`, and once in the life of the sketch for the pushes inside it, which is where the screens push; a provider of your own may not check.

## Provider Access

```cpp
void setDisplayProvider(DisplayProvider &provider);
DisplayProvider &getDisplayProvider() const;
DisplayProvider *getProvider() const override;
```

- `setDisplayProvider()` makes the target draw through another provider from then on. It neither creates the panel of the new provider nor frees that of the old one, and owns neither.
- `getDisplayProvider()` returns the provider the target draws through.
- `getProvider()` returns the same provider as a pointer, which is never null. It is the accessor of the `RenderTarget` interface that `M1Shield.getDisplayProvider()` reads.

## RenderTarget Methods

```cpp
const char *getName() const override;
bool isEnabled() const override;
void setEnabled(bool enabled) override;
Adafruit_GFX &getGFX() override;
uint16_t getScreenWidth() const override;
uint16_t getScreenHeight() const override;
uint16_t convertColor(uint16_t color) override;
bool isMonochrome() const override;
bool display() override;
```

`isEnabled()` and `setEnabled()` read and set the target's own flag. The other seven pass the question on to the provider: `getName()` is the provider's `getName()`, and so on. [RenderTarget](RenderTarget.md#interface) says what each of them is for.

## Adding a Second Panel

Use `M1Shield.addDisplay()` rather than registering the target directly: it validates the pins and calls `begin()` on the target, neither of which `RenderManager::addRenderTarget()` does. It refuses a pin of the Model I bus and a pin the shield uses itself; see [addDisplay()](M1Shield.md#bool-adddisplaydisplayrendertarget-target-int8_t-cs-int8_t-dc-int8_t-rst---1) for the pins that are free.

Each panel needs a provider object of its own, also two panels of one kind. A provider owns the one driver it draws through, and a second `create()` would take it from the first panel: `addDisplay()` refuses a target whose provider another render target draws through already, and `begin(provider)` refuses a provider that an added panel uses, each with an error that says so.

A second panel must not share the primary's reset line. `begin()` pulses the reset pin it is given, which would reset the primary panel and leave it blank with nothing to initialize it again. `addDisplay()` refuses that pin rather than letting it happen; pass `-1` for a panel with no reset line of its own.

Two SPI panels share the data and clock lines of the SPI bus. Each needs a chip-select and a data/command pin of its own. `addDisplay()` refuses a pin given twice in one call, a chip select that is the data/command pin or a reset pin that is one of them, and a panel on SPI given `-1` for its data/command pin is not created.

> **Warning:** The shield converts levels for the primary panel only. Its header J4 brings SCK, MOSI, reset, data/command and chip select down to about 3.0 V. The pins a second panel gets from `addDisplay()` pass no divider and carry 5 V, as SCK and MOSI do everywhere but at pins 3 and 4 of J4. A panel made for 3.3 V needs a divider or a level shifter on each of its lines and a 3.3 V supply; wired straight to the Mega pins it gets 5 V on its inputs, which can damage it. See [Shield Headers](PinMapping.md#shield-headers).

The order of the two calls does not decide which panel is the primary: `M1Shield.begin(provider)` puts its panel at index 0 also when `addDisplay()` ran first.

## Notes

- **SRAM**: A `DisplayRenderTarget` is 5 bytes, as the compiler counts them. The provider, its driver and, for a monochrome panel, the framebuffer come on top (see [DisplayProvider](DisplayProvider.md#notes)).
- **Draw time**: With two panels the UI is drawn twice, once for each.
- **Different sizes**: Each panel is laid out for its own size while it is drawn. What a screen decides outside the render pass, it decides for the primary (see [RenderTarget](RenderTarget.md#notes)).
- **No detection on a TFT or on SPI**: `begin()`, and with it `addDisplay()`, succeeds for a color TFT provider, and for `Display_SSD1306` or `Display_SH1106` on SPI, whether or not a panel is connected. On I2C those two fail when no panel answers at the address.

## Example

A second panel, an ST7735, next to the panel of the shield. The sketch compiles as it stands; it was not run with two panels for this page. Its three pins carry 5 V, and so do SCK and MOSI at the Mega: a panel made for 3.3 V needs the level conversion described under [Adding a Second Panel](#adding-a-second-panel).

```cpp
#include <Display_ST7789_320x240.h>
#include <Display_ST7735.h>
#include <M1Shield.h>

Display_ST7789_320x240 displayProvider;

// The second panel: its provider, and the target that draws through it
Display_ST7735 secondProvider;
DisplayRenderTarget secondPanel(secondProvider);

// Pins that neither the Model I bus nor the shield uses. They carry 5 V:
// a 3.3 V panel needs a divider or a level shifter on each of them.
constexpr int8_t SECOND_PANEL_CS = 5;
constexpr int8_t SECOND_PANEL_DC = 6;
constexpr int8_t SECOND_PANEL_RST = 7; // -1 for a panel without a reset line

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }

    if (!M1Shield.addDisplay(secondPanel, SECOND_PANEL_CS, SECOND_PANEL_DC, SECOND_PANEL_RST)) {
        Serial.println(F("Second panel not added"));
    }

    // Each panel shows its own name
    M1Shield.renderAll([] {
        Adafruit_GFX &gfx = M1Shield.getGFX();

        gfx.fillScreen(M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setCursor(0, 0);
        gfx.print(M1Shield.getDisplayProvider().getName());
        M1Shield.display();
    });
}

void loop() {
    M1Shield.loop();
}
```

## See Also

- [RenderTarget](RenderTarget.md) - the interface this implements
- [RenderManager](RenderManager.md) - the registry it is added to
- [DisplayProvider](DisplayProvider.md) - what it draws through
- [M1Shield](M1Shield.md) - `begin(provider)` and `addDisplay()`
