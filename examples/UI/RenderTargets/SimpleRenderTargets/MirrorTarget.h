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
    MirrorTarget(uint16_t width, uint16_t height)
        : _canvas(width, height), _enabled(true), _pending(false)
    {
    }

    // True when the canvas was allocated. Check this before registering the
    // target: the allocation can fail, and the line-drawing helpers of
    // GFXcanvas1 do not check their buffer.
    bool isValid() const { return _canvas.getBuffer() != nullptr; }

    // ---- RenderTarget ----

    const char *getName() const override { return "Serial Mirror"; }

    // A target without a canvas reports "not enabled", so that it is never
    // drawn to.
    bool isEnabled() const override { return _enabled && isValid(); }

    void setEnabled(bool enabled) override { _enabled = enabled; }

    Adafruit_GFX &getGFX() override { return _canvas; }

    uint16_t getScreenWidth() const override { return (uint16_t)_canvas.width(); }
    uint16_t getScreenHeight() const override { return (uint16_t)_canvas.height(); }

    // One bit per pixel: anything that is not black becomes a set pixel.
    uint16_t convertColor(uint16_t color) override { return color ? 1 : 0; }

    // Lit and unlit pixels only, so menus and buttons use their 1-bit palette.
    bool isMonochrome() const override { return true; }

    // Take note that the canvas holds a new frame. Printing is left to
    // flush(): a screen may push several times while it draws one frame.
    bool display() override
    {
        if (!isValid())
        {
            return false;
        }

        _pending = true;
        return true;
    }

    // Print the canvas to Serial if it holds a frame that has not been
    // printed yet. Call it from loop().
    void flush()
    {
        if (!_pending || !isValid())
        {
            return;
        }
        _pending = false;

        Serial.print(F("--- mirror "));
        Serial.print(_canvas.width());
        Serial.print('x');
        Serial.print(_canvas.height());
        Serial.println(F(" ---"));

        for (int16_t y = 0; y < _canvas.height(); y++)
        {
            for (int16_t x = 0; x < _canvas.width(); x++)
            {
                Serial.write(_canvas.getPixel(x, y) ? '#' : '.');
            }
            Serial.println();
        }
    }
};

#endif /* MIRROR_TARGET_H */
