/*
 * Model 1 Simple Video Example
 *
 * Clearing, printing, cursor positioning and scrolling on the Model 1 screen.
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
    Serial.println(F("=== Simple Video Example ==="));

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

    // Take control of the TRS-80 bus (required for video operations).
    // Without a logger nothing says why it was refused, so the sketch says
    // that it was and stops.
    if (!Model1.activateTestSignal())
    {
        Serial.println(F("The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)"));
        while (true)
        {
            delay(1000);
        }
    }

    // Set to 64 character mode for maximum screen width
    cassette.set64CharacterMode();

    // Configure for systems without lowercase modification
    // Set to true if your TRS-80 has a lowercase mod installed
    video.setLowerCaseMod(false);
}

void loop()
{
    // Basic screen clearing demonstrations
    demonstrateScreenClearing();
    delay(2000);

    // Basic text output demonstrations
    demonstrateTextOutput();
    delay(2000);

    // Basic cursor positioning demonstrations
    demonstrateCursorPositioning();
    delay(2000);

    // Basic scrolling demonstration
    demonstrateScrolling();
    delay(2000);
}

void demonstrateScreenClearing()
{
    // Clear screen with spaces (default)
    video.cls();
    delay(1000);

    // Clear screen with a specific character
    video.cls('*');
    delay(1000);

    // Clear screen with a repeating string
    video.clsF(F("HELLO "));
    delay(1000);
}

void demonstrateTextOutput()
{
    video.cls();

    // Print at current cursor location (top-left after cls)
    video.print(F("BASIC VIDEO OUTPUT"));
    delay(1000);

    // Move to new line and print
    video.println();
    video.println(F("SECOND LINE"));
    delay(1000);

    // Print at specific coordinates
    video.printF(10, 5, F("POSITIONED TEXT"));
    delay(1000);
}

void demonstrateCursorPositioning()
{
    video.cls();

    // Get and display current cursor position
    video.print(F("CURSOR AT: "));
    video.print(video.getX());
    video.print(F(","));
    video.print(video.getY());
    delay(1000);

    // Move cursor to center of screen
    video.setXY(25, 8);
    video.print(F("CENTER"));
    delay(1000);

    // Move cursor to bottom-right area
    video.setXY(50, 14);
    video.print(F("BOTTOM RIGHT"));
    delay(1000);
}

void demonstrateScrolling()
{
    video.cls();

    // Fill screen with numbered lines
    for (int i = 1; i <= 20; i++)
    {
        video.print(F("LINE "));
        video.print(i);
        video.println();
    }
    delay(2000);

    // Demonstrate single-line scrolling
    video.scroll();
    delay(1000);

    // Demonstrate multi-line scrolling
    video.scroll(3);
    delay(2000);
}
