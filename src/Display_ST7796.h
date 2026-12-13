/*
 * Display_ST7796.h - Display provider for ST7796S panels of 480x320, on SPI
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_ST7796_H
#define DISPLAY_ST7796_H

#include <Adafruit_ST7796S.h>
#include "DisplayProviderTFT.h"

class Display_ST7796 : public DisplayProviderTFTCore<Adafruit_ST7796S>
{
public:
    // Create the driver with the given pins and initialize the panel; false without a data/command pin or when memory is out
    bool create(int8_t cs, int8_t dc, int8_t rst) override
    {
        // The driver of an earlier create() goes first, so that the heap never holds two
        destroy();
        // The driver looks up the data/command pin in the pin tables of the core, which have no entry for -1
        if (dc < 0 || !_reset(new (std::nothrow) Adafruit_ST7796S(cs, dc, rst)))
        {
            return false;
        }

        _display->init(320, 480, 0, 0, ST7796S_BGR);
        _display->setRotation(1);
        _display->invertDisplay(true);
        return true;
    }

    // Get display provider name
    const char *getName() const override
    {
        return "ST7796S 480x320";
    }

    // Get display width in pixels
    uint16_t getScreenWidth() const override
    {
        return 480;
    }

    // Get display height in pixels
    uint16_t getScreenHeight() const override
    {
        return 320;
    }

    // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)
    ~Display_ST7796() override
    {
        destroy();
    }
};

#endif /* DISPLAY_ST7796_H */
