/*
 * NullGFX.cpp - The drawing surface of 0 by 0 pixels that stands in for a display that is not there
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include <Adafruit_GFX.h>

namespace
{
    // 0 by 0 pixels, so that text and shapes are clipped away and a pixel that
    // is drawn all the same goes nowhere
    class NullGFX : public Adafruit_GFX
    {
    public:
        NullGFX() : Adafruit_GFX(0, 0) {}                      // A surface of 0 by 0 pixels
        void drawPixel(int16_t, int16_t, uint16_t) override {} // Draw nothing
    };
}

// The one stand-in of the library, which M1Shield.getGFX() hands out without
// a display and a provider without a driver. Each place that needs it
// declares it itself, as no name of the library's interface. Built when it is
// first asked for.
Adafruit_GFX &m1NullGFX()
{
    static NullGFX gfx;
    return gfx;
}
