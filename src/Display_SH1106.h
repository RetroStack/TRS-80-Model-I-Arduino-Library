/*
 * Display_SH1106.h - Display provider for SH1106 panels of 128x64, on I2C or SPI
 * Supports both SPI and I2C communication protocols
 *
 * Usage:
 * - SPI mode: Display_SH1106(true) - specify SPI in constructor
 * - I2C mode: Display_SH1106(false) or Display_SH1106() - default is I2C; Display_SH1106(false, 0x3D) for another address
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
#include "DisplayProviderMono.h"

class Display_SH1106 : public DisplayProviderMono<Adafruit_SH1106G, SH110X_WHITE, SH110X_BLACK>
{
private:
    bool _useSPI;        // True for SPI mode, false for I2C mode
    uint8_t _i2cAddress; // I2C address for the display (typically 0x3C)
    char _name[18];      // Name of the display with the bus in use, copied from flash

    // Write the name for the bus in use
    void _setName()
    {
        strcpy_P(_name, _useSPI ? PSTR("SH1106 128x64 SPI") : PSTR("SH1106 128x64 I2C"));
    }

public:
    // Constructor with SPI/I2C mode selection and the address used in I2C mode
    explicit Display_SH1106(bool useSPI = false, uint8_t i2cAddress = 0x3C) : _useSPI(useSPI), _i2cAddress(i2cAddress)
    {
        _setName();
    }

    // Create SH1106 display instance on the selected bus (I2C mode ignores cs and dc, SPI mode needs dc)
    bool create(int8_t cs, int8_t dc, int8_t rst) override
    {
        destroy();

        if (_useSPI)
        {
            // The driver looks up the data/command pin in the pin tables of the core, which have
            // no entry for -1; a chip select of -1 it leaves alone
            if (dc < 0)
            {
                return false;
            }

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

            Wire.beginTransmission(_i2cAddress);
            Wire.write(0x00); // Control byte
            Wire.write(0xAE); // Display OFF
            Wire.endTransmission();
            delay(50);
        }

        delay(1000);

        // begin() of Adafruit SH110X 2.1.14 and older goes on when the driver
        // cannot allocate its 1024-byte framebuffer or its I2C device, and
        // draws through a null pointer; from 2.1.15 on, which
        // library.properties requires, it returns false, and so does create()
        if (_useSPI)
        {
            // SPI initialization - no I2C address needed
            return _started(_display->begin());
        }

        // I2C initialization at the address given
        return _started(_display->begin(_i2cAddress, true));
    }

    // Select I2C mode at the given address and create the display instance
    bool createI2C(uint8_t i2cAddress = 0x3C, int8_t rst = -1)
    {
        _useSPI = false;
        _i2cAddress = i2cAddress;
        _setName();
        return create(-1, -1, rst);
    }

    // Get display provider name
    const char *getName() const override
    {
        return _name;
    }

    // Get display width in pixels
    uint16_t getScreenWidth() const override
    {
        return 128;
    }

    // Get display height in pixels
    uint16_t getScreenHeight() const override
    {
        return 64;
    }

    // Releases the driver: the bases leave that to the provider (DisplayProviderBase.h)
    ~Display_SH1106() override
    {
        destroy();
    }
};

#endif /* DISPLAY_SH1106_H */
