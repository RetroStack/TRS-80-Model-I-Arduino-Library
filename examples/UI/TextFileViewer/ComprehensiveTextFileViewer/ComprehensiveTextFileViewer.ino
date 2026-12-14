/*
 * M1Shield Comprehensive Text File Viewer Example
 *
 * A menu of text files; a log opens in a viewer that adds a position bar.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <new>
#include <M1Shield.h>
#include "FileViewerMenu.h"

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

// Note: For dynamic file browsing and selection, see FileBrowser class
// which provides interactive directory navigation and file selection.

void setup()
{
    Serial.begin(115200);
    Serial.println(F("=== Comprehensive Text File Viewer Example ==="));

    // Initialize the M1Shield with display
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }

    // Start with the file menu
    if (!M1Shield.setScreen(new (std::nothrow) FileViewerMenu()))
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }

    // The controls, also for a small display, which has no footer for them
    Serial.println(F("File menu: [^v] Move  [S] Open (LEFT and RIGHT open as well)"));
    Serial.println(F("Viewer:    [^v] Page  [<>] Scroll  [S] Auto  [M] Back"));
    Serial.println(F("           [^v] Retry in place of [^v] Page while the file has no page"));
}

void loop()
{
    M1Shield.loop();
}
