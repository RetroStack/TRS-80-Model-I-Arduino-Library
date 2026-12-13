/*
 * M1Shield Simple Binary File Viewer Example
 *
 * Shows a file from the SD card as a hex dump with paging.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <new>
#include <M1Shield.h>
#include <BinaryFileViewer.h>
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
    Serial.begin(115200);
    Serial.println(F("=== Simple Binary File Viewer Example ==="));

    // From here on, the warnings of the library reach Serial
    M1Shield.setLogger(logger);

    // Initialize the M1Shield with display
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }

    // Create a binary file viewer
    // Note: The file "firmware.bin" should exist on your SD card
    //
    // TIP: For browsing files instead of viewing a specific file,
    // consider using FileBrowser which provides directory navigation. With
    // #include <FileBrowser.h> at the top, this starts it in the folder of
    // the file, with the file selected:
    // M1Shield.setScreen(new (std::nothrow) FileBrowser(F("/firmware.bin")));
    BinaryFileViewer *viewer = new (std::nothrow) BinaryFileViewer(F("firmware.bin"));
    if (viewer == nullptr)
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }

    // Optional: Set custom title
    viewer->setTitleF(F("Firmware Hex Dump"));

    // Set the screen
    M1Shield.setScreen(viewer);

    Serial.println(F("Binary File Viewer ready!"));
    Serial.println(F("Controls:"));
    Serial.println(F("- [^v] Page: UP is the previous page, DOWN the next"));
    Serial.println(F("- [<>] Ends: LEFT is the first page, RIGHT the last"));
    Serial.println(F("- [S] Retry: SELECT reads the file again after an error or when it is empty"));
}

void loop()
{
    M1Shield.loop();
}
