/*
 * MirrorTarget.cpp - A render target that mirrors the UI to the serial monitor
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "MirrorTarget.h"
#include <utils.h> // rgb565IsMonoForeground()

MirrorTarget::MirrorTarget(uint16_t width, uint16_t height)
    : _canvas(width, height), _enabled(true), _pending(false)
{
}

// True when the canvas was allocated. Check this before registering the
// target: the allocation can fail, and the line-drawing helpers of
// GFXcanvas1 do not check their buffer.
bool MirrorTarget::isValid() const
{
    return _canvas.getBuffer() != nullptr;
}

const char *MirrorTarget::getName() const
{
    return "Serial Mirror";
}

// A target without a canvas reports "not enabled", so that it is never
// drawn to.
bool MirrorTarget::isEnabled() const
{
    return _enabled && isValid();
}

void MirrorTarget::setEnabled(bool enabled)
{
    _enabled = enabled;
}

Adafruit_GFX &MirrorTarget::getGFX()
{
    return _canvas;
}

uint16_t MirrorTarget::getScreenWidth() const
{
    return (uint16_t)_canvas.width();
}

uint16_t MirrorTarget::getScreenHeight() const
{
    return (uint16_t)_canvas.height();
}

// One bit per pixel, set by the rule of the library's 1-bit panels: a color
// from a luminance of 32 lights the pixel. The library relies on that rule,
// for example when it picks black or white text for a notification.
uint16_t MirrorTarget::convertColor(uint16_t color)
{
    return rgb565IsMonoForeground(color) ? 1 : 0;
}

// Lit and unlit pixels only, so menus and buttons use their 1-bit palette.
bool MirrorTarget::isMonochrome() const
{
    return true;
}

// Take note that the canvas holds a new frame. Printing is left to
// flush(): a screen may push several times while it draws one frame.
bool MirrorTarget::display()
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
void MirrorTarget::flush()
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
