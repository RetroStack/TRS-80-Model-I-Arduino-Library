/*
 * Model 1 Comprehensive Keyboard Example
 *
 * Key press statistics, key combinations, typing analysis and the key matrix on Serial.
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

// Keyboard class instance for TRS-80 keyboard input
Keyboard keyboard;

// Keyboard analysis structures
struct KeyStatistics
{
    uint32_t totalKeyPresses;
    uint32_t alphaKeys;
    uint32_t numericKeys;
    uint32_t specialKeys;
    uint32_t controlKeys;
    unsigned long lastKeyTime;
    unsigned long sessionStart;
};

struct KeyboardState
{
    uint8_t currentKeys[64]; // Value each held key was pressed with, by key index (0 while the key is up)
    uint8_t keyCount;
    bool shiftPressed;
    unsigned long lastScanTime;
};

KeyStatistics stats = {};
KeyboardState keyState = {};

// Refreshes the Model 1's RAM while the TEST signal is active (Timer 2)
ISR(TIMER2_COMPA_vect)
{
    Model1.nextUpdate();
}

void setup()
{
    // Initialize serial communication at high speed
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
    keyboard.update();

    // Initialize statistics. Until the first press the keyboard has been idle
    // since now.
    stats.sessionStart = millis();
    stats.lastKeyTime = stats.sessionStart;
    keyState.lastScanTime = millis();

    Serial.println(F("=== Comprehensive Keyboard Example ==="));
    Serial.println(F("Advanced keyboard analysis and diagnostics"));
    Serial.println(F("Press keys on the TRS-80 keyboard for detailed analysis..."));
    Serial.println();
}

void loop()
{
    // Advanced keyboard state analysis
    demonstrateAdvancedKeyboardAnalysis();

    // Key combination detection
    demonstrateKeyCombinations();

    // Typing pattern analysis
    demonstrateTypingAnalysis();

    // Keyboard diagnostics
    demonstrateKeyboardDiagnostics();

    // Display periodic statistics
    displayPeriodicStatistics();

    // Update scan timing
    keyState.lastScanTime = millis();

    // Controlled scan rate
    delay(10);
}

void demonstrateAdvancedKeyboardAnalysis()
{
    // Get all keyboard changes with detailed analysis
    KeyboardChangeIterator it = keyboard.changes();

    // SHIFT as it is in this scan, for every key reported in it: the
    // iterator reaches SHIFT, the last key of the matrix, after the others
    keyState.shiftPressed = it.isShiftPressed();

    while (it.hasNext())
    {
        uint8_t keyIndex = it.keyIndex();
        uint8_t keyValue = it.keyValue();

        if (it.wasJustPressed())
        {
            handleKeyPress(keyIndex, keyValue);
        }
        else if (it.wasReleased())
        {
            handleKeyRelease(keyIndex, keyValue);
        }

        it.next();
    }
}

void handleKeyPress(uint8_t keyIndex, uint8_t keyValue)
{
    // Update statistics; the time since the key before this one is taken first
    unsigned long currentTime = millis();
    unsigned long timeSinceLastKey = currentTime - stats.lastKeyTime;
    stats.totalKeyPresses++;
    stats.lastKeyTime = currentTime;

    // Categorize the key
    categorizeKey(keyValue);

    // Add to the held keys. A key is tracked by its index in the matrix (0-63):
    // its value depends on SHIFT, which can change before the key is released.
    if (keyState.currentKeys[keyIndex] == 0)
    {
        keyState.currentKeys[keyIndex] = keyValue;
        keyState.keyCount++;
    }

    // Update modifier states
    updateModifierState(keyValue, true);

    // Display detailed key information
    displayKeyPressDetails(keyValue, timeSinceLastKey);
}

void handleKeyRelease(uint8_t keyIndex, uint8_t keyValue)
{
    // Remove from the held keys and name the key as it was pressed. A key that
    // was already down when the sketch started is not among them.
    if (keyState.currentKeys[keyIndex] != 0)
    {
        keyValue = keyState.currentKeys[keyIndex];
        keyState.currentKeys[keyIndex] = 0;
        keyState.keyCount--;
    }

    // Update modifier states
    updateModifierState(keyValue, false);

    Serial.print(F("Key released: "));
    displayKeyInfo(keyValue);
    Serial.println();
}

void categorizeKey(uint8_t keyValue)
{
    if (keyValue >= 'A' && keyValue <= 'Z')
    {
        stats.alphaKeys++;
    }
    else if (keyValue >= 'a' && keyValue <= 'z')
    {
        stats.alphaKeys++;
    }
    else if (keyValue >= '0' && keyValue <= '9')
    {
        stats.numericKeys++;
    }
    else if (keyValue < 32 || keyValue > 126)
    {
        // The keys without a character: ENTER, BREAK, CLEAR, the arrows and SHIFT
        stats.controlKeys++;
    }
    else
    {
        stats.specialKeys++;
    }
}

void updateModifierState(uint8_t keyValue, bool pressed)
{
    // SHIFT is the only modifier key on the Model 1 keyboard
    if (keyValue == KeyboardChangeIterator::KEY_SHIFT)
    {
        keyState.shiftPressed = pressed;
    }
}

void displayKeyPressDetails(uint8_t keyValue, unsigned long timeSinceLastKey)
{
    Serial.print(F("Key press #"));
    Serial.print(stats.totalKeyPresses);
    Serial.print(F(": "));
    displayKeyInfo(keyValue);

    // The time since the press before; the first press has none
    if (stats.totalKeyPresses > 1)
    {
        Serial.print(F(" | Time: +"));
        Serial.print(timeSinceLastKey);
        Serial.print(F(" ms"));
    }

    if (keyState.keyCount > 1)
    {
        Serial.print(F(" | Chord: "));
        Serial.print(keyState.keyCount);
        Serial.print(F(" keys"));
    }

    if (keyState.shiftPressed && keyValue != KeyboardChangeIterator::KEY_SHIFT)
    {
        Serial.print(F(" | +SHIFT"));
    }

    Serial.println();
}

void displayKeyInfo(uint8_t keyValue)
{
    // Display character if printable
    if (keyValue >= 32 && keyValue <= 126)
    {
        Serial.print(F("'"));
        Serial.print((char)keyValue);
        Serial.print(F("'"));
    }
    else
    {
        // The keys without a character of their own have a name
        const __FlashStringHelper *name = KeyboardChangeIterator::specialKeyName(keyValue);

        Serial.print(F("["));
        Serial.print(name != nullptr ? name : F("UNKNOWN"));
        Serial.print(F("]"));
    }

    char hex[3]; // Two hex digits and the terminating zero
    Serial.print(F(" (0x"));
    Serial.print(uint8ToHex(keyValue, hex));
    Serial.print(F(")"));
}

void demonstrateKeyCombinations()
{
    // Only check for combinations when multiple keys are pressed
    if (keyState.keyCount > 1)
    {
        static unsigned long lastComboReport = 0;
        unsigned long currentTime = millis();

        // Report combinations every 100ms to avoid spam
        if (currentTime - lastComboReport > 100)
        {
            Serial.print(F("Key combination detected: "));
            bool firstKey = true;
            for (uint8_t i = 0; i < 64; i++)
            {
                if (keyState.currentKeys[i] == 0)
                    continue;

                if (!firstKey)
                    Serial.print(F(" + "));
                displayKeyInfo(keyState.currentKeys[i]);
                firstKey = false;
            }
            Serial.println();

            lastComboReport = currentTime;
        }
    }
}

void demonstrateTypingAnalysis()
{
    static unsigned long lastAnalysis = 0;
    static uint32_t lastKeyCount = 0;
    unsigned long currentTime = millis();

    // Perform typing analysis every 5 seconds
    if (currentTime - lastAnalysis > 5000 && stats.totalKeyPresses > lastKeyCount)
    {
        unsigned long sessionTime = currentTime - stats.sessionStart;
        float keysPerMinute = (float)(stats.totalKeyPresses * 60000) / sessionTime;
        float keysPerSecond = (float)stats.totalKeyPresses / (sessionTime / 1000.0);

        Serial.println(F("--- Typing Analysis ---"));
        Serial.print(F("Keys per minute: "));
        Serial.println(keysPerMinute, 1);
        Serial.print(F("Keys per second: "));
        Serial.println(keysPerSecond, 2);

        // Calculate key distribution
        float alphaPercent = (float)stats.alphaKeys / stats.totalKeyPresses * 100;
        float numericPercent = (float)stats.numericKeys / stats.totalKeyPresses * 100;
        float specialPercent = (float)stats.specialKeys / stats.totalKeyPresses * 100;
        float controlPercent = (float)stats.controlKeys / stats.totalKeyPresses * 100;

        Serial.print(F("Key distribution - Alpha: "));
        Serial.print(alphaPercent, 1);
        Serial.print(F("%, Numeric: "));
        Serial.print(numericPercent, 1);
        Serial.print(F("%, Special: "));
        Serial.print(specialPercent, 1);
        Serial.print(F("%, Control: "));
        Serial.print(controlPercent, 1);
        Serial.println(F("%"));
        Serial.println();

        lastAnalysis = currentTime;
        lastKeyCount = stats.totalKeyPresses;
    }
}

void demonstrateKeyboardDiagnostics()
{
    static unsigned long lastDiagnostic = 0;
    unsigned long currentTime = millis();

    // Perform diagnostics every 10 seconds
    if (currentTime - lastDiagnostic > 10000)
    {
        Serial.println(F("--- Keyboard Diagnostics ---"));

        // Check keyboard responsiveness
        unsigned long timeSinceLastKey = currentTime - stats.lastKeyTime;
        if (timeSinceLastKey > 30000) // 30 seconds without input
        {
            Serial.println(F("Keyboard idle for >30 seconds"));
        }
        else if (timeSinceLastKey > 5000) // 5 seconds without input
        {
            Serial.print(F("Keyboard idle for "));
            Serial.print(timeSinceLastKey / 1000);
            Serial.println(F(" seconds"));
        }
        else
        {
            Serial.println(F("Keyboard active"));
        }

        // Scan timing analysis
        unsigned long scanInterval = currentTime - keyState.lastScanTime;
        Serial.print(F("Scan interval: "));
        Serial.print(scanInterval);
        Serial.println(F(" ms"));

        if (scanInterval > 50)
        {
            Serial.println(F("Warning: Scan interval >50 ms - may miss rapid keypresses"));
        }

        // Memory usage check
        Serial.print(F("Currently pressed keys: "));
        Serial.println(keyState.keyCount);

        if (keyState.keyCount > 10)
        {
            Serial.println(F("Warning: Many keys pressed simultaneously"));
        }

        // The matrix as it is now, read directly: these calls leave the state
        // that changes() compares with alone. readState() reads all eight
        // rows, a byte each with bit 0 for column 0, as readRow() reads one.
        char hex[3]; // Two hex digits and the terminating zero
        uint8_t rows[KeyboardChangeIterator::ROWS];
        if (keyboard.readState(rows))
        {
            Serial.print(F("Key matrix, rows 0-7:"));
            for (uint8_t row = 0; row < KeyboardChangeIterator::ROWS; row++)
            {
                Serial.print(' ');
                Serial.print(uint8ToHex(rows[row], hex));
            }
            Serial.println();
        }

        Serial.print(F("Row 7, SHIFT in bit 0: 0x"));
        Serial.println(uint8ToHex(keyboard.readRow(KeyboardChangeIterator::SHIFT_ROW), hex));
        Serial.print(F("SHIFT down now: "));
        Serial.println(keyboard.isShiftPressed() ? F("yes") : F("no"));

        Serial.println();
        lastDiagnostic = currentTime;
    }
}

void displayPeriodicStatistics()
{
    static unsigned long lastStats = 0;
    unsigned long currentTime = millis();

    // Display statistics every 30 seconds
    if (currentTime - lastStats > 30000 && stats.totalKeyPresses > 0)
    {
        unsigned long sessionTime = currentTime - stats.sessionStart;

        Serial.println(F("=== Session Statistics ==="));
        Serial.print(F("Session time: "));
        Serial.print(sessionTime / 1000);
        Serial.println(F(" seconds"));
        Serial.print(F("Total key presses: "));
        Serial.println(stats.totalKeyPresses);
        Serial.print(F("Alpha keys: "));
        Serial.println(stats.alphaKeys);
        Serial.print(F("Numeric keys: "));
        Serial.println(stats.numericKeys);
        Serial.print(F("Special keys: "));
        Serial.println(stats.specialKeys);
        Serial.print(F("Control keys: "));
        Serial.println(stats.controlKeys);
        Serial.println(F("========================"));
        Serial.println();

        lastStats = currentTime;
    }
}
