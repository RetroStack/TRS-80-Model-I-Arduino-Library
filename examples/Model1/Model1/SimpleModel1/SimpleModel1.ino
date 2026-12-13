/*
 * Model 1 Simple Model1 Example
 *
 * Reading, writing, filling and copying Model 1 memory.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Arduino.h>
#include <Model1.h>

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

    Serial.println(F("=== Simple Model1 Example ==="));
    Serial.println(F("Basic hardware interface operations"));
    Serial.println();
}

void loop()
{
    // Basic memory operations
    demonstrateBasicMemoryOperations();
    delay(3000);

    // Memory block operations
    demonstrateMemoryBlockOperations();
    delay(3000);
}

void demonstrateBasicMemoryOperations()
{
    Serial.println(F("--- Basic Memory Operations ---"));

    // Single byte read/write operations
    uint16_t testAddress = M1_VIDEO_START; // Video RAM start

    // Read current value. uint16ToHex() and uint8ToHex() write a value as
    // four or two hex digits, padded with zeros.
    char hex[5]; // Up to four hex digits and the terminating zero
    uint8_t originalValue = Model1.readMemory(testAddress);
    Serial.print(F("Original value at 0x"));
    Serial.print(uint16ToHex(testAddress, hex));
    Serial.print(F(": 0x"));
    Serial.println(uint8ToHex(originalValue, hex));

    // Write a test value (space character)
    uint8_t testValue = 0x20; // Space character
    Model1.writeMemory(testAddress, testValue);
    Serial.print(F("Wrote 0x"));
    Serial.print(uint8ToHex(testValue, hex));
    Serial.println(F(" (space character)"));

    // Read back to verify
    uint8_t readBack = Model1.readMemory(testAddress);
    Serial.print(F("Read back: 0x"));
    Serial.println(uint8ToHex(readBack, hex));

    if (readBack == testValue)
    {
        Serial.println(F("Memory write/read: SUCCESS"));
    }
    else
    {
        Serial.println(F("Memory write/read: FAILED"));
    }

    // Restore original value
    Model1.writeMemory(testAddress, originalValue);
    Serial.println(F("Original value restored"));
    Serial.println();
}

void demonstrateMemoryBlockOperations()
{
    Serial.println(F("--- Memory Block Operations ---"));

    uint16_t baseAddress = M1_VIDEO_START + M1_VIDEO_COLS; // Second line of video RAM
    const uint16_t testAreaLength = 30;

    // Keep a copy of the test area. readMemory() with a length returns a
    // buffer it allocates, or nullptr when it cannot: check it before use.
    uint8_t *originalArea = Model1.readMemory(baseAddress, testAreaLength);
    if (!originalArea)
    {
        Serial.println(F("Could not read the test area - demonstration skipped"));
        Serial.println();
        return;
    }

    // Write data array
    uint8_t testData[] = {'H', 'E', 'L', 'L', 'O'};
    const uint8_t testDataLength = sizeof(testData);
    Serial.println(F("Writing 'HELLO' to video memory..."));
    Model1.writeMemory(baseAddress, testData, testDataLength);

    // Read back the data
    uint8_t *readData = Model1.readMemory(baseAddress, testDataLength);
    Serial.print(F("Read back: "));
    if (readData)
    {
        for (int i = 0; i < testDataLength; i++)
        {
            Serial.print((char)readData[i]);
        }
        free(readData); // Clean up allocated memory
    }
    else
    {
        Serial.print(F("(read failed)"));
    }
    Serial.println();

    // Demonstrate fill operation
    Serial.println(F("Filling 10 bytes with 'A' character..."));
    Model1.fillMemory('A', baseAddress + 6, 10);

    // Demonstrate copy operation
    Serial.println(F("Copying first 5 bytes to position 20..."));
    Model1.copyMemory(baseAddress, baseAddress + 20, 5);

    // Put the original contents of the test area back
    Serial.println(F("Restoring test area..."));
    Model1.writeMemory(baseAddress, originalArea, testAreaLength);
    free(originalArea);

    Serial.println();
}
