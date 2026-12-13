/*
 * Display_HX8357.h - Display provider for HX8357D panels of 320x480, on SPI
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
    // Create the driver with the given pins and initialize the panel; false without a data/command pin or when memory is out
    bool create(int8_t cs, int8_t dc, int8_t rst) override
    {
        // The driver of an earlier create() goes first, so that the heap never holds two
        destroy();
        // The driver looks up the data/command pin in the pin tables of the core, which have no entry for -1
        if (dc < 0 || !_reset(new (std::nothrow) Adafruit_HX8357(cs, dc, rst)))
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
