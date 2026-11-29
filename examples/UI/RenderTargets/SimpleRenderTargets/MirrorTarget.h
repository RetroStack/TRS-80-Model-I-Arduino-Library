/*
 * MirrorTarget.h - A render target that mirrors the UI to the serial monitor
 *
 * A custom RenderTarget in its smallest form. It owns a 1-bit offscreen
 * canvas, so it receives the same drawing the panel does, and prints that
 * canvas to Serial as ASCII art.
 *
 * MEMORY: a GFXcanvas1 costs width * height / 8 bytes of SRAM: 1024 bytes
 * for the 128x64 of this sketch, an eighth of what the Mega has.
 *
 * TIME: printing a frame holds the sketch up until the port has taken it.
 * A 128x64 frame is 64 lines of 130 bytes, about 0.7 s at 115200 baud, and
 * the buttons are not read meanwhile.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef MIRROR_TARGET_H
#define MIRROR_TARGET_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <RenderTarget.h>

class MirrorTarget : public RenderTarget
{
private:
    GFXcanvas1 _canvas;
    bool _enabled;
    bool _pending; // A frame has been drawn that flush() has not printed yet

public:
    MirrorTarget(uint16_t width, uint16_t height); // Constructor with the size of the canvas in pixels

    bool isValid() const; // Whether the canvas was allocated; check it before registering the target
    void flush();         // Print the canvas to Serial if it holds a frame not printed yet; call it from loop()

    // RenderTarget
    const char *getName() const override;           // Name of the target
    bool isEnabled() const override;                // Whether the target is drawn to; never without a canvas
    void setEnabled(bool enabled) override;         // Switch the target on or off
    Adafruit_GFX &getGFX() override;                // The canvas to draw on
    uint16_t getScreenWidth() const override;       // Width of the canvas in pixels
    uint16_t getScreenHeight() const override;      // Height of the canvas in pixels
    uint16_t convertColor(uint16_t color) override; // 1 for a color the library lights on a 1-bit panel
    bool isMonochrome() const override;             // Always true: lit and unlit pixels only
    bool display() override;                        // Take note that the canvas holds a new frame
};

#endif /* MIRROR_TARGET_H */
