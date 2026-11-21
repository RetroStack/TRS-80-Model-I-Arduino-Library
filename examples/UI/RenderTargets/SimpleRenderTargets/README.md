# Simple Render Targets

The smallest multi-target case: the panel, and a second target that mirrors the
UI to the Serial Monitor.

## What You'll Learn

- That `M1Shield.begin()` registers the display panel as render target 0
- That target 0 is the **layout authority** -- every size the UI computes comes
  from it, no matter what else is registered afterwards
- That ordinary drawing code reaches every enabled target without changing a
  single call site
- How to write a small `RenderTarget` of your own (`MirrorTarget.h/.cpp`) and
  register it once its canvas is known to exist

## What It Does

Opens a console screen and writes three lines. Those lines are drawn once by
your code and pushed to every registered target: the panel, and a 128x64
1-bit canvas that the sketch prints to the Serial Monitor as ASCII art each
time a new frame has been drawn. The sketch prints the target count, 2, to
Serial.

The canvas costs 1024 bytes of SRAM. Printing one frame takes about 0.7 s at
115200 baud, and the buttons are not read meanwhile.

## Wiring

Nothing beyond the shield and a display.

## Next

`ComprehensiveRenderTargets` adds a second physical panel on its own pins,
turning targets on and off at runtime, and a mirror that prints at most one
frame every few seconds.
