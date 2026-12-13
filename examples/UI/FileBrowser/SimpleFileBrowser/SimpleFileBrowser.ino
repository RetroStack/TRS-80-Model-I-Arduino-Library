/*
 * M1Shield Simple FileBrowser Example
 *
 * Browses the SD card and opens each file in the viewer for its type.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <new>
#include <M1Shield.h>
#include <FileBrowser.h>
#include <SerialLogger.h>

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

// The library reports what goes wrong with the card or a file, and why, to
// the logger of M1Shield. This one writes it to Serial.
SerialLogger logger;

void setup()
{
    // Initialize serial for debugging
    Serial.begin(115200);
    Serial.println(F("=== Simple FileBrowser Example ==="));

    // From here on, the warnings of the library reach Serial
    M1Shield.setLogger(logger);

    // Initialize M1Shield
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }

    // Create and set the file browser screen, here browsing from the root.
    // README.md lists the other forms of the constructor: a start directory,
    // a file to pre-select, a path to a file, and restricted browsing.
    if (!M1Shield.setScreen(new (std::nothrow) FileBrowser()))
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }

    Serial.println(F("FileBrowser loaded and ready!"));
    Serial.println();
    Serial.println(F("Controls:"));
    Serial.println(F("- [^v] Move: UP and DOWN go through files and directories"));
    Serial.println(F("- [S] Open: SELECT opens the file or enters the directory, as LEFT and RIGHT do"));
    Serial.println(F("- [S] Retry: SELECT reads the card again after a card error, a missing folder or a lack of memory, and in an empty top folder"));
    Serial.println(F("- [M] Up: MENU goes to the folder above, up to the top of the card; in a viewer it comes back to the browser"));
    Serial.println();
    Serial.println(F("File Types:"));
    Serial.println(F("- .txt, .log files: Open with TextFileViewer"));
    Serial.println(F("- Other files: Open with BinaryFileViewer (hex dump)"));
    Serial.println(F("- Directories: Navigate into them"));
    Serial.println(F("- '..': Go to parent directory"));
}

void loop()
{
    // Handle all M1Shield operations
    M1Shield.loop();
}
