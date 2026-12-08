/*
 * Model 1 Comprehensive ROM Example
 *
 * ROM checksums, a content dump, a walk over ROM A, the ROM addresses and checksum stability.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Arduino.h>
#include <Model1.h>
#include <ROM.h>
#include <utils.h>
#include <SerialLogger.h>

// ROM class instance for reading TRS-80 system ROMs
ROM rom;

// Logger for detailed debugging information
SerialLogger logger;

// ROM analysis data structure
struct ROMAnalysis
{
    uint16_t checksum;
    bool isPresent;
    uint16_t startAddress;
    uint16_t endAddress;
    size_t size;
};

// Totals of a walk over a ROM, which countBlock() adds to
uint16_t walkBlocks = 0;
uint16_t walkBytes = 0;
uint32_t walkSum = 0;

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
    // cannot tell, the bus is taken after the 10 seconds anyway, and the
    // logger shows the library's warning.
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
    }

    // Initialize the Model 1 hardware interface with RAM refresh on Timer 2:
    // this sketch holds the TEST signal for as long as it runs
    Model1.begin(2);

    // Set up logging for detailed ROM operations
    Model1.setLogger(logger);
    rom.setLogger(logger);

    // Take control of the TRS-80 bus
    Model1.activateTestSignal();

    Serial.println(F("=== Comprehensive ROM Example ==="));
    Serial.println(F("Advanced ROM analysis and diagnostics"));
    Serial.println();
}

void loop()
{
    // Comprehensive system analysis
    demonstrateComprehensiveSystemAnalysis();
    delay(4000);

    // ROM content analysis
    demonstrateROMContentAnalysis();
    delay(4000);

    // ROM memory mapping
    demonstrateROMMemoryMapping();
    delay(4000);

    // ROM integrity verification
    demonstrateROMIntegrityCheck();
    delay(4000);

    // ROM comparison and differences
    demonstrateROMComparison();
    delay(6000);
}

void demonstrateComprehensiveSystemAnalysis()
{
    Serial.println(F("--- Comprehensive System Analysis ---"));

    // Detailed system identification
    const __FlashStringHelper *systemName = rom.identifyROM();

    Serial.print(F("System identification: "));
    if (systemName)
    {
        Serial.println(systemName);
    }
    else
    {
        Serial.println(F("Unknown/Custom"));
    }

    // Analyze each ROM slot in detail
    ROMAnalysis analysis[4]; // ROM A to D
    char hex[5]; // Four hex digits and the terminating zero

    for (int slot = 0; slot < 4; slot++)
    {
        analysis[slot].checksum = rom.getChecksum(slot);
        analysis[slot].startAddress = rom.getROMStartAddress(slot);
        analysis[slot].size = rom.getROMLength(slot); // 4KB for ROM A, B and C, 1KB for ROM D
        analysis[slot].endAddress = analysis[slot].startAddress + analysis[slot].size - 1;
        analysis[slot].isPresent = !romChecksumIsEmpty(analysis[slot].checksum, analysis[slot].size);

        Serial.print(F("ROM "));
        Serial.print((char)('A' + slot));
        Serial.print(F(": "));
        Serial.print(F("0x"));
        Serial.print(uint16ToHex(analysis[slot].startAddress, hex));
        Serial.print(F("-0x"));
        Serial.print(uint16ToHex(analysis[slot].endAddress, hex));
        Serial.print(F(" | Checksum: 0x"));
        Serial.print(uint16ToHex(analysis[slot].checksum, hex));
        Serial.print(F(" | Status: "));
        Serial.println(analysis[slot].isPresent ? F("Present") : F("Missing"));
    }

    // System summary
    int presentROMs = 0;
    for (int i = 0; i < 4; i++)
    {
        if (analysis[i].isPresent)
            presentROMs++;
    }

    Serial.print(F("Summary: "));
    Serial.print(presentROMs);
    Serial.println(F(" ROM(s) detected"));

    if (presentROMs >= 3)
    {
        Serial.println(F("System appears complete for operation"));
    }
    else if (presentROMs >= 1)
    {
        Serial.println(F("Partial system - may have limited functionality"));
    }
    else
    {
        Serial.println(F("No ROMs detected - system non-functional"));
    }
}

void demonstrateROMContentAnalysis()
{
    Serial.println(F("--- ROM Content Analysis ---"));

    // Analyze ROM A content in detail (most critical ROM)
    Serial.println(F("Analyzing ROM A content:"));

    // Print first 64 bytes of ROM A with the library's dump, 8 bytes to a
    // line with the address, the bytes in hex and the bytes as text. Style
    // and relative are given because bytesPerLine, 8, comes after them;
    // Serial with a start and a length already selects the form that prints
    // to Serial.
    Serial.println(F("First 64 bytes (hex dump):"));
    Model1.printMemoryContents(Serial, M1_ROM_START, 64, BOTH, false, 8);

    // Look for common ROM signatures
    Serial.println(F("Looking for ROM signatures:"));

    // Look for the jump or the DI instruction a Z80 ROM starts with
    uint8_t firstByte = Model1.readMemory(M1_ROM_START);
    if (firstByte == 0xC3 || firstByte == 0xF3)
    {
        Serial.println(F("ROM appears to start with valid Z80 instructions"));
    }
    else
    {
        Serial.println(F("ROM start does not match expected Z80 boot pattern"));
    }

    // Walk ROM A with a function of the sketch: printROMContents() reads it
    // in blocks of up to 64 bytes on the stack and hands each to countBlock(),
    // with no buffer allocated and no logger needed. The sum of the bytes,
    // cut to 16 bits, is the checksum that getChecksum() returns.
    walkBlocks = 0;
    walkBytes = 0;
    walkSum = 0;
    if (rom.printROMContents(0, countBlock))
    {
        char hex[5]; // Four hex digits and the terminating zero
        Serial.print(F("Walked ROM A in "));
        Serial.print(walkBlocks);
        Serial.print(F(" blocks: "));
        Serial.print(walkBytes);
        Serial.print(F(" bytes, sum 0x"));
        Serial.print(uint16ToHex((uint16_t)walkSum, hex));
        Serial.println((uint16_t)walkSum == rom.getChecksum(0) ? F(", as getChecksum() gives it") : F(", unlike getChecksum()"));
    }
}

// A ContentPrinter: printROMContents() calls it with each block of the ROM in
// turn, its length and where it starts in the ROM. The data is valid only
// during the call.
void countBlock(const uint8_t *data, uint16_t length, uint16_t offset)
{
    walkBlocks++;
    walkBytes = offset + length; // The blocks come in order: this one ends the walk so far
    for (uint16_t i = 0; i < length; i++)
    {
        walkSum += data[i];
    }
}

void demonstrateROMMemoryMapping()
{
    Serial.println(F("--- ROM Memory Mapping ---"));

    // Verify memory mapping by reading from different ROM areas
    Serial.println(F("Memory mapping verification:"));

    char hex[5]; // Up to four hex digits and the terminating zero
    for (int slot = 0; slot < 4; slot++) // ROM A to D
    {
        uint16_t testAddress = rom.getROMStartAddress(slot);
        uint8_t testByte = Model1.readMemory(testAddress);

        Serial.print(F("ROM "));
        Serial.print((char)('A' + slot));
        Serial.print(F(" @ 0x"));
        Serial.print(uint16ToHex(testAddress, hex));
        Serial.print(F(": 0x"));
        Serial.print(uint8ToHex(testByte, hex));
        Serial.println();
    }
}

void demonstrateROMIntegrityCheck()
{
    Serial.println(F("--- ROM Integrity Check ---"));

    // Perform multiple checksum calculations to verify consistency
    Serial.println(F("Multiple checksum verification:"));

    char hex[5]; // Four hex digits and the terminating zero
    for (int i = 0; i < 4; i++) // ROM A to D
    {
        Serial.print(F("ROM "));
        Serial.print((char)('A' + i));
        Serial.print(F(": "));

        uint16_t checksum1 = rom.getChecksum(i);
        delay(10); // Small delay between reads
        uint16_t checksum2 = rom.getChecksum(i);
        delay(10);
        uint16_t checksum3 = rom.getChecksum(i);

        if (checksum1 == checksum2 && checksum2 == checksum3)
        {
            Serial.print(F("STABLE (0x"));
            Serial.print(uint16ToHex(checksum1, hex));
            Serial.println(F(")"));
        }
        else
        {
            Serial.print(F("UNSTABLE - checksums vary: 0x"));
            Serial.print(uint16ToHex(checksum1, hex));
            Serial.print(F(", 0x"));
            Serial.print(uint16ToHex(checksum2, hex));
            Serial.print(F(", 0x"));
            Serial.println(uint16ToHex(checksum3, hex));
        }
    }
}

void demonstrateROMComparison()
{
    Serial.println(F("--- ROM Comparison Analysis ---"));

    // Compare ROM contents to identify patterns
    Serial.println(F("Analyzing ROM differences:"));

    uint16_t checksums[4]; // ROM A to D
    for (int i = 0; i < 4; i++)
    {
        checksums[i] = rom.getChecksum(i);
    }

    // Find identical ROMs
    for (int i = 0; i < 4; i++)
    {
        for (int j = i + 1; j < 4; j++)
        {
            if (checksums[i] == checksums[j] && !romChecksumIsEmpty(checksums[i], rom.getROMLength(i)))
            {
                Serial.print(F("ROM "));
                Serial.print((char)('A' + i));
                Serial.print(F(" and ROM "));
                Serial.print((char)('A' + j));
                Serial.println(F(" appear identical"));
            }
        }
    }

    // Display full ROM contents for ROM A (if present)
    if (!romChecksumIsEmpty(checksums[0], rom.getROMLength(0)))
    {
        Serial.println(F("Displaying ROM A contents:"));
        rom.printROMContents(0);
    }
    else
    {
        Serial.println(F("ROM A not present - skipping content display"));
    }
}
