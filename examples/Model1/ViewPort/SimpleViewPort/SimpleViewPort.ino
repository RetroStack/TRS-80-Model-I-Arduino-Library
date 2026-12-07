/*
 * Model 1 Simple ViewPort Example
 *
 * Video output constrained to one rectangular area of the screen.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Arduino.h>
#include <Model1.h>
#include <Video.h>
#include <Cassette.h>

// Video class instance for TRS-80 screen control
Video video;

// Cassette class needed for 32/64 character mode selection
Cassette cassette;

// The viewport the demonstrations work in - a rectangular area that
// constrains all video operations: 10 characters from the left edge, 3 rows
// from the top, 44 characters wide and 10 rows tall
ViewPort workingViewPort = {10, 3, 44, 10};

// Refreshes the Model 1's RAM while the TEST signal is active (Timer 2)
ISR(TIMER2_COMPA_vect)
{
    Model1.nextUpdate();
}

void setup()
{
    // Serial carries the banner and, if the Model I appears to be off, the
    // line below
    Serial.begin(115200);
    Serial.println(F("=== Simple ViewPort Example ==="));

    // Take the bus only while the Model I is switched on (docs/PinMapping.md,
    // Power Order). Pin 17 reads HIGH then, where the shield connects it to
    // edge pin 39 and this Model I has +5V there. The Arduino is switched on
    // first, so the sketch waits up to 10 seconds for pin 17, and 2 seconds
    // more once it reads HIGH, while the Model I starts up. Where pin 17
    // cannot tell, the bus is taken after the 10 seconds anyway.
    if (!Model1.isPowered())
    {
        Serial.println(F("Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on"));
        for (uint8_t i = 0; i < 100 && !Model1.isPowered(); i++)
        {
            delay(100);
        }
        if (Model1.isPowered())
        {
            delay(2000);
        }
        else
        {
            Serial.println(F("Pin 17 still reads LOW: the Model I appears to be off, unless pin 17 is not wired to edge pin 39 or this Model I has no +5V there. The bus is taken anyway; switch the Model I on and press reset."));
        }
    }

    // Initialize the Model 1 hardware interface with RAM refresh on Timer 2:
    // this sketch holds the TEST signal for as long as it runs
    Model1.begin(2);

    // Take control of the TRS-80 bus. Without a logger nothing says why
    // it was refused, so the sketch says that it was and stops.
    if (!Model1.activateTestSignal())
    {
        Serial.println(F("The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)"));
        while (true)
        {
            delay(1000);
        }
    }

    // Set to 64 character mode
    cassette.set64CharacterMode();

    // Configure video system
    video.setLowerCaseMod(false);

    // Apply the viewport to video operations
    video.setViewPort(workingViewPort);
}

void loop()
{
    // Show the viewport boundaries
    demonstrateViewportBoundaries();
    delay(3000);

    // Basic operations within viewport
    demonstrateBasicViewportOperations();
    delay(3000);

    // Show wrapping and clamping at the viewport edges
    demonstrateViewportWrapping();
    delay(3000);

    // Show scrolling within viewport
    demonstrateViewportScrolling();
    delay(3000);
}

void demonstrateViewportBoundaries()
{
    // Clear entire screen first (outside viewport)
    ViewPort fullScreen;
    fullScreen.x = 0;
    fullScreen.y = 0;
    fullScreen.width = M1_VIDEO_COLS;
    fullScreen.height = M1_VIDEO_ROWS;
    video.setViewPort(fullScreen);
    video.cls('.');

    // Reset to our working viewport
    video.setViewPort(workingViewPort);

    // Clear viewport with different character to show boundaries
    video.cls(' ');

    // Draw border around viewport content area, as wide as the viewport. The
    // bottom border ends in the last cell of the viewport, which does not
    // scroll it: that waits for a character to follow.
    video.printF(0, 0, F("+------------------------------------------+"));
    for (int row = 1; row < 9; row++)
    {
        video.printF(0, row, F("I"));
        video.printF(43, row, F("I"));
    }
    video.printF(0, 9, F("+------------------------------------------+"));

    // Label the viewport
    video.printF(15, 4, F("VIEWPORT AREA"));
    video.printF(18, 5, F("44x10 CHARS"));
}

void demonstrateBasicViewportOperations()
{
    video.cls();

    // Show cursor starts at viewport's top-left (0,0 relative to viewport)
    video.print(F("CURSOR AT VIEWPORT ORIGIN"));
    video.println();
    video.println();

    // Basic text output within viewport
    video.println(F("THIS TEXT STAYS WITHIN"));
    video.println(F("THE DEFINED VIEWPORT"));
    video.println();

    // Position text within viewport
    video.printF(5, 6, F("POSITIONED TEXT"));
    video.printF(25, 7, F("MORE TEXT"));

    // Show viewport coordinates vs screen coordinates
    video.printF(0, 8, F("VIEWPORT COORDS"));
    video.printF(0, 9, F("SCREEN: ("));
    video.print(video.getStartX());
    video.print(F(","));
    video.print(video.getStartY());
    video.print(F(")"));
}

void demonstrateViewportWrapping()
{
    video.cls();

    video.println(F("WRAPPING DEMONSTRATION:"));
    video.println();

    // Text that reaches the right edge of the viewport carries on at the start
    // of the next row. Nothing is cut off.
    video.println(F("THIS IS A VERY LONG LINE THAT CARRIES ON IN THE NEXT ROW WHEN IT REACHES THE EDGE"));
    video.println();

    // Position text near/past viewport edges
    video.printF(40, 5, F("EDGE TEXT")); // Near right edge - wraps into row 6
    video.printF(45, 6, F("CLAMPED"));   // Past right edge - starts in the last column (43) and wraps into row 7

    // Show that coordinates are relative to viewport
    video.printF(0, 8, F("LEFT EDGE"));
    video.printF(38, 9, F("RIGHT")); // Near right edge of viewport
}

void demonstrateViewportScrolling()
{
    video.cls();

    video.println(F("SCROLLING IN VIEWPORT:"));
    video.println();

    // Fill viewport with numbered lines to demonstrate scrolling
    for (int i = 1; i <= 15; i++)
    {
        video.print(F("LINE "));
        video.print(i);
        video.print(F(" - VIEWPORT SCROLL TEST"));
        video.println();
        delay(300);
    }

    delay(1000);

    // Manual scrolling demonstration
    video.println();
    video.println(F("MANUAL SCROLL:"));
    delay(1000);

    video.scroll(2); // Scroll 2 lines
    video.println(F("SCROLLED 2 LINES"));
    delay(1000);

    video.scroll(); // Scroll 1 line (default)
    video.println(F("SCROLLED 1 MORE LINE"));
}
