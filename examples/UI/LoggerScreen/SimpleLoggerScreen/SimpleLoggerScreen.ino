/*
 * M1Shield Simple LoggerScreen Example
 *
 * The smallest useful LoggerScreen: construct one, hand it to M1Shield, log.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <new>
#include <M1Shield.h>
#include <LoggerScreen.h>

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

void setup()
{
    Serial.begin(115200);
    Serial.println(F("=== Simple LoggerScreen Example ==="));

    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }

    // Screens are created with new, never as globals: M1Shield owns the
    // screen it is given and deletes it when the next one takes over.
    LoggerScreen *logger = new (std::nothrow) LoggerScreen(F("Simple Logger"));
    if (logger == nullptr)
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }

    // The footer of a LoggerScreen offers "[M] Back" where a back screen is
    // set. This one is the only screen and sets none, so the footer is empty.
    M1Shield.setScreen(logger);

    // The four levels. On a colour panel each gets its own colour; on a
    // monochrome one they are told apart by the level label. F() keeps the
    // text in flash rather than SRAM, which matters on a part with 8KB of it.
    logger->infoF(F("Screen ready"));
    logger->warnF(F("This is a warning"));
    logger->errF(F("This is an error"));
    logger->debugF(F("This is a debug line"));

    logger->infoF(F("Free to log from anywhere"));
}

void loop()
{
    // Drives input and redraw. Nothing reaches the screen without it.
    M1Shield.loop();
}
