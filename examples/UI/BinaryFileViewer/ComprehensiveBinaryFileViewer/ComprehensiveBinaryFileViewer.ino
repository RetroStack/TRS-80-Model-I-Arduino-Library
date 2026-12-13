/*
 * M1Shield Comprehensive Binary File Viewer Example
 *
 * A menu of files; each opens as a hex dump that reports where it is.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <new>
#include <M1Shield.h>
#include "BinaryFileMenu.h"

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
    Serial.println(F("=== Comprehensive Binary File Viewer Example ==="));

    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }

    // Optional: Enable joystick input for screen control
    // M1Shield.activateJoystick();

    // Screens are created with new, never as globals: a global constructor
    // runs before begin(), so there would be no display to measure yet.
    BinaryFileMenu *menu = new (std::nothrow) BinaryFileMenu();
    if (menu == nullptr)
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }
    M1Shield.setScreen(menu);

    Serial.println(F("File menu: [^v] Move  [S] Open (LEFT and RIGHT open as well)"));
    Serial.println(F("Viewer:    [^v] Page  [<>] Ends (the first and the last page)"));
    Serial.println(F("           [S] Jump (a quarter of the file ahead)  [M] Back"));
    Serial.println(F("           [S] Retry in place of [S] Jump while an error is shown"));
}

void loop()
{
    // Reads the buttons and hands them to the screen that is shown
    M1Shield.loop();
}
