/*
 * Model 1 Simple Cassette Example
 *
 * Character modes, a scale, single tones and the cassette remote.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Arduino.h>
#include <Model1.h>
#include <Cassette.h>

// Cassette class instance for TRS-80 cassette/video control
Cassette cassette;

// Simple melody data for demonstration
int simpleMelody[] = {
    262, 294, 330, 349, 392, 440, 494, 523 // C4 to C5 scale
};

float simpleDurations[] = {
    0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 1.0};

const size_t simpleMelodyLength = 8;

void setup()
{
    // Initialize serial communication
    Serial.begin(115200);
    delay(1000);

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

    // Initialize the Model 1 hardware interface. No refresh timer is selected:
    // its interrupt would stretch the tones this sketch plays. The sketch holds
    // the TEST signal for as long as it runs, so the Model 1's RAM is not
    // refreshed and loses its contents. Reset the Model 1 afterwards.
    Model1.begin();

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

    Serial.println(F("=== Simple Cassette Example ==="));
    Serial.println(F("Basic cassette and video control operations"));
    Serial.println(F("The Model I's RAM is not refreshed while this runs: reset the Model I afterwards."));
    Serial.println();
}

void loop()
{
    // Character mode demonstrations
    demonstrateCharacterModes();
    delay(3000);

    // Simple sound demonstration
    demonstrateSimpleSound();
    delay(3000);

    // Remote control demonstration
    demonstrateRemoteControl();
    delay(3000);
}

void demonstrateCharacterModes()
{
    Serial.println(F("--- Character Mode Control ---"));

    // Check current mode
    bool is64Mode = cassette.is64CharacterMode();
    Serial.print(F("Current mode: "));
    Serial.println(is64Mode ? F("64 characters") : F("32 characters"));

    // Switch to 64-character mode
    Serial.println(F("Setting 64-character mode..."));
    cassette.set64CharacterMode();
    delay(1000);

    // Verify the change
    is64Mode = cassette.is64CharacterMode();
    Serial.print(F("Mode is now: "));
    Serial.println(is64Mode ? F("64 characters") : F("32 characters"));
    delay(2000);

    // Switch to 32-character mode
    Serial.println(F("Setting 32-character mode..."));
    cassette.set32CharacterMode();
    delay(1000);

    // Verify the change
    is64Mode = cassette.is64CharacterMode();
    Serial.print(F("Mode is now: "));
    Serial.println(is64Mode ? F("64 characters") : F("32 characters"));
    delay(2000);

    // Return to 64-character mode for normal operation
    Serial.println(F("Returning to 64-character mode..."));
    cassette.set64CharacterMode();

    Serial.println();
}

void demonstrateSimpleSound()
{
    Serial.println(F("--- Simple Sound Generation ---"));

    // Play a simple ascending scale
    Serial.println(F("Playing simple scale..."));
    cassette.playSong(simpleMelody, simpleDurations, simpleMelodyLength, 120);

    Serial.println(F("Scale complete"));
    delay(1000);

    // Play some individual tones
    Serial.println(F("Playing individual tones:"));

    playTone(F("Middle C (262 Hz)"), 262);
    playTone(F("A440 (440 Hz)"), 440);
    playTone(F("High C (523 Hz)"), 523);

    Serial.println();
}

// Announce a tone, play it for 900 ms and pause before the next one
void playTone(const __FlashStringHelper *label, uint16_t frequency)
{
    Serial.println(label);
    if (cassette.play(frequency, 900))
    {
        delay(100);
    }
    delay(750);
}

void demonstrateRemoteControl()
{
    Serial.println(F("--- Remote Control Operations ---"));

    // The remote control typically controls cassette motor/relay
    Serial.println(F("Activating remote control..."));
    cassette.activateRemote();

    Serial.println(F("Remote is now active"));
    Serial.println(F("(This would typically start a cassette motor)"));
    delay(2000);

    Serial.println(F("Deactivating remote control..."));
    cassette.deactivateRemote();

    Serial.println(F("Remote is now inactive"));
    Serial.println(F("(This would typically stop a cassette motor)"));
    delay(1000);

    Serial.println(F("Remote control demonstration complete"));
    Serial.println();
}
