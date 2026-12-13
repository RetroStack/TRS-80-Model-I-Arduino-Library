/*
 * M1Shield Comprehensive Render Targets Example
 *
 * Draws one UI to several destinations at once and lets you switch each on
 * and off at runtime. See README.md for complete documentation.
 *
 * Out of the box this runs on a single panel plus a "serial mirror" target,
 * so it is useful with no extra hardware. Set SECOND_PANEL_PRESENT to true
 * once you have wired a second panel.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <new>
#include <M1Shield.h>
#include <DisplayRenderTarget.h>
#include <SerialLogger.h>
#include "MirrorTarget.h"
#include "TargetsScreen.h"

// ---------------------------------------------------------------------------
// STEP 1: the primary display
// ---------------------------------------------------------------------------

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

// ---------------------------------------------------------------------------
// STEP 2: a second physical panel (optional)
// ---------------------------------------------------------------------------
//
// Set this to true once a second panel is wired to the pins below.
// It is a constexpr rather than an #ifdef so the compiler still type-checks
// the code below even when it is false, and -Os removes the dead branch.
constexpr bool SECOND_PANEL_PRESENT = false;

// Pins for the second panel.
//
// The TRS-80 bus uses pins 2-3, 14-19, 22-37, 44-48 and A0-A7 (17 is wired
// to edge pin 39 of the Model 1), the shield uses 4, 8-13, 38-43, 49 and
// A8-A15, and 50-52 are the hardware SPI bus. Pins 0 and 1 are the serial
// port, and 20 and 21 the I2C pins on the shield's header. Pin 53, the SPI
// select, is not free either: every mount of the SD card makes it an output
// and drives it high. That leaves 5, 6 and 7.
//
// WHETHER THEY ARE PHYSICALLY BROKEN OUT ON YOUR BOARD IS YOURS TO VERIFY -
// check your shield before wiring anything.
//
// These pins, and SCK and MOSI at the Mega, carry 5 V and pass no divider: a
// 3.3 V panel needs a divider or level shifter on every line (see README.md).
constexpr int8_t SECOND_PANEL_CS = 5;
constexpr int8_t SECOND_PANEL_DC = 6;

// The second panel needs its own reset line, or none at all (-1). It must not
// share the primary's reset pin: the Adafruit driver toggles reset while
// initializing, which would reset the primary panel and leave it blank.
constexpr int8_t SECOND_PANEL_RST = 7;

// The second panel's driver. Included unconditionally so the compiler (and CI)
// type-check the registration below even while SECOND_PANEL_PRESENT is false.
#include <Display_ST7735.h>
Display_ST7735 secondPanelProvider;
DisplayRenderTarget secondPanel(secondPanelProvider);

// ---------------------------------------------------------------------------
// STEP 3: a custom target - mirrors the UI to the Serial Monitor
// ---------------------------------------------------------------------------
//
// Costs 1024 bytes of SRAM for its 128x64 canvas. Use MirrorTarget(64, 32)
// for 256 bytes if you need the room.
MirrorTarget serialMirror(128, 64);

// addDisplay() says through the logger of M1Shield why it refuses a panel,
// for example which pin is taken and by what
SerialLogger logger;

void setup()
{
    Serial.begin(115200);
    Serial.println(F("=== Comprehensive RenderTargets Example ==="));

    // Set before begin(), so that every reason reaches Serial
    M1Shield.setLogger(logger);

    // The primary panel registers itself as render target 0
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }

    // A second physical panel, if one is wired
    if (SECOND_PANEL_PRESENT)
    {
        if (M1Shield.addDisplay(secondPanel, SECOND_PANEL_CS, SECOND_PANEL_DC, SECOND_PANEL_RST))
        {
            Serial.println(F("Second panel registered"));
        }
        else
        {
            Serial.println(F("Second panel not added (reason above)"));
        }
    }

    // The serial mirror needs no hardware at all, unless there was no memory
    // for its canvas
    if (serialMirror.isValid() && M1Shield.getRenderManager().addRenderTarget(&serialMirror))
    {
        Serial.println(F("Serial mirror registered"));
    }
    else
    {
        Serial.println(F("Serial mirror not registered"));
    }

    Serial.print(F("Render targets registered: "));
    Serial.println(M1Shield.getRenderManager().getRenderTargetCount());

    if (!M1Shield.setScreen(new (std::nothrow) TargetsScreen()))
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }
}

void loop()
{
    // Handle all M1Shield operations
    M1Shield.loop();

    // Print the last frame drawn to the mirror, at most once per interval
    serialMirror.flush();
}
