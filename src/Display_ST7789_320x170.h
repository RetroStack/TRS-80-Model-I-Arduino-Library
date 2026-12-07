/*
 * Display_ST7789_320x170.h - Factory for creating ST7789 320x170 display instances
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_ST7789_320X170_H
#define DISPLAY_ST7789_320X170_H

#include <Adafruit_ST7789.h>
#include "DisplayProviderTFT.h"

class Display_ST7789_320x170 : public DisplayProviderTFTCore<Adafruit_ST7789>
{
public:
    // Create the driver with the given pins and initialize the panel; false without a data/command pin or when memory is out
    bool create(int8_t cs, int8_t dc, int8_t rst) override
    {
        // The driver of an earlier create() goes first, so that the heap never holds two
        destroy();
        // The driver looks up the data/command pin in the pin tables of the core, which have no entry for -1
        if (dc < 0 || !_reset(new (std::nothrow) Adafruit_ST7789(cs, dc, rst)))
        {
            return false;
        }

        _display->init(170, 320, SPI_MODE0);
        _display->setRotation(3);
        return true;
    }

    // Get display provider name
    const char *getName() const override
    {
        return "ST7789 320x170";
    }

    // Get display width in pixels
    uint16_t getScreenWidth() const override
    {
        return 320;
    }

    // Get display height in pixels
    uint16_t getScreenHeight() const override
    {
        return 170;
    }

    // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)
    ~Display_ST7789_320x170() override
    {
        destroy();
    }
};

#endif /* DISPLAY_ST7789_320X170_H */
