# SimpleRenderTargets Example

The display panel and a second render target that prints what the UI draws to the Serial Monitor.

## What You'll Learn

- That `M1Shield.begin()` registers the panel as render target 0
- How to register a further target with `getRenderManager().addRenderTarget()`
- How to write a small `RenderTarget` of your own (`MirrorTarget.h/.cpp`)
- That screen code stays as it is: its drawing runs once for each enabled target

## What It Does

- Registers a `MirrorTarget`, a 1-bit canvas of 128x64 pixels, as target 1 and prints "Serial mirror registered" and "Targets registered: 2" to Serial. Without memory for the canvas it prints "Serial mirror not registered" and counts one target.
- Opens a console titled "Render Targets" that writes four lines. The console breaks its lines for target 0, the panel, as consoles do; a target narrower than the panel, as the mirror of 128 pixels is, shows the first 21 columns of each line. So no line is longer than that.
- `loop()` calls `serialMirror.flush()`, which prints the canvas to Serial whenever a new frame has been drawn: one line of text for each row of pixels, `#` for a lit pixel and `.` for an unlit one.
- The mirror is small, so it gets the layout of a small display: a header of one line and no footer.
- The canvas costs 1024 bytes of SRAM. Printing one frame takes about 0.7 s at 115200 baud, and the buttons are not read meanwhile.

## Controls

None. The console has no back screen, and the sketch gives the buttons nothing to do.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `SimpleRenderTargets.ino`
- Serial Monitor at 115200 baud, wide enough for lines of 128 characters

## The Code

The mirror is registered after `begin()`, so that the panel is target 0, and only when its canvas exists:

```cpp
if (serialMirror.isValid() && M1Shield.getRenderManager().addRenderTarget(&serialMirror))
{
    Serial.println(F("Serial mirror registered"));
}
```

Printing is kept out of the drawing. The target only notes that it holds a new frame, and `loop()` prints it:

```cpp
M1Shield.loop();

// Print the frame drawn to the mirror, if there is a new one
serialMirror.flush();
```

## See Also

- [ComprehensiveRenderTargets](../ComprehensiveRenderTargets/README.md): switching targets at run time and a second panel
- [Render target examples](../README.md)
- [RenderTarget reference](../../../../docs/RenderTarget.md)
