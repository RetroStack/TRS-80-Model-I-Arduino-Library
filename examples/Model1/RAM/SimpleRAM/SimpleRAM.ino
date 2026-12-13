/*
 * Model 1 Simple RAM Example
 *
 * RAM reads and writes, refresh while the TEST signal is active, a small memory test.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Arduino.h>
#include <Model1.h>

// The tests below write to the start of the Model 1's RAM at 0x4000, where the
// Model 1 keeps data of its own. While the TEST signal is active its CPU is
// held off the bus and does not see that. Each test keeps what it overwrites
// and puts it back before it releases the bus, so the RAM is as it was. That
// does not make taking the bus safe for a running Model 1: without the TEST
// modification (docs/TESTMod.md) it can catch the CPU in the middle of an
// access and crash or reset the machine, and this sketch takes the bus three
// times in each pass of loop().

// Timer interrupt for DRAM refresh
ISR(TIMER2_COMPA_vect)
{
    // Critical: Refresh DRAM to prevent data loss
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

    // Initialize Model 1 with DRAM refresh on Timer 2
    // This is essential for maintaining RAM contents
    Model1.begin(2);

    Serial.println(F("=== Simple RAM Example ==="));
    Serial.println(F("Basic RAM operations and refresh demonstration"));
    Serial.println();

    // Give the system time to stabilize
    delay(2000);
}

void loop()
{
    // Basic memory operations
    demonstrateBasicMemoryOperations();
    delay(3000);

    // DRAM refresh demonstration
    demonstrateDRAMRefresh();
    delay(3000);

    // Simple memory test
    demonstrateSimpleMemoryTest();
    delay(3000);
}

// Takes the bus, or says that it was refused: without a logger nothing says
// why, and every read would return 0. The caller skips its step then.
bool takeBus()
{
    if (Model1.activateTestSignal())
    {
        return true;
    }
    Serial.println(F("The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)"));
    Serial.println();
    return false;
}

void demonstrateBasicMemoryOperations()
{
    Serial.println(F("--- Basic Memory Operations ---"));

    // Take control of the bus
    Serial.println(F("Activating TEST signal..."));
    if (!takeBus())
    {
        return;
    }

    // Basic read/write operations
    uint16_t testAddress = M1_RAM_START; // Start of RAM
    uint8_t testValue = 0xAA;            // Test pattern

    // Keep the byte the Model 1 has at this address
    uint8_t originalValue = Model1.readMemory(testAddress);

    // uint8ToHex() and uint16ToHex() write a value as two or four hex
    // digits, padded with zeros
    char hex[5]; // Up to four hex digits and the terminating zero
    Serial.print(F("Writing 0x"));
    Serial.print(uint8ToHex(testValue, hex));
    Serial.print(F(" to address 0x"));
    Serial.println(uint16ToHex(testAddress, hex));

    // Write test value
    Model1.writeMemory(testAddress, testValue);

    // Read back the value
    uint8_t readValue = Model1.readMemory(testAddress);

    Serial.print(F("Read back: 0x"));
    Serial.println(uint8ToHex(readValue, hex));

    if (readValue == testValue)
    {
        Serial.println(F("Basic memory operation: SUCCESS"));
    }
    else
    {
        Serial.println(F("Basic memory operation: FAILED"));
    }

    // Put the Model 1's own byte back
    Model1.writeMemory(testAddress, originalValue);

    // Release control of the bus
    Serial.println(F("Deactivating TEST signal..."));
    Model1.deactivateTestSignal();

    Serial.println();
}

void demonstrateDRAMRefresh()
{
    Serial.println(F("--- DRAM Refresh Demonstration ---"));

    Serial.println(F("DRAM requires periodic refresh to retain data"));
    Serial.println(F("Timer 2 interrupt handles automatic refresh"));
    Serial.println();

    // Take control with refresh active
    if (!takeBus())
    {
        return;
    }

    // Write test pattern
    uint16_t startAddr = M1_RAM_START;
    uint8_t testPattern[] = {0x55, 0xAA, 0xFF, 0x00, 0x33, 0xCC};
    uint8_t originalValues[sizeof(testPattern)];

    Serial.println(F("Writing test pattern..."));
    for (int i = 0; i < (int)sizeof(testPattern); i++)
    {
        // Keep the byte the Model 1 has at this address
        originalValues[i] = Model1.readMemory(startAddr + i);

        Model1.writeMemory(startAddr + i, testPattern[i]);
    }

    // Wait while refresh continues in background
    Serial.println(F("Waiting 5 seconds (refresh active)..."));
    delay(5000);

    // Verify data integrity
    Serial.println(F("Verifying data integrity:"));
    bool dataIntact = true;

    for (int i = 0; i < (int)sizeof(testPattern); i++)
    {
        uint8_t readValue = Model1.readMemory(startAddr + i);
        char hex[5]; // Up to four hex digits and the terminating zero
        Serial.print(F("Address 0x"));
        Serial.print(uint16ToHex(startAddr + i, hex));
        Serial.print(F(": Expected 0x"));
        Serial.print(uint8ToHex(testPattern[i], hex));
        Serial.print(F(", Read 0x"));
        Serial.print(uint8ToHex(readValue, hex));

        if (readValue == testPattern[i])
        {
            Serial.println(F(" - OK"));
        }
        else
        {
            Serial.println(F(" - FAILED"));
            dataIntact = false;
        }
    }

    if (dataIntact)
    {
        Serial.println(F("Pattern kept for 5 seconds with refresh on"));
    }
    else
    {
        Serial.println(F("Pattern lost within 5 seconds: refresh may not be working"));
    }

    // Put the Model 1's own bytes back
    Model1.writeMemory(startAddr, originalValues, sizeof(originalValues));

    Model1.deactivateTestSignal();
    Serial.println();
}

void demonstrateSimpleMemoryTest()
{
    Serial.println(F("--- Simple Memory Test ---"));

    if (!takeBus())
    {
        return;
    }

    // Test a small range of RAM
    uint16_t testStart = M1_RAM_START;
    uint16_t testLength = 256; // Test 256 bytes

    Serial.print(F("Testing "));
    Serial.print(testLength);
    Serial.print(F(" bytes starting at 0x"));
    char hex[5]; // Up to four hex digits and the terminating zero
    Serial.println(uint16ToHex(testStart, hex));

    // Keep a copy of what the Model 1 has in this range. The copy is a buffer
    // the library allocates; there is none when memory is short.
    uint8_t *originalContents = Model1.readMemory(testStart, testLength);
    if (!originalContents)
    {
        Serial.println(F("Could not keep a copy of the range - test skipped"));
        Model1.deactivateTestSignal();
        Serial.println();
        return;
    }

    // Write test pattern
    Serial.println(F("Writing test pattern..."));
    for (uint16_t i = 0; i < testLength; i++)
    {
        uint8_t pattern = (uint8_t)(i & 0xFF); // Use address low byte as pattern
        Model1.writeMemory(testStart + i, pattern);
    }

    // Verify test pattern
    Serial.println(F("Verifying test pattern..."));
    uint16_t errors = 0;

    for (uint16_t i = 0; i < testLength; i++)
    {
        uint8_t expected = (uint8_t)(i & 0xFF);
        uint8_t actual = Model1.readMemory(testStart + i);

        if (actual != expected)
        {
            errors++;
            if (errors <= 10) // Only show first 10 errors
            {
                Serial.print(F("Error at 0x"));
                Serial.print(uint16ToHex(testStart + i, hex));
                Serial.print(F(": expected 0x"));
                Serial.print(uint8ToHex(expected, hex));
                Serial.print(F(", got 0x"));
                Serial.println(uint8ToHex(actual, hex));
            }
        }
    }

    Serial.print(F("Test complete: "));
    Serial.print(errors);
    Serial.print(F(" errors out of "));
    Serial.print(testLength);
    Serial.println(F(" bytes"));

    if (errors == 0)
    {
        Serial.println(F("Memory test: PASSED"));
    }
    else
    {
        Serial.print(F("Memory test: FAILED ("));
        Serial.print((float)errors / testLength * 100, 1);
        Serial.println(F("% error rate)"));
    }

    // Put the Model 1's own contents back
    Model1.writeMemory(testStart, originalContents, testLength);
    free(originalContents);

    Model1.deactivateTestSignal();
    Serial.println();
}
