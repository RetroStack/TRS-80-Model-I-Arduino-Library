/*
 * Display_SSD1306.h - Display provider for SSD1306 panels of 128x64, on I2C or SPI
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
#include "DisplayProviderMono.h"

class Display_SSD1306 : public DisplayProviderMono<Adafruit_SSD1306, SSD1306_WHITE, SSD1306_BLACK>
{
private:
    bool _useSPI;        // True for SPI mode, false for I2C mode
    uint8_t _i2cAddress; // I2C address for the display (typically 0x3C)
    char _name[19];      // Name of the display with the bus in use, copied from flash

    // Write the name for the bus in use
    void _setName()
    {
        strcpy_P(_name, _useSPI ? PSTR("SSD1306 128x64 SPI") : PSTR("SSD1306 128x64 I2C"));
    }

public:
    // Constructor with SPI/I2C mode selection and the address used in I2C mode
    explicit Display_SSD1306(bool useSPI = true, uint8_t i2cAddress = 0x3C) : _useSPI(useSPI), _i2cAddress(i2cAddress)
    {
        _setName();
    }

    // Create SSD1306 display instance on the selected bus (I2C mode ignores cs and dc, SPI mode needs both); on I2C false when no panel answers at the address
    bool create(int8_t cs, int8_t dc, int8_t rst) override
    {
        destroy();

        if (_useSPI)
        {
            // The driver looks up both pins in the pin tables of the core, which have no entry for -1
            if (cs < 0 || dc < 0)
            {
                return false;
            }

            _display = new (std::nothrow) Adafruit_SSD1306(128, 64, &SPI, dc, rst, cs);
        }
        else
        {
            _display = new (std::nothrow) Adafruit_SSD1306(128, 64, &Wire, rst);
        }

        // The driver reads the address in I2C mode only
        bool begun = _display && _display->begin(SSD1306_SWITCHCAPVCC, _i2cAddress);

        // The driver does not ask whether a panel answers on I2C. The address
        // is asked here, after begin(), which has started Wire and pulsed the
        // reset pin: without an acknowledge there is no panel, or it is at
        // another address. SPI has no acknowledge.
        if (begun && !_useSPI)
        {
            Wire.beginTransmission(_i2cAddress);
            begun = Wire.endTransmission() == 0;
        }

        return _started(begun);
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
    ~Display_SSD1306() override
    {
        destroy();
    }
};

#endif /* DISPLAY_SSD1306_H */
