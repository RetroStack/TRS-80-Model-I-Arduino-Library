/*
 * Model 1 Simple ROM Example
 *
 * ROM identification and checksums.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Arduino.h>
#include <Model1.h>
#include <ROM.h>

// ROM class instance for reading TRS-80 system ROMs
ROM rom;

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

    Serial.println(F("=== Simple ROM Example ==="));
    Serial.println(F("Reading TRS-80 Model I system ROMs"));
    Serial.println();
}

void loop()
{
    // Basic ROM identification
    demonstrateSystemIdentification();
    delay(3000);

    // Basic checksum calculation
    demonstrateChecksumCalculation();
    delay(3000);

    // Basic ROM verification
    demonstrateROMVerification();
    delay(5000);
}

void demonstrateSystemIdentification()
{
    Serial.println(F("--- System Identification ---"));

    // Identify the system ROM combination
    const __FlashStringHelper *systemName = rom.identifyROM();

    if (systemName)
    {
        Serial.print(F("Detected system: "));
        Serial.println(systemName);
    }
    else
    {
        Serial.println(F("Unknown ROM combination"));
        Serial.println(F("This may be a modified or custom system"));
    }

    Serial.println();
}

void demonstrateChecksumCalculation()
{
    Serial.println(F("--- ROM Checksums ---"));

    // Calculate and display checksums for each ROM slot
    for (int romSlot = 0; romSlot < 4; romSlot++)
    {
        uint16_t checksum = rom.getChecksum(romSlot);

        Serial.print(F("ROM "));
        Serial.print((char)('A' + romSlot));
        Serial.print(F(" checksum: 0x"));
        printHex4(checksum);
        Serial.println();
    }

    Serial.println();
}

void demonstrateROMVerification()
{
    Serial.println(F("--- ROM Verification ---"));

    // Check if ROMs are present and accessible
    bool hasValidROMs = false;

    for (int romSlot = 0; romSlot < 4; romSlot++)
    {
        uint16_t checksum = rom.getChecksum(romSlot);

        if (!isEmptySlot(romSlot, checksum))
        {
            hasValidROMs = true;
            Serial.print(F("ROM "));
            Serial.print((char)('A' + romSlot));
            Serial.println(F(" appears valid"));
        }
        else
        {
            Serial.print(F("ROM "));
            Serial.print((char)('A' + romSlot));
            Serial.println(F(" appears empty or faulty"));
        }
    }

    if (hasValidROMs)
    {
        Serial.println(F("System has valid ROMs - ready for operation"));
    }
    else
    {
        Serial.println(F("Warning: No valid ROMs detected"));
    }

    Serial.println();
}

// A slot without a ROM reads the same byte at every address: 0xFF where the
// data bus floats, 0x00 where it is pulled low. Its checksum is then the
// length of the slot times that byte, cut to 16 bits like every checksum.
bool isEmptySlot(uint8_t romSlot, uint16_t checksum)
{
    uint32_t allOnes = ((uint32_t)rom.getROMLength(romSlot) * 0xFF) & 0xFFFF;
    return checksum == 0x0000 || checksum == allOnes;
}

// Print a 16-bit value as four hex digits
void printHex4(uint16_t value)
{
    if (value < 0x1000)
        Serial.print('0');
    if (value < 0x100)
        Serial.print('0');
    if (value < 0x10)
        Serial.print('0');
    Serial.print(value, HEX);
}
