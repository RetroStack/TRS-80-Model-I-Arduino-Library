# RenderTarget

`RenderTarget` is the interface of a destination that the UI is drawn to. The panel of the shield is one, through [DisplayRenderTarget](DisplayRenderTarget.md); a second panel is another, and so is anything else that has an `Adafruit_GFX` to draw on, such as a canvas that is printed to the serial monitor. `M1Shield.begin(provider)` creates and registers the primary target. A sketch adds a panel with `M1Shield.addDisplay()`, or declares an object of its own class that implements this interface and registers it with [`M1Shield.getRenderManager().addRenderTarget()`](RenderManager.md#registering-targets).

## Table of Contents

- [Interface](#interface)
  - [Small Displays](#small-displays)
- [How a Target Is Drawn](#how-a-target-is-drawn)
- [Writing a Custom Target](#writing-a-custom-target)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Interface

```cpp
virtual const char *getName() const = 0;
virtual bool isEnabled() const = 0;
virtual void setEnabled(bool enabled) = 0;
virtual Adafruit_GFX &getGFX() = 0;
virtual uint16_t getScreenWidth() const = 0;
virtual uint16_t getScreenHeight() const = 0;
virtual uint16_t convertColor(uint16_t color) = 0;
virtual bool isMonochrome() const;
virtual bool display() = 0;
virtual DisplayProvider *getProvider() const;
static bool isSmallSize(uint16_t width, uint16_t height);
bool isSmallDisplay() const;
```

The eight methods marked `= 0` are what a target has to implement. The destructor is virtual.

- `getName()` returns a name for the target, which the log lines of `M1Shield` use.
- `isEnabled()` and `setEnabled()` read and set whether the target takes part. A target that is not enabled is neither drawn by `M1Shield.renderAll()` nor pushed by `M1Shield.display()`.
- `getGFX()` returns the `Adafruit_GFX` that the drawing goes to.
- `getScreenWidth()` and `getScreenHeight()` return the size of that surface in pixels. The UI lays itself out for it.
- `convertColor()` turns a 16-bit RGB565 color into the value this target draws with.
- `isMonochrome()` says whether the target only has lit and unlit pixels. Menus and button screens then draw their rows light on dark with the selection inverted (the 1-bit palette in `UITheme.h`), because the row grays of a color panel light the pixel just as the text does. A target that does not override it is treated as a color target; `M1Shield.isMonochrome()` answers for the target being drawn.
- `display()` pushes what has been drawn to the device and returns whether that worked. A target with a framebuffer transfers it here; one that draws directly has nothing to do.
- `getProvider()` returns the [DisplayProvider](DisplayProvider.md) behind the target, or `nullptr` for a target that is not a display panel, which is what it returns unless a target overrides it. `M1Shield.getDisplayProvider()` reads it.

### Small Displays

`isSmallSize()` is the single definition of the small-display rule: a display is small when either of its dimensions is 128 pixels or less. A panel of 160 x 128 is small, and so is one of 128 x 64. `isSmallDisplay()` is not virtual and applies the rule to the size of the target. `Screen::isSmallDisplay()` applies it to the size `M1Shield` reports, which is that of the target being drawn.

## How a Target Is Drawn

`M1Shield.begin(provider)` creates a `DisplayRenderTarget` around the display provider and registers it as target 0. From then on the display accessors of `M1Shield` read through the registry of render targets instead of through the provider:

- `getGFX()`, `getScreenWidth()`, `getScreenHeight()`, `convertColor()`, `isMonochrome()`, `getDisplayProvider()` and `isDisplayInitialized()` resolve to the active target: the one being drawn during a render pass, the primary one outside a pass.
- `display()` pushes the active target during a pass, and every enabled target outside one.

`M1Shield.renderAll()` runs a drawing operation once for each enabled target and nominates each in turn. The screens draw through it when they open and when they refresh, and every drawing call of theirs goes through those accessors, so a screen reaches every registered target without knowing that there is more than one. [The Render Pass](RenderManager.md#the-render-pass) has the details.

Layout adapts per target: `Screen::isSmallDisplay()` reads the size of the active target, so a 320 x 240 UI that is mirrored onto a 128 x 64 target picks up the small header, footer and progress bar there.

## Writing a Custom Target

Derive from `RenderTarget` and implement the eight pure virtual methods. The [Example](#example) is a complete one.

- **The surface**: A custom target has to supply its own `Adafruit_GFX`. `GFXcanvas1` is the practical choice on an ATmega2560: a 1-bit canvas costs `width * height / 8` bytes, 1024 for 128 x 64, where a 16-bit canvas of that size would not fit into the 8 KB of SRAM.
- **Allocation**: `GFXcanvas1` takes its buffer from the heap in its constructor, and `getBuffer()` returns `nullptr` when there was no memory. Do not register such a target.
- **Colors**: The UI passes RGB565 colors through `convertColor()`. For a 1-bit canvas return 1 where `rgb565IsMonoForeground()` of `utils.h` is `true` for the color and 0 otherwise, the rule of the library's 1-bit panels (see [Color Conversion](DisplayProvider.md#color-conversion)): the screens pick the colors of their text by it, so that the text stays readable. Override `isMonochrome()` to return `true`.
- **`display()`** is called from inside the render pass each time the UI has drawn. Keep it short; slow output is better taken note of there and done from the sketch's `loop()`.
- **Text wrap**: `renderAll()` switches text wrap off on the surface before every pass.
- **Lifetime**: Declare the target as a global. The registry keeps a pointer to it and never deletes it; a target has to outlive its registration, so remove it with `removeRenderTarget()` before it goes away.
- **Registration**: `M1Shield.getRenderManager().addRenderTarget(&target)` in `setup()`. Nothing is called on the target at that moment; it is drawn from the next pass on. A `DisplayRenderTarget` starts its panel blank in its own `begin()`, which `M1Shield.addDisplay()` calls. `M1Shield.begin(provider)` puts the panel of the shield in front of it as target 0, whichever of the two comes first.

## Notes

- **SRAM**: The registry is a fixed array of eight pointers inside `M1Shield`, 19 bytes with its bookkeeping as the compiler counts them, whether or not targets are registered. Registering a target costs nothing beyond what the target itself holds.
- **Target 0 is the layout authority**, enabled or not. Disabling the primary stops it being drawn and pushed, but outside a render pass the accessors of `M1Shield` still answer for it. Otherwise switching the panel off would lay the whole UI out anew for whatever target 1 happens to be.
- **Drawing outside a `Screen`**, directly in a sketch's `loop()`, reaches only the primary. Wrap it in `M1Shield.renderAll([] { ... })` to mirror it.
- **What is decided outside a pass is decided for the primary.** A value that a screen works out from `M1Shield.getScreenWidth()` or `getScreenHeight()` before it calls `renderAll()` is the primary's, and a secondary target of another size is drawn with it, possibly clipped or short.
- **Draw time grows with the number of targets**: two targets are two full draws.

## Example

A target that mirrors the UI into a 1-bit canvas and prints it to the serial monitor. It compiles as it stands; the output was not looked at for this page.

```cpp
#include <Adafruit_GFX.h>
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>
#include <utils.h> // rgb565IsMonoForeground()

Display_ST7789_320x240 displayProvider;

// Mirrors the UI into a canvas of 128 x 64 pixels (1024 bytes) and prints it to Serial
class SerialMirrorTarget : public RenderTarget {
private:
    GFXcanvas1 _canvas;
    bool _enabled;
    bool _pending; // A frame was pushed that print() has not written yet

public:
    SerialMirrorTarget() : _canvas(128, 64), _enabled(true), _pending(false) {}

    // False when the canvas got no memory
    bool isValid() const { return _canvas.getBuffer() != nullptr; }

    const char *getName() const override { return "Serial Mirror"; }
    bool isEnabled() const override { return _enabled; }
    void setEnabled(bool enabled) override { _enabled = enabled; }

    Adafruit_GFX &getGFX() override { return _canvas; }
    uint16_t getScreenWidth() const override { return _canvas.width(); }
    uint16_t getScreenHeight() const override { return _canvas.height(); }
    uint16_t convertColor(uint16_t color) override { return rgb565IsMonoForeground(color) ? 1 : 0; }
    bool isMonochrome() const override { return true; }

    // Called inside the render pass: only take note, print() does the work
    bool display() override {
        _pending = true;
        return true;
    }

    // Call from loop()
    void print() {
        if (!_pending) {
            return;
        }
        _pending = false;

        for (int16_t y = 0; y < _canvas.height(); y++) {
            for (int16_t x = 0; x < _canvas.width(); x++) {
                Serial.write(_canvas.getPixel(x, y) ? '#' : '.');
            }
            Serial.println();
        }
    }
};

SerialMirrorTarget mirror;

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }

    if (!mirror.isValid() || !M1Shield.getRenderManager().addRenderTarget(&mirror)) {
        Serial.println(F("Mirror not registered"));
    }

    // Drawn once for the panel and once for the mirror
    M1Shield.renderAll([] {
        Adafruit_GFX &gfx = M1Shield.getGFX();

        gfx.fillScreen(M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setCursor(0, 0);
        gfx.print(F("Hello"));
        M1Shield.display();
    });
}

void loop() {
    M1Shield.loop();
    mirror.print();
}
```

## See Also

- [RenderManager](RenderManager.md) - the registry and the render pass
- [DisplayRenderTarget](DisplayRenderTarget.md) - the built-in target for a display panel
- [DisplayProvider](DisplayProvider.md) - the panel abstraction a `DisplayRenderTarget` wraps
- [M1Shield](M1Shield.md) - `getRenderManager()`, `addDisplay()`, `renderAll()`, `getGFX()`, `display()`
- [Screen](Screen.md) - what draws through these targets
