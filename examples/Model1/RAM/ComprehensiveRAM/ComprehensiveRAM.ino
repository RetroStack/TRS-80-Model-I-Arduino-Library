/*
 * Model 1 Comprehensive RAM Example
 *
 * Pattern tests, region dumps, access timings and a stability test of the RAM.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Arduino.h>
#include <Model1.h>
#include <SerialLogger.h>

// Logger for detailed memory operation debugging
SerialLogger logger;

// Memory test result structures
struct TestResult
{
    uint32_t totalErrors;
    uint32_t bitErrors[8]; // Track errors per bit position
};

struct MemoryRegion
{
    uint16_t start;
    uint16_t length;
    const __FlashStringHelper *name; // Held in flash
};

// Define memory regions for testing
const char videoRegionName[] PROGMEM = "Video RAM";
const char ramStartRegionName[] PROGMEM = "RAM @4000";
const char ram7000RegionName[] PROGMEM = "RAM @7000";
MemoryRegion memoryRegions[] = {
    {M1_VIDEO_START, M1_VIDEO_COLS * M1_VIDEO_ROWS, (const __FlashStringHelper *)videoRegionName}, // Video memory
    {M1_RAM_START, 12288, (const __FlashStringHelper *)ramStartRegionName},                        // First 12 KB of RAM, system part included
    {0x7000, 4096, (const __FlashStringHelper *)ram7000RegionName}                                 // Last 4 KB of a 16 KB machine's RAM
};

const int memoryRegionCount = sizeof(memoryRegions) / sizeof(memoryRegions[0]);

// The tests below write to video memory and to the Model 1's RAM from 0x4000,
// where the Model 1 keeps data of its own. While the TEST signal is active its
// CPU is held off the bus and does not see that. Each test keeps a copy of the
// range it overwrites and writes it back before it releases the bus, so the
// RAM is as it was. That does not make taking the bus safe for a running
// Model 1: without the TEST modification (docs/TESTMod.md) it can catch the
// CPU in the middle of an access and crash or reset the machine, and this
// sketch takes the bus five times in each pass of loop().

// Critical DRAM refresh interrupt
ISR(TIMER2_COMPA_vect)
{
    Model1.nextUpdate();
}

void setup()
{
    // Initialize serial communication at high speed for detailed output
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

    // Initialize Model 1 with DRAM refresh on Timer 2
    Model1.begin(2);
    Model1.setLogger(logger);

    Serial.println(F("=== Comprehensive RAM Example ==="));
    Serial.println(F("Advanced memory testing and analysis"));
    Serial.println();

    // System initialization delay
    delay(2000);
}

void loop()
{
    // Comprehensive memory analysis
    demonstrateMemoryMapping();
    delay(3000);

    // Advanced memory testing
    demonstrateAdvancedMemoryTests();
    delay(4000);

    // Memory region analysis
    demonstrateMemoryRegionAnalysis();
    delay(4000);

    // Performance and timing tests
    demonstrateMemoryPerformance();
    delay(4000);

    // Long-term stability test
    demonstrateLongTermStabilityTest();
    delay(6000);
}

void demonstrateMemoryMapping()
{
    Serial.println(F("--- TRS-80 Model I Memory Map Analysis ---"));

    Model1.activateTestSignal();

    Serial.println(F("Memory Region Analysis:"));
    Serial.println(F("Address Range | Size    | Type       | Status"));
    Serial.println(F("--------------|---------|------------|--------"));

    // Analyze each defined memory region
    char hex[5]; // Four hex digits and the terminating zero
    for (int i = 0; i < memoryRegionCount; i++)
    {
        MemoryRegion &region = memoryRegions[i];

        Serial.print(F("0x"));
        Serial.print(uint16ToHex(region.start, hex));
        Serial.print(F("-0x"));
        Serial.print(uint16ToHex(region.start + region.length - 1, hex));
        Serial.print(F(" | "));
        if (region.length < 10000)
            Serial.print(' ');
        Serial.print(region.length);
        Serial.print(F(" B | "));
        Serial.print(region.name);
        for (size_t pad = strlen_P((PGM_P)region.name); pad < 10; pad++)
            Serial.print(' ');

        // Test if region is accessible
        uint8_t originalValue = Model1.readMemory(region.start);
        Model1.writeMemory(region.start, 0x55);
        uint8_t testRead = Model1.readMemory(region.start);
        Model1.writeMemory(region.start, originalValue); // Restore

        if (testRead == 0x55)
        {
            Serial.println(F(" | R/W"));
        }
        else
        {
            Serial.println(F(" | ERROR"));
        }
    }

    // Test ROM regions (should be read-only)
    Serial.println(F("ROM Regions (Read-Only):"));
    Serial.println(F("0x0000-0x2FFF |   12 KB | System ROM | R/O"));

    Model1.deactivateTestSignal();
}

void demonstrateAdvancedMemoryTests()
{
    Serial.println(F("--- Advanced Memory Tests ---"));

    Model1.activateTestSignal();

    // Test different patterns
    uint8_t testPatterns[] = {0x00, 0xFF, 0x55, 0xAA, 0x33, 0xCC, 0x0F, 0xF0};
    const __FlashStringHelper *patternNames[] = {F("All 0s"), F("All 1s"), F("0101"), F("1010"),
                                                 F("0011"), F("1100"), F("0000/1111"), F("1111/0000")};

    uint16_t testAddr = M1_RAM_START;
    uint16_t testSize = 1024;

    uint8_t *savedContents = saveMemory(testAddr, testSize);
    if (!savedContents)
    {
        Model1.deactivateTestSignal();
        return;
    }

    Serial.println(F("Testing memory patterns:"));

    char hex[3]; // Two hex digits and the terminating zero
    for (int p = 0; p < (int)sizeof(testPatterns); p++)
    {
        Serial.print(F("Pattern "));
        Serial.print(patternNames[p]);
        Serial.print(F(" (0x"));
        Serial.print(uint8ToHex(testPatterns[p], hex));
        Serial.print(F("): "));

        printPassFail(fillAndVerify(testAddr, testSize, testPatterns[p]));
    }

    // Walking bit test
    Serial.println(F("Walking bit test:"));
    performWalkingBitTest(testAddr, 64); // Test 64 bytes

    restoreMemory(testAddr, savedContents, testSize);

    Model1.deactivateTestSignal();
}

void demonstrateMemoryRegionAnalysis()
{
    Serial.println(F("--- Memory Region Analysis ---"));

    Model1.activateTestSignal();

    for (int r = 0; r < memoryRegionCount; r++)
    {
        MemoryRegion &region = memoryRegions[r];

        Serial.print(F("Analyzing "));
        Serial.print(region.name);
        Serial.println(F(":"));

        // Sample memory content: the library's dump, 8 bytes to a line with
        // the address, the bytes in hex and the bytes as text. Style and
        // relative are given because bytesPerLine, 8, comes after them;
        // Serial with a start and a length already selects the form that
        // prints to Serial.
        Serial.println(F("Memory sample (first 32 bytes):"));
        Model1.printMemoryContents(Serial, region.start, 32, BOTH, false, 8);

        // Quick integrity test. The copy of the bytes it overwrites is an
        // array on the stack: readMemory() with a buffer of the caller fills
        // it, and nothing is allocated or freed.
        uint16_t quickLength = min(region.length, (uint16_t)256);
        uint8_t savedContents[256];
        if (!Model1.readMemory(region.start, savedContents, quickLength))
        {
            Serial.println(F("Could not keep a copy of the range - test skipped"));
            continue;
        }
        TestResult result = performQuickTest(region.start, quickLength);
        Model1.writeMemory(region.start, savedContents, quickLength);

        Serial.print(F("Quick test (256 bytes): "));
        if (result.totalErrors == 0)
        {
            Serial.println(F("PASS"));
        }
        else
        {
            Serial.print(result.totalErrors);
            Serial.println(F(" errors"));
            Serial.print(F("Errors per data bit (D0 to D7):"));
            for (int bit = 0; bit < 8; bit++)
            {
                Serial.print(' ');
                Serial.print(result.bitErrors[bit]);
            }
            Serial.println();
        }
    }

    Model1.deactivateTestSignal();
}

void demonstrateMemoryPerformance()
{
    Serial.println(F("--- Memory Performance Analysis ---"));

    Model1.activateTestSignal();

    uint16_t testAddr = M1_RAM_START;
    uint16_t testSize = 1024;

    uint8_t *savedContents = saveMemory(testAddr, testSize);
    if (!savedContents)
    {
        Model1.deactivateTestSignal();
        return;
    }

    // Write performance test
    unsigned long startTime = micros();
    for (uint16_t i = 0; i < testSize; i++)
    {
        Model1.writeMemory(testAddr + i, (uint8_t)(i & 0xFF));
    }
    unsigned long writeTime = micros() - startTime;

    // Read performance test
    startTime = micros();
    for (uint16_t i = 0; i < testSize; i++)
    {
        volatile uint8_t dummy = Model1.readMemory(testAddr + i);
        (void)dummy; // Suppress unused variable warning
    }
    unsigned long readTime = micros() - startTime;

    Serial.print(F("Write performance: "));
    Serial.print((float)writeTime / testSize, 2);
    Serial.println(F(" us/byte"));

    Serial.print(F("Read performance: "));
    Serial.print((float)readTime / testSize, 2);
    Serial.println(F(" us/byte"));

    Serial.print(F("Total bandwidth: "));
    Serial.print((float)(testSize * 2) / (writeTime + readTime) * 1000000, 0);
    Serial.println(F(" bytes/second"));

    restoreMemory(testAddr, savedContents, testSize);

    Model1.deactivateTestSignal();
}

void demonstrateLongTermStabilityTest()
{
    Serial.println(F("--- Long-Term Stability Test ---"));

    Model1.activateTestSignal();

    uint16_t testAddr = M1_RAM_START;
    uint16_t testSize = 512;

    uint8_t *savedContents = saveMemory(testAddr, testSize);
    if (!savedContents)
    {
        Model1.deactivateTestSignal();
        return;
    }

    Serial.println(F("Writing test pattern and monitoring for 30 seconds..."));

    // Write initial pattern
    for (uint16_t i = 0; i < testSize; i++)
    {
        uint8_t pattern = (uint8_t)((i * 7) & 0xFF); // Pseudo-random pattern
        Model1.writeMemory(testAddr + i, pattern);
    }

    // Monitor for 30 seconds
    for (int second = 1; second <= 30; second++)
    {
        delay(1000);

        // Verify pattern integrity
        uint16_t errors = 0;
        for (uint16_t i = 0; i < testSize; i++)
        {
            uint8_t expected = (uint8_t)((i * 7) & 0xFF);
            uint8_t actual = Model1.readMemory(testAddr + i);
            if (actual != expected)
            {
                errors++;
            }
        }

        if (second % 5 == 0 || errors > 0) // Report every 5 seconds or on error
        {
            Serial.print(F("Time: "));
            Serial.print(second);
            Serial.print(F(" s, Errors: "));
            Serial.println(errors);
        }

        if (errors > 0)
        {
            Serial.println(F("Data corruption detected - refresh may be failing"));
            break;
        }
    }

    Serial.println(F("Stability test complete"));

    restoreMemory(testAddr, savedContents, testSize);

    Model1.deactivateTestSignal();
}

// Keep a copy of a range of the Model 1's memory before a test overwrites it.
// The copy is a buffer the library allocates. Without one (nullptr) the test
// must not run.
uint8_t *saveMemory(uint16_t address, uint16_t length)
{
    uint8_t *saved = Model1.readMemory(address, length);
    if (!saved)
    {
        Serial.println(F("Could not keep a copy of the range - test skipped"));
    }
    return saved;
}

// Write a copy made by saveMemory() back and release it
void restoreMemory(uint16_t address, uint8_t *saved, uint16_t length)
{
    Model1.writeMemory(address, saved, length);
    free(saved);
}

// Helper function for walking bit test
void performWalkingBitTest(uint16_t address, uint16_t length)
{
    char hex[3]; // Two hex digits and the terminating zero
    for (int bit = 0; bit < 8; bit++)
    {
        uint8_t pattern = (1 << bit);
        Serial.print(F("Walking bit "));
        Serial.print(bit);
        Serial.print(F(" (0x"));
        Serial.print(uint8ToHex(pattern, hex));
        Serial.print(F("): "));

        printPassFail(fillAndVerify(address, length, pattern));
    }
}

// Fill a range with one byte and count the addresses that do not read it back
uint16_t fillAndVerify(uint16_t address, uint16_t length, uint8_t pattern)
{
    for (uint16_t i = 0; i < length; i++)
    {
        Model1.writeMemory(address + i, pattern);
    }

    uint16_t errors = 0;
    for (uint16_t i = 0; i < length; i++)
    {
        uint8_t readValue = Model1.readMemory(address + i);
        if (readValue != pattern)
        {
            errors++;
        }
    }
    return errors;
}

// Print the outcome of a fill-and-verify pass
void printPassFail(uint16_t errors)
{
    if (errors == 0)
    {
        Serial.println(F("PASS"));
    }
    else
    {
        Serial.print(F("FAIL - "));
        Serial.print(errors);
        Serial.println(F(" errors"));
    }
}

// Helper function for quick memory test
TestResult performQuickTest(uint16_t address, uint16_t length)
{
    TestResult result = {};

    // Simple alternating pattern test
    for (uint16_t i = 0; i < length; i++)
    {
        uint8_t pattern = (i & 1) ? 0xAA : 0x55;
        Model1.writeMemory(address + i, pattern);
    }

    for (uint16_t i = 0; i < length; i++)
    {
        uint8_t expected = (i & 1) ? 0xAA : 0x55;
        uint8_t actual = Model1.readMemory(address + i);

        if (actual != expected)
        {
            result.totalErrors++;
            uint8_t diff = actual ^ expected;
            for (int bit = 0; bit < 8; bit++)
            {
                if (diff & (1 << bit))
                {
                    result.bitErrors[bit]++;
                }
            }
        }
    }

    return result;
}
