/*
 * Model 1 Simple Keyboard Example
 *
 * Key presses read in two ways and reported on Serial.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Arduino.h>
// Model1.h comes before Keyboard.h: Arduino's own Keyboard library has a
// Keyboard.h too, and a sketch that includes Keyboard.h first gets that one
#include <Model1.h>
#include <Keyboard.h>

// Keyboard class instances for TRS-80 keyboard input.
//
// A Keyboard object remembers the keyboard as it last saw it. Reading the
// changes, with changes() or with getFirstJustPressedKey(), moves that memory
// on, so every key press is reported once per object. Each of the two methods
// shown below has an object of its own and therefore sees every key press.
Keyboard simpleKeyboard;
Keyboard iteratorKeyboard;

// Refreshes the Model 1's RAM while the TEST signal is active (Timer 2)
ISR(TIMER2_COMPA_vect)
{
    Model1.nextUpdate();
}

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

    // Initialize keyboard state
    simpleKeyboard.update();
    iteratorKeyboard.update();

    Serial.println(F("=== Simple Keyboard Example ==="));
    Serial.println(F("Basic keyboard input demonstration"));
    Serial.println(F("Press keys on the TRS-80 keyboard..."));
    Serial.println();
}

void loop()
{
    // Method 1: Simple key detection
    demonstrateSimpleKeyDetection();

    // Method 2: Change iterator approach
    demonstrateChangeIterator();

    // Small delay to prevent overwhelming the serial output
    delay(50);
}

void demonstrateSimpleKeyDetection()
{
    // Check for any key that was just pressed
    uint8_t pressedKey = simpleKeyboard.getFirstJustPressedKey();

    if (pressedKey != 0)
    {
        reportKey(F("simple"), pressedKey);
    }
}

void demonstrateChangeIterator()
{
    // Get all keyboard changes since the last scan
    KeyboardChangeIterator it = iteratorKeyboard.changes();

    // Process all changes
    while (it.hasNext())
    {
        if (it.wasJustPressed())
        {
            reportKey(F("iterator"), it.keyValue());
        }

        // Move to the next change
        it.next();
    }
}

// Report a key that went down, read by the method named
void reportKey(const __FlashStringHelper *method, uint8_t keyValue)
{
    Serial.print(F("Key pressed ("));
    Serial.print(method);
    Serial.print(F("): "));

    // Display the character if it's printable
    if (keyValue >= 32 && keyValue <= 126)
    {
        Serial.print(F("'"));
        Serial.print((char)keyValue);
        Serial.print(F("' "));
    }

    // Always show the hex value
    char hex[3]; // Two hex digits and the terminating zero
    Serial.print(F("(0x"));
    Serial.print(uint8ToHex(keyValue, hex));
    Serial.println(F(")"));

    // Provide helpful information for special keys
    interpretSpecialKey(keyValue);
}

void interpretSpecialKey(uint8_t keyCode)
{
    // Provide helpful interpretation of special TRS-80 keys. The keys without
    // a character of their own are reported with the KEY_* values, and the
    // library has a name for each of them.
    const __FlashStringHelper *name = KeyboardChangeIterator::specialKeyName(keyCode);
    if (name != nullptr)
    {
        bool isArrow = keyCode == KeyboardChangeIterator::KEY_UP || keyCode == KeyboardChangeIterator::KEY_DOWN ||
                       keyCode == KeyboardChangeIterator::KEY_RIGHT || keyCode == KeyboardChangeIterator::KEY_LEFT;

        Serial.print(F("  -> "));
        Serial.print(name);
        Serial.println(isArrow ? F(" ARROW") : F(" key"));
    }
    // Check for digits and letters
    else if (keyCode >= '0' && keyCode <= '9')
    {
        Serial.println(F("  -> Number"));
    }
    else if (keyCode >= 'A' && keyCode <= 'Z')
    {
        Serial.println(F("  -> Letter (uppercase)"));
    }
    else if (keyCode >= 'a' && keyCode <= 'z')
    {
        Serial.println(F("  -> Letter (lowercase)"));
    }
    else if (keyCode >= 32 && keyCode <= 126)
    {
        Serial.println(F("  -> Printable character"));
    }
    else
    {
        char hex[3]; // Two hex digits and the terminating zero
        Serial.print(F("  -> Special/Control key (0x"));
        Serial.print(uint8ToHex(keyCode, hex));
        Serial.println(F(")"));
    }
}
