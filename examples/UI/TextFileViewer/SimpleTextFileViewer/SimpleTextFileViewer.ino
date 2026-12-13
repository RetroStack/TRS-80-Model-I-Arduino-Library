/*
 * M1Shield Simple Text File Viewer Example
 *
 * Shows a text file from the SD card with paging and horizontal scrolling.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <new>
#include <M1Shield.h>
#include <TextFileViewer.h>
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
    Serial.println(F("=== Simple Text File Viewer Example ==="));

    // From here on, the warnings of the library reach Serial
    M1Shield.setLogger(logger);

    // Initialize M1Shield
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }
    else
    {
        Serial.println(F("M1Shield initialized"));
    }

    // The joystick is switched off until it is activated. The viewer pages
    // and scrolls with it as it does with the buttons.
    M1Shield.activateJoystick();

    // Create and configure text file viewer
    // Change "readme.txt" to your desired file on SD card
    //
    // TIP: For browsing files instead of viewing a specific file,
    // consider using FileBrowser which provides directory navigation. With
    // #include <FileBrowser.h> at the top, this starts it in the folder of
    // the file, with the file selected:
    // M1Shield.setScreen(new (std::nothrow) FileBrowser(F("/readme.txt")));
    TextFileViewer *viewer = new (std::nothrow) TextFileViewer(F("readme.txt"));
    if (viewer == nullptr)
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }

    // Configure appearance
    viewer->setTextColor(0xFFFF);       // White text
    viewer->setBackgroundColor(0x0000); // Black background
    viewer->setTextSize(1);             // Size 1 text

    // Auto-paging, a check of the file once a second, stays off here
    viewer->setAutoPagingEnabled(false); // Set to true for log files that are being appended

    // Set title
    viewer->setTitleF(F("Text File Viewer"));

    // Activate the screen
    M1Shield.setScreen(viewer);

    Serial.println(F("Text File Viewer ready!"));
    Serial.println(F("Controls:"));
    Serial.println(F("- [^v] Page: UP and DOWN, or the joystick"));
    Serial.println(F("- [^v] Retry: UP and DOWN count the file again while it has no page"));
    Serial.println(F("- [<>] Scroll sideways: LEFT and RIGHT, or the joystick"));
    Serial.println(F("- [S] Auto: SELECT switches auto-paging on and off"));
}

void loop()
{
    // Drives input and redraw. Without this call nothing reaches the screen:
    // the shield does not update itself.
    M1Shield.loop();
}
