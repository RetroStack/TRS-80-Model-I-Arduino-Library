/*
 * Display_ST7789_240x240.h - Factory for creating ST7789 240x240 display instances
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_ST7789_240X240_H
#define DISPLAY_ST7789_240X240_H

#include <Adafruit_ST7789.h>
#include "DisplayProviderTFT.h"

class Display_ST7789_240x240 : public DisplayProviderTFTCore<Adafruit_ST7789>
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

        _display->init(240, 240, SPI_MODE0);
        _display->setRotation(0);
        return true;
    }

    // Get display provider name
    const char *getName() const override
    {
        return "ST7789 240x240";
    }

    // Get display width in pixels
    uint16_t getScreenWidth() const override
    {
        return 240;
    }

    // Get display height in pixels
    uint16_t getScreenHeight() const override
    {
        return 240;
    }

    // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)
    ~Display_ST7789_240x240() override
    {
        destroy();
    }
};

#endif /* DISPLAY_ST7789_240X240_H */
