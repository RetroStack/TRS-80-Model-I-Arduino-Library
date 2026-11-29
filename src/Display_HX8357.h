/*
 * Display_HX8357.h - Factory for creating HX8357 display instances
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_HX8357_H
#define DISPLAY_HX8357_H

#include <Adafruit_HX8357.h>
#include "DisplayProviderTFT.h"

class Display_HX8357 : public DisplayProviderTFTCore<Adafruit_HX8357>
{
public:
    // Create the driver with the given pins and initialize the panel; false when memory is out
    bool create(int8_t cs, int8_t dc, int8_t rst) override
    {
        // The driver of an earlier create() goes first, so that the heap never holds two
        destroy();
        if (!_reset(new (std::nothrow) Adafruit_HX8357(cs, dc, rst)))
        {
            return false;
        }

        _display->begin(HX8357D);
        _display->setRotation(0);
        _display->invertDisplay(false);
        return true;
    }

    // Get display provider name
    const char *getName() const override
    {
        return "HX8357D 320x480";
    }

    // Get display width in pixels
    uint16_t getScreenWidth() const override
    {
        return 320;
    }

    // Get display height in pixels
    uint16_t getScreenHeight() const override
    {
        return 480;
    }

    // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)
    ~Display_HX8357() override
    {
        destroy();
    }
};

#endif /* DISPLAY_HX8357_H */
