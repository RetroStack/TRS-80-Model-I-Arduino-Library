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

    // Initialize the Model 1 hardware interface with RAM refresh on Timer 2:
    // this sketch holds the TEST signal for as long as it runs
    Model1.begin(2);

    // Take control of the TRS-80 bus
    Model1.activateTestSignal();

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
        Serial.print(F("Key pressed (simple): "));

        // Display the character if it's printable
        if (pressedKey >= 32 && pressedKey <= 126)
        {
            Serial.print(F("'"));
            Serial.print((char)pressedKey);
            Serial.print(F("' "));
        }

        // Always show the hex value
        Serial.print(F("(0x"));
        printHex2(pressedKey);
        Serial.println(F(")"));

        // Provide helpful information for special keys
        interpretSpecialKey(pressedKey);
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
            uint8_t keyValue = it.keyValue();

            Serial.print(F("Key pressed (iterator): "));

            // Display the character if it's printable
            if (keyValue >= 32 && keyValue <= 126)
            {
                Serial.print(F("'"));
                Serial.print((char)keyValue);
                Serial.print(F("' "));
            }

            // Always show the hex value
            Serial.print(F("(0x"));
            printHex2(keyValue);
            Serial.println(F(")"));

            // Provide helpful information for special keys
            interpretSpecialKey(keyValue);
        }

        // Move to the next change
        it.next();
    }
}

void interpretSpecialKey(uint8_t keyCode)
{
    // Provide helpful interpretation of special TRS-80 keys. The keys without
    // a character of their own are reported with the KEY_* values.
    switch (keyCode)
    {
    case KeyboardChangeIterator::KEY_ENTER:
        Serial.println(F("  -> ENTER key"));
        break;
    case KeyboardChangeIterator::KEY_SPACE:
        Serial.println(F("  -> SPACE key"));
        break;
    case KeyboardChangeIterator::KEY_BREAK:
        Serial.println(F("  -> BREAK key"));
        break;
    case KeyboardChangeIterator::KEY_CLEAR:
        Serial.println(F("  -> CLEAR key"));
        break;
    case KeyboardChangeIterator::KEY_SHIFT:
        Serial.println(F("  -> SHIFT key"));
        break;
    case KeyboardChangeIterator::KEY_UP:
        Serial.println(F("  -> UP ARROW"));
        break;
    case KeyboardChangeIterator::KEY_DOWN:
        Serial.println(F("  -> DOWN ARROW"));
        break;
    case KeyboardChangeIterator::KEY_RIGHT:
        Serial.println(F("  -> RIGHT ARROW"));
        break;
    case KeyboardChangeIterator::KEY_LEFT:
        Serial.println(F("  -> LEFT ARROW"));
        break;
    default:
        // Check for digits and letters
        if (keyCode >= '0' && keyCode <= '9')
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
            Serial.print(F("  -> Special/Control key ("));
            Serial.print(keyCode);
            Serial.println(F(")"));
        }
        break;
    }
}

// Print a byte as two hex digits
void printHex2(uint8_t value)
{
    if (value < 0x10)
        Serial.print('0');
    Serial.print(value, HEX);
}
