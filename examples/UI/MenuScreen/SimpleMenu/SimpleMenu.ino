/*
 * M1Shield Simple MenuScreen Example
 *
 * Basic menu with LED color selection.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

// Include the libraries we need
#include <new>          // std::nothrow
#include <M1Shield.h>   // Main M1Shield functions
#include "SimpleMenu.h" // Our simple menu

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
    // Start serial communication for debug messages
    // (Open "Serial Monitor" in Arduino IDE to see these)
    Serial.begin(115200);
    Serial.println(F("=== Simple MenuScreen Example ==="));

    // Initialize the M1Shield hardware
    // This sets up display, buttons, joystick, LED, etc.
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }
    else
    {
        Serial.println(F("Hardware initialized!"));
    }

    // The joystick is switched off until it is activated. The menu moves and
    // selects with it as it does with the buttons.
    M1Shield.activateJoystick();

    // Set our menu as the active screen
    Serial.println(F("Setting main menu..."));
    if (!M1Shield.setScreen(new (std::nothrow) SimpleMenu()))
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }

    Serial.println(F("Menu loaded!"));
    Serial.println();
    Serial.println(F("=== SIMPLE MENU TUTORIAL ==="));
    Serial.println(F("This example shows basic MenuScreen usage:"));
    Serial.println(F("- Simple menu with 5 items"));
    Serial.println(F("- Up/Down navigation"));
    Serial.println(F("- Menu selection handling"));
    Serial.println(F("- LED color feedback"));
    Serial.println();
    Serial.println(F("=== CONTROLS ==="));
    Serial.println(F("- [^v] Move: UP and DOWN, or the joystick"));
    Serial.println(F("- [S] Select: SELECT, the joystick press, LEFT or RIGHT"));
    Serial.println(F("- MENU does nothing: this menu is the only screen"));
    Serial.println(F("- Watch the LED change colors!"));
    Serial.println();
    Serial.println(F("Ready! Start navigating your first menu!"));
}

void loop()
{
    // This is all you need! M1Shield.loop() handles everything:
    // - Reading button presses and joystick movement
    // - Calling your menu's methods automatically
    // - Managing the display updates
    // - Everything else!
    M1Shield.loop();

    // The magic happens in SimpleMenu.cpp!
}
