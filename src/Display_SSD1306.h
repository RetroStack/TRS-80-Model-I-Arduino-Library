/*
 * Display_SSD1306.h - Factory for creating SSD1306 display instances
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_SSD1306_H
#define DISPLAY_SSD1306_H

#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include "DisplayProvider.h"
#include "utils.h"

class Display_SSD1306 : public DisplayProvider
{
private:
    Adafruit_SSD1306 *_display; // Pointer to the SSD1306 display instance
    uint8_t _i2cAddress;        // I2C address for the display (typically 0x3C)

public:
    // Constructor
    Display_SSD1306() : _display(nullptr), _i2cAddress(0x3C) {}

    // Create SSD1306 display instance with SPI interface
    bool create(int8_t cs, int8_t dc, int8_t rst) override
    {
        if (_display)
        {
            delete _display;
        }
        _display = new Adafruit_SSD1306(128, 64, &SPI, dc, rst, cs);
        if (_display->begin(SSD1306_SWITCHCAPVCC))
        {
            _display->clearDisplay();
            return true;
        }
        return false;
    }

    // Create SSD1306 display instance with I2C interface
    bool createI2C(uint8_t i2cAddress = 0x3C, int8_t rst = -1)
    {
        if (_display)
        {
            delete _display;
        }
        _display = new Adafruit_SSD1306(128, 64, &Wire, rst);
        _i2cAddress = i2cAddress;
        if (_display->begin(SSD1306_SWITCHCAPVCC, _i2cAddress))
        {
            _display->clearDisplay();
            return true;
        }
        return false;
    }

    Adafruit_GFX &getGFX() override
    {
        return *_display;
    }

    bool display() override
    {
        if (_display)
        {
            _display->display();
            return true;
        }
        return false;
    }

    uint16_t convertColor(uint16_t color) override
    {
        // SSD1306 is monochrome: convert to black (0) or white (1)

        // A 50% threshold is right for dithering a photograph and wrong for a
        // light-on-dark UI: pure red has a BT.709 luminance of 54, and an error
        // message drawn in it has to stay visible on a black background.
        // Anything meaningfully brighter than black is foreground on a 1-bit
        // panel, which is the rule rgb565IsMonoForeground() holds.
        return rgb565IsMonoForeground(color) ? SSD1306_WHITE : SSD1306_BLACK;
    }

    bool isMonochrome() const override
    {
        return true;
    }

    void destroy() override
    {
        if (_display)
        {
            delete _display;
            _display = nullptr;
        }
    }

    const char *getName() const override
    {
        return "SSD1306";
    }

    uint16_t getScreenWidth() const override
    {
        return 128;
    }

    uint16_t getScreenHeight() const override
    {
        return 64;
    }

    ~Display_SSD1306() override
    {
        destroy();
    }
};

#endif /* DISPLAY_SSD1306_H */
