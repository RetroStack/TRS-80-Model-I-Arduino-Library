/*
 * Model 1 ROM Dumper Example
 *
 * Writes the ROMs of the Model I to the SD card of the M1Shield: all four in one file and each in a file of its own, and the video memory.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <M1Shield.h>
#include <Model1.h>
#include <ROM.h>
#include <SDCard.h> // Brings the SD library into the build, which the dumps need
#include <SerialLogger.h>

// Set to false only for a Model I that has no +5V on edge pin 39: there
// Model1.isPowered() reads false while the machine runs
constexpr bool CHECK_POWER = true;

// First, tell the system which display you have.
// Uncomment exactly one and comment out the rest.

// For ST7789 240x320 displays (most common, landscape becomes 320x240)
#include <Display_ST7789_320x240.h>
Display_ST7789_320x240 displayProvider;

// For ST7789 240x240 square displays
// #include <Display_ST7789_240x240.h>
// Display_ST7789_240x240 displayProvider;

// For ST7789 320x170 wide displays (landscape)
// #include <Display_ST7789_320x170.h>
// Display_ST7789_320x170 displayProvider;

// For smaller ST7735 128x160 displays (landscape becomes 160x128)
// #include <Display_ST7735.h>
// Display_ST7735 displayProvider;

// For large ST7796 320x480 displays (landscape becomes 480x320)
// #include <Display_ST7796.h>
// Display_ST7796 displayProvider;

// For ILI9325 240x320 displays (pins as the SPI panels, landscape becomes 320x240)
// #include <Display_ILI9325.h>
// Display_ILI9325 displayProvider;

// For ILI9341 240x320 displays (landscape becomes 320x240)
// #include <Display_ILI9341.h>
// Display_ILI9341 displayProvider;

// For large HX8357 320x480 displays (portrait: the provider keeps rotation 0)
// #include <Display_HX8357.h>
// Display_HX8357 displayProvider;

// For monochrome SSD1306 OLED displays (128x64) on SPI, header J4; on I2C,
// header J5, declare displayProvider(false), or (false, 0x3D)
// #include <Display_SSD1306.h>
// Display_SSD1306 displayProvider;

// For monochrome SH1106 OLED displays (128x64) on I2C, header J5, at 0x3C, or
// (false, 0x3D); on SPI, header J4, declare displayProvider(true)
// #include <Display_SH1106.h>
// Display_SH1106 displayProvider;

// The library logs each dump, and the reason when one fails, to this logger
SerialLogger logger;

// ROM class instance for reading TRS-80 system ROMs
ROM rom;

// Refreshes the Model 1's RAM while the TEST signal is active (Timer 2)
ISR(TIMER2_COMPA_vect)
{
    Model1.nextUpdate();
}

void setup()
{
    Serial.begin(115200);
    Serial.println(F("=== ROM Dumper Example ==="));

    // At the debug level a dump also logs its start, and ROMS.BIN its progress
    // after 4096, 8192 and 12288 bytes. From the info level on each ROM file
    // gets one line from Model1 and one from ROM, VIDEO.BIN the line from
    // Model1, and a failure says why.
    logger.setMinimumLevel(ILogger::LOGGER_LEVEL_INFO);

    // Before the begin() calls, so that what they report is logged
    M1Shield.setLogger(logger);
    Model1.setLogger(logger);

    // An SPI panel shares SCK and MOSI with the SD card. Started, it holds
    // its chip select high and takes no part in the card's traffic.
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. The dump does not need it."));
    }

    // The bus is taken only while the Model I is switched on
    // (docs/PinMapping.md, Power Order). Pin 17 reads HIGH then, where the
    // shield connects it to edge pin 39 and this Model I has +5V there. The
    // Arduino is switched on first, so the sketch waits up to 10 seconds for
    // pin 17, and 2 seconds more once it reads HIGH, while the Model I starts
    // up. Unlike the other Model1 examples it does not take the bus after
    // the 10 seconds: a machine that is off holds no ROM, and its dump would
    // replace the files with the bytes of an empty bus.
    if (CHECK_POWER && !Model1.isPowered())
    {
        Serial.println(F("Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on"));
        for (uint8_t i = 0; i < 100 && !Model1.isPowered(); i++)
        {
            delay(100);
        }
        if (Model1.isPowered())
        {
            delay(2000);
        }
        else
        {
            Serial.println(F("Pin 17 still reads LOW: the Model I appears to be off, unless pin 17 is not wired to edge pin 39 or this Model I has no +5V there. Nothing is dumped; switch the Model I on and press reset."));
            return;
        }
    }

    // Initialize the Model 1 hardware interface with RAM refresh on Timer 2,
    // then take the bus for the dumps
    Model1.begin(2);
    Model1.activateTestSignal();

    // All four ROMs, 0x0000 to 0x33FF, as one image
    const bool allWritten = rom.dumpAllROMsToSDF(F("ROMS.BIN"));
    Serial.print(F("ROMS.BIN, 13312 bytes: "));
    printOutcome(allWritten);

    // Each ROM in a file of its own, ROMA.BIN to ROMD.BIN
    char filename[] = "ROMA.BIN";
    for (uint8_t slot = 0; slot < 4; slot++) // ROM A to D
    {
        filename[3] = (char)('A' + slot);
        const bool written = rom.dumpROMToSD(slot, filename);
        Serial.print(filename);
        Serial.print(F(", "));
        Serial.print(rom.getROMLength(slot));
        Serial.print(F(" bytes: "));
        printOutcome(written);
    }

    // Video memory, 0x3C00 to 0x3FFF, the character code of each cell as it
    // is, 64 cells to a row. dumpMemoryToSDF() writes any range of memory.
    const bool videoWritten = Model1.dumpMemoryToSDF(M1_VIDEO_START, M1_VIDEO_END - M1_VIDEO_START + 1, F("VIDEO.BIN"));
    Serial.print(F("VIDEO.BIN, 1024 bytes: "));
    printOutcome(videoWritten);

    Model1.deactivateTestSignal();
    Serial.println(F("Done. Press reset to dump again."));
}

void loop()
{
    // The dumps run once, in setup()
}

// End a line of the report with the outcome of one dump. The log lines before
// it name the file, or say why it was not written.
void printOutcome(bool written)
{
    Serial.println(written ? F("written") : F("not written"));
}
