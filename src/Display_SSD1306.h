/*
 * Display_SSD1306.h - Factory for creating SSD1306 display instances
 * Supports both SPI and I2C communication protocols
 *
 * Usage:
 * - SPI mode: Display_SSD1306(true) or Display_SSD1306() - default is SPI
 * - I2C mode: Display_SSD1306(false), or Display_SSD1306(false, 0x3D) for another address
 *
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_SSD1306_H
#define DISPLAY_SSD1306_H

#include <new>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include "DisplayProvider.h"
#include "utils.h"

class Display_SSD1306 : public DisplayProvider
{
private:
    Adafruit_SSD1306 *_display; // Pointer to the SSD1306 display instance
    bool _useSPI;               // True for SPI mode, false for I2C mode
    uint8_t _i2cAddress;        // I2C address for the display (typically 0x3C)

public:
    // Constructor with SPI/I2C mode selection and the address used in I2C mode
    Display_SSD1306(bool useSPI = true, uint8_t i2cAddress = 0x3C) : _display(nullptr), _useSPI(useSPI), _i2cAddress(i2cAddress) {}

    // The driver instance has one owner
    Display_SSD1306(const Display_SSD1306 &) = delete;
    Display_SSD1306 &operator=(const Display_SSD1306 &) = delete;

    // Create SSD1306 display instance on the selected bus (I2C mode ignores cs and dc)
    bool create(int8_t cs, int8_t dc, int8_t rst) override
    {
        destroy();

        if (_useSPI)
        {
            _display = new (std::nothrow) Adafruit_SSD1306(128, 64, &SPI, dc, rst, cs);
        }
        else
        {
            _display = new (std::nothrow) Adafruit_SSD1306(128, 64, &Wire, rst);
        }

        // The driver reads the address in I2C mode only
        if (!_display || !_display->begin(SSD1306_SWITCHCAPVCC, _i2cAddress))
        {
            destroy();
            return false;
        }

        _display->clearDisplay();
        return true;
    }

    // Select I2C mode at the given address and create the display instance
    bool createI2C(uint8_t i2cAddress = 0x3C, int8_t rst = -1)
    {
        _useSPI = false;
        _i2cAddress = i2cAddress;
        return create(-1, -1, rst);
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
        return _useSPI ? "SSD1306" : "SSD1306 (I2C)";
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
