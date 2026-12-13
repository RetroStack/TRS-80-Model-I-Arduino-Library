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
#include <utils.h>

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

// What to check when no ROM answered: ROM A reads the same byte at every
// address, as on a Model I that is off, a shield that is not seated or a dirty
// edge connector. identifyROM() warns of it through a logger, which this
// sketch does not attach.
void printNoROMAnswered()
{
    Serial.println(F("No ROM answered: is the Model I on, the shield seated and the edge connector clean? (docs/Troubleshooting.md)"));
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
    else if (romChecksumIsEmpty(rom.getChecksum(0), rom.getROMLength(0)))
    {
        printNoROMAnswered();
    }
    else
    {
        // A set that answers and is not in the library's table, or a bus line
        // that does not connect: the contacts first, then a report
        Serial.println(F("Unknown ROM combination"));
        Serial.print(F("Clean the edge connector and read again, then send the checksums below and library "));
        Serial.print(F(M1_VERSION_STRING));
        Serial.println(F(" in a hardware report on GitHub"));
    }

    Serial.println();
}

void demonstrateChecksumCalculation()
{
    Serial.println(F("--- ROM Checksums ---"));

    // Calculate and display checksums for each ROM slot
    char hex[5]; // Four hex digits and the terminating zero
    for (int romSlot = 0; romSlot < 4; romSlot++) // ROM A to D
    {
        uint16_t checksum = rom.getChecksum(romSlot);

        Serial.print(F("ROM "));
        Serial.print((char)('A' + romSlot));
        Serial.print(F(" checksum: 0x"));
        Serial.print(uint16ToHex(checksum, hex));
        Serial.println();
    }

    Serial.println();
}

void demonstrateROMVerification()
{
    Serial.println(F("--- ROM Verification ---"));

    // Check if ROMs are present and accessible
    bool hasValidROMs = false;

    for (int romSlot = 0; romSlot < 4; romSlot++) // ROM A to D
    {
        uint16_t checksum = rom.getChecksum(romSlot);

        if (!romChecksumIsEmpty(checksum, rom.getROMLength(romSlot)))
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
        printNoROMAnswered();
    }

    Serial.println();
}
