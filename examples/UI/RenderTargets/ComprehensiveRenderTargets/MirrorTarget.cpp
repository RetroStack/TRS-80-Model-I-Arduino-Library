/*
 * MirrorTarget.cpp - A render target that mirrors the UI to the serial monitor
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "MirrorTarget.h"
#include <utils.h> // rgb565IsMonoForeground()

MirrorTarget::MirrorTarget(uint16_t width, uint16_t height, unsigned long dumpIntervalMs)
    : _canvas(width, height), _enabled(true), _pending(false), _lastDump(0), _dumpIntervalMs(dumpIntervalMs)
{
}

// True when the canvas actually allocated. Check this after construction:
// on an 8KB part the allocation can fail, and GFXcanvas1's line-drawing
// helpers do not null-check their buffer.
bool MirrorTarget::isValid() const
{
    return _canvas.getBuffer() != nullptr;
}

const char *MirrorTarget::getName() const
{
    return "Serial Mirror";
}

// Reporting "not enabled" when the buffer is missing keeps renderAll from
// ever drawing into a canvas that failed to allocate.
bool MirrorTarget::isEnabled() const
{
    return _enabled && _canvas.getBuffer() != nullptr;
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
// flush(): a render pass may push more than once, and a frame drawn
// inside the interval would otherwise never be printed.
bool MirrorTarget::display()
{
    if (_canvas.getBuffer() == nullptr)
    {
        return false;
    }

    _pending = true;
    return true;
}

// Print the canvas to Serial if it holds a frame that has not been
// printed, throttled so it cannot flood the port. Call it from loop().
void MirrorTarget::flush()
{
    if (!_pending || _canvas.getBuffer() == nullptr)
    {
        return;
    }

    unsigned long now = millis();
    if (now - _lastDump < _dumpIntervalMs)
    {
        return; // The frame waits for the interval to pass
    }
    _lastDump = now;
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
