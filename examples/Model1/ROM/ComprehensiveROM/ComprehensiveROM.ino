#include <Arduino.h>
#include <Model1.h>
#include <ROM.h>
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
    bool isValid;
    uint16_t startAddress;
    uint16_t endAddress;
    size_t size;
};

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
    ROMAnalysis analysis[4];

    for (int slot = 0; slot < 4; slot++)
    {
        analysis[slot].checksum = rom.getChecksum(slot);
        analysis[slot].startAddress = rom.getROMStartAddress(slot);
        analysis[slot].size = rom.getROMLength(slot); // 4KB for ROM A, B and C, 1KB for ROM D
        analysis[slot].endAddress = analysis[slot].startAddress + analysis[slot].size - 1;
        analysis[slot].isPresent = !isEmptySlot(slot, analysis[slot].checksum);
        analysis[slot].isValid = analysis[slot].isPresent; // Basic validity check

        Serial.print(F("ROM "));
        Serial.print((char)('A' + slot));
        Serial.print(F(": "));
        Serial.print(F("0x"));
        Serial.print(analysis[slot].startAddress, HEX);
        Serial.print(F("-0x"));
        Serial.print(analysis[slot].endAddress, HEX);
        Serial.print(F(" | Checksum: 0x"));
        if (analysis[slot].checksum < 0x1000)
            Serial.print('0');
        if (analysis[slot].checksum < 0x100)
            Serial.print('0');
        if (analysis[slot].checksum < 0x10)
            Serial.print('0');
        Serial.print(analysis[slot].checksum, HEX);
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

    // Print first 64 bytes of ROM A as hex dump
    Serial.println(F("First 64 bytes (hex dump):"));
    Serial.println(F("Addr  | 00 01 02 03 04 05 06 07 | ASCII"));
    Serial.println(F("------|-------------------------|--------"));

    for (int row = 0; row < 8; row++)
    {
        uint16_t address = 0x0000 + (row * 8);
        Serial.print(F("0x"));
        if (address < 0x1000)
            Serial.print('0');
        if (address < 0x100)
            Serial.print('0');
        if (address < 0x10)
            Serial.print('0');
        Serial.print(address, HEX);
        Serial.print(F(" | "));

        // Print hex bytes
        for (int col = 0; col < 8; col++)
        {
            uint8_t byte = Model1.readMemory(address + col);
            if (byte < 0x10)
                Serial.print('0');
            Serial.print(byte, HEX);
            Serial.print(' ');
        }

        Serial.print(F("| "));

        // Print ASCII representation
        for (int col = 0; col < 8; col++)
        {
            uint8_t byte = Model1.readMemory(address + col);
            if (byte >= 32 && byte <= 126)
                Serial.print((char)byte);
            else
                Serial.print('.');
        }

        Serial.println();
    }

    // Look for common ROM signatures
    Serial.println(F("Looking for ROM signatures:"));

    // Check for copyright strings or version info
    uint8_t firstBytes[16];
    for (int i = 0; i < 16; i++)
    {
        firstBytes[i] = Model1.readMemory(0x0000 + i);
    }

    // Look for jump instructions or reset vectors
    if (firstBytes[0] == 0xC3 || firstBytes[0] == 0xF3)
    {
        Serial.println(F("ROM appears to start with valid Z80 instructions"));
    }
    else
    {
        Serial.println(F("ROM start does not match expected Z80 boot pattern"));
    }
}

void demonstrateROMMemoryMapping()
{
    Serial.println(F("--- ROM Memory Mapping ---"));

    // Verify memory mapping by reading from different ROM areas
    Serial.println(F("Memory mapping verification:"));

    for (int slot = 0; slot < 4; slot++)
    {
        uint16_t testAddress = rom.getROMStartAddress(slot);
        uint8_t testByte = Model1.readMemory(testAddress);

        Serial.print(F("ROM "));
        Serial.print((char)('A' + slot));
        Serial.print(F(" @ 0x"));
        Serial.print(testAddress, HEX);
        Serial.print(F(": 0x"));
        if (testByte < 0x10)
            Serial.print('0');
        Serial.println(testByte, HEX);
    }
}

void demonstrateROMIntegrityCheck()
{
    Serial.println(F("--- ROM Integrity Check ---"));

    // Perform multiple checksum calculations to verify consistency
    Serial.println(F("Multiple checksum verification:"));

    for (int i = 0; i < 4; i++)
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
            if (checksum1 < 0x1000)
                Serial.print('0');
            if (checksum1 < 0x100)
                Serial.print('0');
            if (checksum1 < 0x10)
                Serial.print('0');
            Serial.print(checksum1, HEX);
            Serial.println(F(")"));
        }
        else
        {
            Serial.print(F("UNSTABLE - checksums vary: 0x"));
            Serial.print(checksum1, HEX);
            Serial.print(F(", 0x"));
            Serial.print(checksum2, HEX);
            Serial.print(F(", 0x"));
            Serial.println(checksum3, HEX);
        }
    }
}

void demonstrateROMComparison()
{
    Serial.println(F("--- ROM Comparison Analysis ---"));

    // Compare ROM contents to identify patterns
    Serial.println(F("Analyzing ROM differences:"));

    uint16_t checksums[4];
    for (int i = 0; i < 4; i++)
    {
        checksums[i] = rom.getChecksum(i);
    }

    // Find identical ROMs
    for (int i = 0; i < 4; i++)
    {
        for (int j = i + 1; j < 4; j++)
        {
            if (checksums[i] == checksums[j] && !isEmptySlot(i, checksums[i]))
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
    if (!isEmptySlot(0, checksums[0]))
    {
        Serial.println(F("Displaying ROM A contents:"));
        rom.printROMContents(0);
    }
    else
    {
        Serial.println(F("ROM A not present - skipping content display"));
    }
}

// A slot without a ROM reads the same byte at every address: 0xFF where the
// data bus floats, 0x00 where it is pulled low. Its checksum is then the
// length of the slot times that byte, cut to 16 bits like every checksum.
bool isEmptySlot(uint8_t romSlot, uint16_t checksum)
{
    uint32_t allOnes = ((uint32_t)rom.getROMLength(romSlot) * 0xFF) & 0xFFFF;
    return checksum == 0x0000 || checksum == allOnes;
}
