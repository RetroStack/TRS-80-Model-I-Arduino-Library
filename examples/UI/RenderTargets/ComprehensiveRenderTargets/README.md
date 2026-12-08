# ComprehensiveRenderTargets Example

A screen that lists the registered render targets and switches each of them on and off. A serial mirror is the second target, so the sketch needs no extra hardware; the code for a second panel is in it and switched off.

## What You'll Learn

- How to register several render targets and read them back from the render manager
- How to switch a target on and off with `setEnabled()`
- How to add a second display panel with `M1Shield.addDisplay()`, and which pins it may use
- How to write a `RenderTarget` of your own that limits how often it prints

## What It Does

- Registers the panel as target 0 and a `MirrorTarget`, a 1-bit canvas of 128x64 pixels, after it. The number of targets is printed to Serial. The mirror lights a pixel by the rule of the library's 1-bit panels, from a luminance of 32.
- Shows `TargetsScreen`, a `ContentScreen` titled "Render Targets". Each target has a row with `[x]` or `[ ]` and its name, with `>` before the selected one; a row too long for the display ends in "...". A display that is not small shows the size of the target below its name.
- UP, DOWN and SELECT draw the rows again over themselves, without clearing the screen.
- SELECT switches the selected target. A target that is off is neither drawn to nor pushed. The only panel that is on stays on: SELECT then shows "Last panel stays on". With a second panel on, the first can be switched off, and its picture stops changing until SELECT switches it on again, while the other targets still get every new frame. A target that is switched off gets one last frame, in which its own row already reads `[ ]`, so the picture it keeps shows it as off, and so does every other target.
- `loop()` calls `serialMirror.flush()`. The mirror prints the last frame that was drawn, at most once every five seconds. Printing takes about 0.7 s at 115200 baud, and the buttons are not read meanwhile.
- The mirror is small, so it gets the layout of a small display: a header of one line and no footer.
- The canvas costs 1024 bytes of SRAM; `MirrorTarget(64, 32)` takes 256.

## Controls

The sketch does not activate the joystick. The screen sets its two hints as footer labels.

| Hint | Input | Action |
| --- | --- | --- |
| `[^v] Move` | UP, DOWN | Select the previous or next target, wrapping at the ends |
| `[S] Toggle` | SELECT, LEFT | Switch the selected target on or off |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveRenderTargets.ino`
- Serial Monitor at 115200 baud, wide enough for lines of 128 characters
- For the second panel only: an ST7735 panel, or another one with its provider in place of `Display_ST7735`; a 3.3 V panel needs level shifting (see [A Second Panel](#a-second-panel))

## A Second Panel

Set `SECOND_PANEL_PRESENT` to `true` and wire the panel to the SPI bus of the Mega (MOSI 51, SCK 52) and to the three pins named in the sketch: chip select 5, data/command 6 and reset 7.

> **Warning:** These five lines carry 5 V. The dividers of the shield serve the primary panel on header J4 and no other pin, so a panel made for 3.3 V, as many ST7735 modules are, needs a divider or a level shifter on its chip-select, data/command and reset lines, and on SCK and MOSI unless they come from pins 3 and 4 of J4. It also needs a 3.3 V supply, from the 3.3V pin of the Mega unless the module has a regulator of its own. Wired straight to the Mega pins it gets 5 V on its inputs, which can damage it. See [Shield Headers](../../../../docs/PinMapping.md#shield-headers).

- `addDisplay()` refuses a pin that the Model I bus or the shield uses, and a pin given for two lines. The sketch gives `M1Shield` a `SerialLogger` before `begin()`, so the reason, with the pin and what takes it, reaches Serial, followed by "Second panel not added (reason above)". Pass -1 for a line the panel does not have. An SPI panel cannot do without its data/command line, and an SSD1306 on SPI neither without its chip select: with -1 there the panel is not created.
- Pins 5, 6 and 7 have no other use in the code. On revision 1.5 of the shield they reach only the pads of the Mega connector ([Pins Free for Additional Panels](../../../../docs/PinMapping.md#pins-free-for-additional-panels)), and the schematic file, unlike the board file, joins 5 and 6 to J1 pins 30 and 38, ground of the Model I. Before you wire anything, check with a continuity tester that pins 5 and 6 reach neither of the two.
- Pin 17 is not free: the shield wires it to edge pin 39 of the Model I. Pins 20 and 21 are the I2C pins that the shield brings out on a header. Pin 53, the SS pin of the SPI bus, is not free either: `addDisplay()` accepts it, but every mount of the SD card makes it an output and drives it high.
- The second panel needs a reset line of its own, or none (-1). On the reset pin of the first panel, creating the second one would reset the first, and nothing sets that one up again; `addDisplay()` refuses that pin as well.

The switch is a `constexpr bool` and not an `#ifdef`, so that the code for the second panel is compiled and checked even while it is off.

## The Code

```cpp
if (SECOND_PANEL_PRESENT)
{
    if (M1Shield.addDisplay(secondPanel, SECOND_PANEL_CS, SECOND_PANEL_DC, SECOND_PANEL_RST))
    {
        Serial.println(F("Second panel registered"));
    }
    else
    {
        Serial.println(F("Second panel not added (reason above)"));
    }
}
```

The screen reads the targets from the render manager and switches one of them:

```cpp
RenderTarget *target = targets.getRenderTarget(_selected);
if (target)
{
    // The only panel that is on stays on: switched off, it would
    // show this screen no more, and nothing could be seen to switch
    // it on again
    if (target->isEnabled() && target->getProvider() != nullptr &&
        !otherPanelEnabled(targets, target))
    {
        notifyF(F("Last panel stays on"), 2000);
        return nullptr;
    }

    // Toggling the primary is allowed: it stops being drawn and
    // pushed, but it remains the layout authority.
    if (target->isEnabled())
    {
        // Redraw with the target as off while it is still on, so
        // that the last picture it keeps shows it as off, and so
        // does every other enabled target
        _switchingOff = target;
        _refreshContent();
        target->setEnabled(false);
        _switchingOff = nullptr;
    }
    else
    {
        // Redraw so the change is visible on every enabled target,
        // this one among them
        target->setEnabled(true);
        _refreshContent();
    }
}
```

## See Also

- [SimpleRenderTargets](../SimpleRenderTargets/README.md): the mirror alone
- [Render target examples](../README.md)
- [RenderTarget reference](../../../../docs/RenderTarget.md): what follows target 0, and the limits
- [Pin mapping](../../../../docs/PinMapping.md#m1shield-pins): the pins the shield uses
- [M1Shield reference](../../../../docs/M1Shield.md)
