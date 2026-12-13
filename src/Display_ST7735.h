/*
 * Display_ST7735.h - Display provider for ST7735 panels of 160x128, on SPI
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_ST7735_H
#define DISPLAY_ST7735_H

#include <Adafruit_ST7735.h>
#include "DisplayProviderTFT.h"

class Display_ST7735 : public DisplayProviderTFTCore<Adafruit_ST7735>
{
public:
    // Create the driver with the given pins and initialize the panel; false without a data/command pin or when memory is out
    bool create(int8_t cs, int8_t dc, int8_t rst) override
    {
        // The driver of an earlier create() goes first, so that the heap never holds two
        destroy();
        // The driver looks up the data/command pin in the pin tables of the core, which have no entry for -1
        if (dc < 0 || !_reset(new (std::nothrow) Adafruit_ST7735(cs, dc, rst)))
        {
            return false;
        }

        _display->initR(INITR_BLACKTAB);
        _display->setRotation(3);
        return true;
    }

    // Get display provider name
    const char *getName() const override
    {
        return "ST7735 160x128";
    }

    // Get display width in pixels
    uint16_t getScreenWidth() const override
    {
        return 160;
    }

    // Get display height in pixels
    uint16_t getScreenHeight() const override
    {
        return 128;
    }

    // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)
    ~Display_ST7735() override
    {
        destroy();
    }
};

#endif /* DISPLAY_ST7735_H */
