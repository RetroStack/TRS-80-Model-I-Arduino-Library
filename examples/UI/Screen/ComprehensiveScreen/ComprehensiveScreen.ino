/*
 * M1Shield Comprehensive Screen Example
 *
 * A demonstration of the main Screen class features.
 * See README.md for complete documentation and learning guide.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <new>
#include <M1Shield.h>
#include <SerialLogger.h>
#include "ComprehensiveScreen.h" // Our comprehensive screen examples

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

// Serial logger for debugging M1Shield issues
SerialLogger logger;

void setup()
{
    // Start serial communication for debug messages
    Serial.begin(115200);
    delay(1000); // Give serial time to initialize

    Serial.println(F("=== Comprehensive Screen Example ==="));
    Serial.println(F("Demonstrating the main Screen class capabilities"));

    // Set up logging for M1Shield to capture any errors
    M1Shield.setLogger(logger); // <-- Sets logger onto all attached screen automatically

    // Initialize the M1Shield hardware
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }

    // Enable joystick input for comprehensive input testing
    M1Shield.activateJoystick();

    // Set our comprehensive screen as the active screen
    if (!M1Shield.setScreen(new (std::nothrow) ComprehensiveScreen()))
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }
    Serial.println(F("Screen demo loaded successfully!"));

    Serial.println();
    Serial.println(F("=== SCREEN FEATURES TUTORIAL ==="));
    Serial.println(F("This example demonstrates the main Screen base class capabilities:"));
    Serial.println(F("1. Complete input handling (all buttons + joystick)"));
    Serial.println(F("2. Screen lifecycle management (open/close/active)"));
    Serial.println(F("3. Display size adaptation (small/large displays)"));
    Serial.println(F("4. Screen navigation and transitions"));
    Serial.println(F("5. Every input shown, several buttons at once included"));
    Serial.println(F("6. Performance optimization and real-time updates"));
    Serial.println();
    Serial.println(F("=== CONTROLS ==="));
    Serial.println(F("List of demos:  [^v] Move (buttons or stick)  [S] Launch the selected demo (MENU as well)"));
    Serial.println(F("Input demo:     every button and the joystick are shown; [S] twice goes back"));
    Serial.println(F("Animation demo: [^v] Speed  [<] Stats  [>] Reset  [Joy] Pause (the joystick press)  [M] Back"));
    Serial.println();
    Serial.println(F("=== DEMOS ==="));
    Serial.println(F("1. INPUT DEMO: Tests all input capabilities"));
    Serial.println(F("2. ANIMATION DEMO: Demonstrates real-time updates"));
    Serial.println(F("Press SELECT to launch the selected demo!"));
    Serial.println();
    Serial.println(F("Ready! Start exploring the demos!"));
}

void loop()
{
    // Let M1Shield handle input and call our screen's methods
    M1Shield.loop();
}
