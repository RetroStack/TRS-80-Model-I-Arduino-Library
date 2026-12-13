/*
 * Display_ILI9341.h - Display provider for ILI9341 panels of 320x240, on SPI
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_ILI9341_H
#define DISPLAY_ILI9341_H

#include <Adafruit_ILI9341.h>
#include "DisplayProviderTFT.h"

class Display_ILI9341 : public DisplayProviderTFTCore<Adafruit_ILI9341>
{
public:
    // Create the driver with the given pins and initialize the panel; false without a data/command pin or when memory is out
    bool create(int8_t cs, int8_t dc, int8_t rst) override
    {
        // The driver of an earlier create() goes first, so that the heap never holds two
        destroy();
        // The driver looks up the data/command pin in the pin tables of the core, which have no entry for -1
        if (dc < 0 || !_reset(new (std::nothrow) Adafruit_ILI9341(cs, dc, rst)))
        {
            return false;
        }

        _display->begin();
        _display->setRotation(3);
        return true;
    }

    // Get display provider name
    const char *getName() const override
    {
        return "ILI9341 320x240";
    }

    // Get display width in pixels
    uint16_t getScreenWidth() const override
    {
        return 320;
    }

    // Get display height in pixels
    uint16_t getScreenHeight() const override
    {
        return 240;
    }

    // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)
    ~Display_ILI9341() override
    {
        destroy();
    }
};

#endif /* DISPLAY_ILI9341_H */
