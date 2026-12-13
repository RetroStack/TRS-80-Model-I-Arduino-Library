/*
 * M1Shield Simple Screen Example
 *
 * Basic screen with button handling and LED control.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

// Include the libraries we need
#include <new>            // std::nothrow
#include <M1Shield.h>     // Main M1Shield functions
#include "SimpleScreen.h" // Our simple screen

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
    // Start serial communication (for debug messages)
    Serial.begin(115200);
    Serial.println(F("=== Simple Screen Example ==="));

    // Initialize the M1Shield hardware
    // This sets up display, buttons, joystick, LED, etc.
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }
    else
    {
        Serial.println(F("* M1Shield initialized!"));
    }

    // The joystick is switched off until it is activated. The screen takes
    // joystick up and down like the Up and Down buttons.
    M1Shield.activateJoystick();

    // Create our simple screen and tell M1Shield to use it. With std::nothrow,
    // new returns null when memory is short, and setScreen() refuses a null.
    if (!M1Shield.setScreen(new (std::nothrow) SimpleScreen()))
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }
    Serial.println(F("* Simple screen loaded!"));
    Serial.println(F("Ready! Try pressing buttons on your M1Shield."));
}

void loop()
{
    // This is all you need! M1Shield.loop() handles everything:
    // - Reading button presses
    // - Updating the display
    // - Managing the LED
    // - Calling your screen's methods
    M1Shield.loop();

    // Seriously, that's it! The magic happens in SimpleScreen.cpp
}
