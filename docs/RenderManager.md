# RenderManager

`RenderManager` is the registry of the [render targets](RenderTarget.md) the UI is drawn to, and it keeps track of which of them is being drawn at the moment. `M1Shield` owns the one there is. A sketch reaches it with `M1Shield.getRenderManager()` and needs it to register a target of its own, to switch a target off or to go through the targets. There is nothing to initialize: it is empty until `M1Shield.begin(provider)` registers the panel of the shield.

## Table of Contents

- [Getting the Manager](#getting-the-manager)
- [Registering Targets](#registering-targets)
- [Pushing](#pushing)
- [The Render Pass](#the-render-pass)
- [Disabling a Target](#disabling-a-target)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Getting the Manager

```cpp
RenderManager &getRenderManager();
```

This method of `M1Shield` returns the manager. Keep the reference or call it each time; the manager lives as long as `M1Shield` does.

## Registering Targets

```cpp
static const uint8_t MAX_RENDER_TARGETS = 8;

bool addRenderTarget(RenderTarget *target);
bool insertRenderTarget(RenderTarget *target, uint8_t index);
bool removeRenderTarget(RenderTarget *target);
void clearRenderTargets();
uint8_t getRenderTargetCount() const;
RenderTarget *getRenderTarget(uint8_t index) const;
RenderTarget *getPrimaryRenderTarget() const;
```

Up to eight targets can be registered; the limit is `RenderManager::MAX_RENDER_TARGETS`. The order matters: target 0 is the primary one. Outside a render pass the display accessors of `M1Shield` answer for it, so it is the target the UI is laid out for.

- `addRenderTarget()` registers a target behind the ones there are. It returns `false` for `nullptr`, for a target that is registered already and when eight are. Nothing is called on the target: no pin is checked and no panel is created. For a display panel use [`M1Shield.addDisplay()`](M1Shield.md#bool-adddisplaydisplayrendertarget-target-int8_t-cs-int8_t-dc-int8_t-rst---1), which does both.
- `insertRenderTarget()` registers a target at `index` and moves the targets from there on one place back. An index past the last target registers it behind them. It refuses what `addRenderTarget()` refuses. A target inserted at index 0 becomes the primary; `M1Shield.begin(provider)` uses this to put the panel of the shield in front of targets that were registered before it.
- `removeRenderTarget()` takes a target out and moves the ones behind it up. It returns `false` for `nullptr` and for a target that is not registered. Removing target 0 makes the next one the primary. Removing the target of the render pass that is running ends its nomination.
- `clearRenderTargets()` takes all targets out and ends a render pass. That includes the panel `M1Shield.begin(provider)` registered, which only another `begin(provider)` registers again; until then the screens draw on no target, while `M1Shield.getGFX()` and the other display accessors answer for that panel and `M1Shield.display()` pushes it.
- `getRenderTargetCount()` returns how many targets are registered.
- `getRenderTarget()` returns the target at an index, or `nullptr` when there is none at that index.
- `getPrimaryRenderTarget()` returns target 0, or `nullptr` when no target is registered.

The manager does not own the targets and never deletes one. `M1Shield` owns the `DisplayRenderTarget` it registers in `begin(provider)`; the sketch owns what it adds. A target has to outlive its registration.

## Pushing

```cpp
bool displayAll();
```

Calls `display()` on every enabled target, in index order from target 0 up, and returns `true` when none of them failed. With no enabled target there is nothing to push, which is not a failure. [`M1Shield.display()`](M1Shield.md#display-update) pushes the same targets outside a render pass and logs the first that failed; with no target registered it pushes the panel of `begin(provider)` instead.

## The Render Pass

```cpp
RenderTarget *getActiveTarget() const;
RenderTarget *getPassTarget() const;
bool inRenderPass() const;
void beginRenderPass(RenderTarget *target);
void endRenderPass();
```

A render pass is the time during which one target is nominated as the one being drawn. While it lasts, `M1Shield.getGFX()`, `getScreenWidth()`, `getScreenHeight()`, `convertColor()`, `isMonochrome()`, `getDisplayProvider()` and `isDisplayInitialized()` answer for that target, which is how drawing code that knows nothing about render targets reaches each of them.

[`M1Shield.renderAll(draw)`](M1Shield.md#void-renderalldrawfn-draw) runs the passes. For every registered target, from the highest index down to target 0, the primary, it:

1. skips the target when it is not enabled, so that it is neither drawn nor pushed
2. nominates it with `beginRenderPass()`
3. switches text wrap off on its `Adafruit_GFX`
4. calls `draw()`

After the last target it calls `endRenderPass()`. These rules follow from that:

- **The callable pushes.** `renderAll()` itself pushes nothing. `M1Shield.display()` inside the callable pushes the nominated target and no other, so end the callable with it.
- **The primary is drawn last.** Whatever the drawing code leaves behind in its own variables, a width it worked out for instance, ends up being the primary's.
- **Nested calls do not multiply.** A `renderAll()` inside the callable runs its callable once, for the target that is nominated, and leaves the pass as it is.
- **Screens use it.** `Screen::open()` and `Screen::refresh()` draw the screen through `renderAll()` and push each target.
- **Text wrap is off in every pass**, on every target. The UI cuts its own text off at the edge of a region.

> **Never let an `Adafruit_GFX &`, a size or a color taken outside cross into the callable, by reference or by value.** Resolve `getGFX()` inside it. A reference taken beforehand is the primary's, so every target would draw onto the primary's surface, and the code compiles all the same. A local that the callable captures by reference to collect a result over the targets is safe: the callable runs before `renderAll()` returns.

```cpp
void redrawCorner() {
    M1Shield.renderAll([] {
        Adafruit_GFX &gfx = M1Shield.getGFX(); // Resolved inside the callable

        gfx.fillRect(0, 0, 40, 10, M1Shield.convertColor(0x0000));
        M1Shield.display(); // The callable pushes
    });
}
```

The five methods are the state behind this:

- `getActiveTarget()` returns the nominated target during a pass and the primary outside one, whether or not the primary is enabled. It is `nullptr` when no target is registered.
- `getPassTarget()` returns the nominated target, or `nullptr` outside a pass.
- `inRenderPass()` is `true` while a target is nominated.
- `beginRenderPass()` nominates a target and `endRenderPass()` ends the nomination. `renderAll()` calls them, and a sketch normally does not. `beginRenderPass()` checks nothing: it takes a target that is not registered or not enabled as well, and a pass begun by hand lasts until `endRenderPass()`.

## Disabling a Target

`setEnabled(false)` on a target takes it out of the passes without taking it out of the registry: `renderAll()` does not draw it and `display()` does not push it.

```cpp
void pausePanel(bool paused) {
    RenderTarget *panel = M1Shield.getRenderManager().getPrimaryRenderTarget();

    if (panel) {
        panel->setEnabled(!paused);
    }
}
```

A disabled primary is still the primary. Outside a pass the accessors of `M1Shield` keep answering for it, so the layout does not change, and code that draws through `M1Shield.getGFX()` outside a pass still draws on it. Enabling a target does not redraw it: call `refresh()` on the current screen. A console keeps no copy of its text, so a [LoggerScreen](LoggerScreen.md#log-buffer) is empty after it; `replayLogBuffer()` then draws its buffered lines again.

## Notes

- **SRAM**: The manager is 19 bytes inside `M1Shield`, as the compiler counts them: eight pointers, the count and the nominated target. It allocates nothing, and a registered target costs nothing beyond itself.
- **Register and remove outside a pass.** `renderAll()` walks the registry by index while it runs, so a target that is added or removed from inside the callable can be drawn twice or not at all in that pass.
- **Draw time grows with the number of targets**: every enabled target is one full run of the drawing code.

## Example

```cpp
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>

Display_ST7789_320x240 displayProvider;

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }

    // List what is registered: the panel of the shield is target 0
    RenderManager &targets = M1Shield.getRenderManager();

    for (uint8_t i = 0; i < targets.getRenderTargetCount(); i++) {
        RenderTarget *target = targets.getRenderTarget(i);

        Serial.print(i);
        Serial.print(F(": "));
        Serial.print(target->getName());
        Serial.print(' ');
        Serial.print(target->getScreenWidth());
        Serial.print('x');
        Serial.print(target->getScreenHeight());
        Serial.println(target->isEnabled() ? F(" enabled") : F(" disabled"));
    }

    // Draw on each of them
    M1Shield.renderAll([] {
        Adafruit_GFX &gfx = M1Shield.getGFX();

        gfx.fillScreen(M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setCursor(0, 0);
        gfx.print(M1Shield.getScreenWidth());
        M1Shield.display();
    });
}

void loop() {
    M1Shield.loop();
}
```

## See Also

- [RenderTarget](RenderTarget.md) - the interface each registered target implements
- [DisplayRenderTarget](DisplayRenderTarget.md) - the built-in target for a display panel
- [M1Shield](M1Shield.md) - `addDisplay()`, `renderAll()`, `getRenderManager()`
- [Screen](Screen.md) - what is drawn in a render pass
