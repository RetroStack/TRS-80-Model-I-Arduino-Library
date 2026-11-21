/*
 * Display_SH1106.h - Factory for creating SH1106 display instances
 * Supports both SPI and I2C communication protocols
 *
 * Usage:
 * - SPI mode: Display_SH1106(true) - specify SPI in constructor
 * - I2C mode: Display_SH1106(false) or Display_SH1106() - default is I2C
 *
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_SH1106_H
#define DISPLAY_SH1106_H

#include <new>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_SH110X.h>
#include "DisplayProvider.h"
#include "utils.h"

class Display_SH1106 : public DisplayProvider
{
private:
    Adafruit_SH1106G *_display; // Pointer to the SH1106 display instance
    bool _useSPI;               // True for SPI mode, false for I2C mode

public:
    // Constructor with SPI/I2C mode selection
    Display_SH1106(bool useSPI = false) : _display(nullptr), _useSPI(useSPI) {}

    // The driver instance has one owner
    Display_SH1106(const Display_SH1106 &) = delete;
    Display_SH1106 &operator=(const Display_SH1106 &) = delete;

    // Create SH1106 display instance with specified pins
    bool create(int8_t cs, int8_t dc, int8_t rst) override
    {
        destroy();

        if (_useSPI)
        {
            // SPI constructor - using hardware SPI
            _display = new (std::nothrow) Adafruit_SH1106G(128, 64, &SPI, dc, rst, cs);
        }
        else
        {
            // I2C constructor
            _display = new (std::nothrow) Adafruit_SH1106G(128, 64, &Wire, rst);
        }

        if (!_display)
        {
            return false;
        }

        if (!_useSPI)
        {
            Wire.begin();

            // Give display a *long* power-on delay
            delay(500);

            Wire.beginTransmission(0x3C);
            Wire.write(0x00); // Control byte
            Wire.write(0xAE); // Display OFF
            Wire.endTransmission();
            delay(50);
        }

        delay(1000);

        if (_useSPI)
        {
            // SPI initialization - no I2C address needed
            if (!_display->begin())
            {
                destroy();
                return false;
            }
        }
        else
        {
            // I2C initialization with default address
            if (!_display->begin(0x3C, true))
            {
                destroy();
                return false;
            }
        }

        _display->clearDisplay();
        return true;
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
        // SH1106 is monochrome: convert to black (0) or white (1)

        // A 50% threshold is right for dithering a photograph and wrong for a
        // light-on-dark UI: pure red has a BT.709 luminance of 54, and an error
        // message drawn in it has to stay visible on a black background.
        // Anything meaningfully brighter than black is foreground on a 1-bit
        // panel, which is the rule rgb565IsMonoForeground() holds.
        return rgb565IsMonoForeground(color) ? SH110X_WHITE : SH110X_BLACK;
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
        return _useSPI ? "SH1106 (SPI)" : "SH1106 (I2C)";
    }

    uint16_t getScreenWidth() const override
    {
        return 128;
    }

    uint16_t getScreenHeight() const override
    {
        return 64;
    }

    ~Display_SH1106() override
    {
        destroy();
    }
};

#endif /* DISPLAY_SH1106_H */
