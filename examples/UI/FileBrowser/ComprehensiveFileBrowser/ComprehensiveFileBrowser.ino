/*
 * M1Shield Comprehensive FileBrowser Example
 *
 * A menu of FileBrowser configurations: restricted roots, pre-selected files, custom file types, a filtering subclass.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <new>
#include <M1Shield.h>
#include "FileBrowserMenu.h"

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
    // Initialize serial for debugging
    Serial.begin(115200);
    Serial.println(F("=== Comprehensive FileBrowser Example ==="));

    // Initialize M1Shield
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }

    // Create and set the main menu
    if (!M1Shield.setScreen(new (std::nothrow) FileBrowserMenu()))
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }

    Serial.println(F("FileBrowser menu loaded and ready!"));
    Serial.println();
    Serial.println(F("Example Configurations:"));
    Serial.println(F("1. Whole card - The whole SD card"));
    Serial.println(F("2. Logs - Confined to /logs"));
    Serial.println(F("3. Data - Opens /data with config.txt selected"));
    Serial.println(F("4. Text types - cfg, ini, cnf, log and txt open as text"));
    Serial.println(F("5. Docs folder - Confined to /docs; txt, md and doc open as text"));
    Serial.println(F("6. Text only - A subclass that lists folders and .txt/.log files"));
    Serial.println();
    // The controls, also for a small display, which has no footer for them
    Serial.println(F("Menu:    [^v] Move  [S] Select (LEFT and RIGHT select as well)"));
    Serial.println(F("Browser: [^v] Move  [S] Open (LEFT and RIGHT open as well)  [M] Back"));
    Serial.println(F("         [S] Retry after a card or folder error or a lack of memory, and in an empty top folder"));
    Serial.println(F("Viewer:  [M] Back to the browser"));
    Serial.println();
    Serial.println(F("Setup Required:"));
    Serial.println(F("- Create /logs directory with some .log files"));
    Serial.println(F("- Create /data directory with config.txt file"));
    Serial.println(F("- Create /docs directory with .txt/.md files"));
    Serial.println(F("- Add various file types to test extension handling"));
    Serial.println(F("- Or copy the files of extras/workbench/cards/files to the card"));
}

void loop()
{
    // Handle all M1Shield operations
    M1Shield.loop();
}
