/*
 * Model 1 Comprehensive Model1 Example
 *
 * Memory regions, interrupt requests, bus control, line states and access timings.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Arduino.h>
#include <new>
#include <Model1.h>
#include <Model1LowLevel.h>
#include <SerialLogger.h>

// Logger for detailed hardware operation debugging
SerialLogger logger;

// How often triggerInterrupt() reads INT_ACK* before it gives up. Its timeout
// counts polls, not time; docs/Model1.md has how long one poll takes. This is
// ten times the default of the library: the CPU acknowledges only between two
// instructions and only while it has interrupts enabled, and the longer wait
// costs this sketch nothing.
const uint16_t INTERRUPT_TIMEOUT_POLLS = 10000;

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
    // this sketch holds the TEST signal for most of the time it runs. The
    // timings it prints include the share of the refresh interrupt.
    Model1.begin(2);

    // Set up detailed logging
    Model1.setLogger(logger);

    // Take control of the TRS-80 bus
    Model1.activateTestSignal();

    Serial.println(F("=== Comprehensive Model1 Example ==="));
    Serial.println(F("Advanced hardware interface operations and diagnostics"));
    Serial.println();
}

void loop()
{
    // Advanced memory operations
    demonstrateAdvancedMemoryOperations();
    delay(4000);

    // Interrupt and timing operations
    demonstrateInterruptOperations();
    delay(4000);

    // Advanced bus control and timing
    demonstrateAdvancedBusControl();
    delay(4000);

    // System diagnostics and analysis
    demonstrateSystemDiagnostics();
    delay(4000);

    // Performance and timing analysis
    demonstratePerformanceAnalysis();
    delay(6000);
}

void demonstrateAdvancedMemoryOperations()
{
    Serial.println(F("--- Advanced Memory Operations ---"));

    // Memory region analysis
    Serial.println(F("TRS-80 Model I Memory Map Analysis:"));
    Serial.println(F("0x0000-0x2FFF: ROM (12 KB) - System BASIC"));
    Serial.println(F("0x3C00-0x3FFF: Video RAM (1 KB)"));
    Serial.println(F("0x4000-0x7FFF: RAM of a 16 KB machine"));
    Serial.println();

    // Test different memory regions
    uint16_t testAddresses[] = {M1_ROM_START, M1_VIDEO_START, M1_RAM_START, 0x7000};
    const __FlashStringHelper *regionNames[] = {F("ROM"), F("Video RAM"), F("RAM start"), F("RAM 16K top")};

    // uint16ToHex() and uint8ToHex() write a value as four or two hex
    // digits, padded with zeros
    char hex[5]; // Up to four hex digits and the terminating zero
    for (int i = 0; i < (int)(sizeof(testAddresses) / sizeof(testAddresses[0])); i++)
    {
        Serial.print(F("Testing "));
        Serial.print(regionNames[i]);
        Serial.print(F(" at 0x"));
        Serial.print(uint16ToHex(testAddresses[i], hex));
        Serial.print(F(": "));

        if (i == 0) // ROM region - read-only
        {
            uint8_t romValue = Model1.readMemory(testAddresses[i]);
            Serial.print(F("Read 0x"));
            Serial.print(uint8ToHex(romValue, hex));
            Serial.println(F(" (ROM - read only)"));
        }
        else if (probeWritable(testAddresses[i], 0x55)) // RAM regions - read/write
        {
            Serial.println(F("R/W accessible"));
        }
        else
        {
            Serial.println(F("Access failed"));
        }
    }

    // Advanced block operations with timing
    Serial.println(F("Advanced block operations:"));

    uint16_t blockAddr = M1_RAM_START;
    uint16_t blockSize = 1024;

    // The block is the start of the Model 1's RAM, where the Model 1 keeps
    // data of its own. Keep a copy of it, to be written back after the test.
    // readMemory() with a length returns a buffer it allocates, or nullptr
    // when it cannot: check it before use.
    uint8_t *originalBlock = Model1.readMemory(blockAddr, blockSize);
    if (!originalBlock)
    {
        Serial.println(F("Could not keep a copy of the block - block test skipped"));
        return;
    }

    // Create test pattern
    uint8_t *testPattern = new (std::nothrow) uint8_t[blockSize];
    if (!testPattern)
    {
        Serial.println(F("Not enough memory for the test pattern - block test skipped"));
        free(originalBlock);
        return;
    }
    for (uint16_t i = 0; i < blockSize; i++)
    {
        testPattern[i] = (uint8_t)((i * 13) & 0xFF); // Pseudo-random pattern
    }

    // Timed large block write: the write alone, the pattern is ready
    unsigned long startTime = micros();
    Model1.writeMemory(blockAddr, testPattern, blockSize);
    unsigned long writeTime = micros() - startTime;

    // Timed large block read. readMemory() allocates the buffer it returns,
    // so the time includes that.
    startTime = micros();
    uint8_t *readBack = Model1.readMemory(blockAddr, blockSize);
    unsigned long readTime = micros() - startTime;

    // Put the Model 1's own contents back
    Model1.writeMemory(blockAddr, originalBlock, blockSize);
    free(originalBlock);

    if (!readBack)
    {
        Serial.println(F("Could not read the block back - block test skipped"));
        delete[] testPattern;
        return;
    }

    // Verify integrity
    bool dataIntact = true;
    for (uint16_t i = 0; i < blockSize; i++)
    {
        if (readBack[i] != testPattern[i])
        {
            dataIntact = false;
            break;
        }
    }

    printBlockTiming(F("Block write"), blockSize, writeTime);
    printBlockTiming(F("Block read"), blockSize, readTime);

    Serial.print(F("Data integrity: "));
    Serial.println(dataIntact ? F("PASS") : F("FAIL"));

    delete[] testPattern;
    free(readBack);
}

// Request one interrupt and print how it went.
//
// triggerInterrupt() returns false for a call it refuses and for one that
// timed out. It refuses while the TEST signal is active, so reading that
// signal before the call tells the two apart.
void reportInterrupt(uint8_t interrupt)
{
    const bool testSignalActive = Model1.hasActiveTestSignal();

    unsigned long startTime = micros();
    bool acknowledged = Model1.triggerInterrupt(interrupt, INTERRUPT_TIMEOUT_POLLS);
    unsigned long responseTime = micros() - startTime;

    // The address a restart instruction calls is in bits 3 to 5 of its opcode
    char hex[3]; // Two hex digits and the terminating zero
    Serial.print(F("RST "));
    Serial.print(uint8ToHex(interrupt & 0x38, hex));
    Serial.print(F("H (0x"));
    Serial.print(uint8ToHex(interrupt, hex));
    Serial.print(F("): "));

    if (acknowledged)
    {
        Serial.print(F("ACKNOWLEDGED after "));
        Serial.print(responseTime);
        Serial.println(F(" us"));
    }
    else if (testSignalActive)
    {
        Serial.println(F("REFUSED (the TEST signal is active)"));
    }
    else
    {
        Serial.print(F("TIMED OUT (no acknowledge within "));
        Serial.print(INTERRUPT_TIMEOUT_POLLS);
        Serial.println(F(" polls of INT_ACK*)"));
    }
}

// Request interrupts from the Z80, as docs/Model1.md describes it.
//
// triggerInterrupt() asserts INT*, polls INT_ACK* and answers the acknowledge
// of the CPU with one byte. The CPU acknowledges only while it has interrupts
// enabled, and not at all while the TEST signal holds it off the bus: the
// library refuses the call then.
//
// What the CPU does with the byte depends on its interrupt mode. In mode 0 it
// executes the byte as an instruction: the bytes offered here are the restart
// instructions RST 10H to RST 38H, each of which calls the address in its
// name. In mode 1 the CPU ignores the byte and calls 0x0038. In mode 2 the
// byte is the low half of the address of an entry in the vector table.
void demonstrateInterruptOperations()
{
    Serial.println(F("--- Interrupt Operations ---"));

    // The TEST signal is still active here: this request is refused
    Serial.println(F("Requesting an interrupt with the TEST signal active:"));
    reportInterrupt(0xFF);

    // Hand the bus back, so that the CPU runs and can acknowledge
    Model1.deactivateTestSignal();

    Serial.println(F("Requesting interrupts with the TEST signal released:"));

    const uint8_t restartOpcodes[] = {0xD7, 0xDF, 0xE7, 0xEF, 0xF7, 0xFF}; // RST 10H to RST 38H

    for (int i = 0; i < (int)sizeof(restartOpcodes); i++)
    {
        reportInterrupt(restartOpcodes[i]);

        delay(100); // Brief pause between two requests
    }

    Model1.activateTestSignal();
}

void demonstrateAdvancedBusControl()
{
    Serial.println(F("--- Advanced Bus Control ---"));

    // Test wait signal functionality. WAIT* holds a running CPU in the
    // machine cycle it is in. Here the TEST signal is active: the CPU is off
    // the bus, runs no machine cycles and does not look at WAIT*. So the line
    // is asserted and read back, and it does nothing to the CPU; the memory
    // read works because the bus is taken. WAIT* is released again before the
    // bus is next taken, which the library refuses while WAIT* is held.
    Serial.println(F("Testing WAIT signal control:"));

    Serial.println(F("Activating WAIT signal (no effect while TEST* holds the CPU off the bus)..."));
    Model1.activateWaitSignal();
    delay(1000);

    Serial.print(F("WAIT* read back: "));
    Serial.println(Model1.hasActiveWaitSignal() ? F("ACTIVE") : F("INACTIVE"));

    uint8_t testValue = Model1.readMemory(M1_VIDEO_START);
    char hex[3]; // Two hex digits and the terminating zero
    Serial.print(F("Memory read with TEST* active: 0x"));
    Serial.println(uint8ToHex(testValue, hex));

    Serial.println(F("Deactivating WAIT signal..."));
    Model1.deactivateWaitSignal();

    // Test rapid bus control switching
    Serial.println(F("Testing rapid bus control switching:"));

    for (int cycle = 0; cycle < 5; cycle++)
    {
        Serial.print(F("Cycle "));
        Serial.print(cycle + 1);
        Serial.print(F(": "));

        // Release control
        Model1.deactivateTestSignal();
        delayMicroseconds(100);

        // Regain control
        Model1.activateTestSignal();

        // Quick memory test to verify control
        uint8_t quickTest = Model1.readMemory(M1_VIDEO_START);
        Serial.print(F("Read 0x"));
        Serial.println(uint8ToHex(quickTest, hex));

        delay(200);
    }
}

void demonstrateSystemDiagnostics()
{
    Serial.println(F("--- System Diagnostics ---"));

    // System state analysis: the library reads the TEST* and WAIT* lines
    Serial.println(F("Current system state:"));
    Serial.print(F("TEST signal: "));
    Serial.println(Model1.hasActiveTestSignal() ? F("ACTIVE") : F("INACTIVE"));
    Serial.print(F("Wait signal: "));
    Serial.println(Model1.hasActiveWaitSignal() ? F("ACTIVE") : F("INACTIVE"));

    // Reset signal monitoring
    bool resetState = Model1.readSystemResetSignal();
    Serial.print(F("Reset signal: "));
    Serial.println(resetState ? F("ACTIVE") : F("INACTIVE"));

    // The levels and the directions of all lines, packed into 64 bits as
    // docs/Model1LowLevel.md lays them out: the address bus in bits 63-48,
    // the data bus in bits 47-40, the control signals and DETECT_5V below
    printLineData(F("Line levels: 0x"), Model1.getStateData());
    printLineData(F("Line directions: 0x"), Model1.getStateConfigData());

    // Model1LowLevel reads a pin without the checks of Model1. This sketch
    // only reads through it: a write could drive a line against the Model I.
    // TEST* and WAIT* are active low.
    Serial.print(F("TEST* pin: "));
    Serial.print(Model1LowLevel::readTEST() == LOW ? F("LOW") : F("HIGH"));
    Serial.print(F(", WAIT* pin: "));
    Serial.println(Model1LowLevel::readWAIT() == LOW ? F("LOW") : F("HIGH"));

    // Memory map verification
    Serial.println(F("Memory map verification:"));

    // Test ROM area (should be readable but not writable)
    uint8_t romTest = Model1.readMemory(M1_ROM_START);
    char hex[3]; // Two hex digits and the terminating zero
    Serial.print(F("ROM @ 0x0000: 0x"));
    Serial.print(uint8ToHex(romTest, hex));
    Serial.println(F(" (should be readable)"));

    // Test video RAM (should be readable and writable)
    bool videoWritable = probeWritable(M1_VIDEO_START, 0x55);
    Serial.print(F("Video RAM test: "));
    Serial.println(videoWritable ? F("PASS (R/W accessible)") : F("FAIL (not writable)"));

    // Test the start of RAM
    bool ramWritable = probeWritable(M1_RAM_START, 0xAA);
    Serial.print(F("RAM test (0x4000): "));
    Serial.println(ramWritable ? F("PASS (R/W accessible)") : F("FAIL (not writable)"));
}

void demonstratePerformanceAnalysis()
{
    Serial.println(F("--- Performance Analysis ---"));

    // Memory access timing analysis
    Serial.println(F("Memory access timing analysis:"));

    uint16_t testAddr = M1_RAM_START;
    const int iterations = 1000;

    // Keep the byte the Model 1 has at this address
    uint8_t originalValue = Model1.readMemory(testAddr);

    // Single byte write timing
    unsigned long startTime = micros();
    for (int i = 0; i < iterations; i++)
    {
        Model1.writeMemory(testAddr, (uint8_t)(i & 0xFF));
    }
    unsigned long writeTime = micros() - startTime;

    // Single byte read timing
    startTime = micros();
    for (int i = 0; i < iterations; i++)
    {
        volatile uint8_t dummy = Model1.readMemory(testAddr);
        (void)dummy; // Suppress unused variable warning
    }
    unsigned long readTime = micros() - startTime;

    // Put the Model 1's own byte back
    Model1.writeMemory(testAddr, originalValue);

    printPerOperation(F("Single byte write"), iterations, writeTime);
    printPerOperation(F("Single byte read"), iterations, readTime);

    // I/O timing analysis
    Serial.println(F("I/O operation timing:"));

    startTime = micros();
    for (int i = 0; i < iterations; i++)
    {
        Model1.writeIO(0x3F, (uint8_t)(i & 0xFF));
    }
    unsigned long ioWriteTime = micros() - startTime;

    startTime = micros();
    for (int i = 0; i < iterations; i++)
    {
        volatile uint8_t dummy = Model1.readIO(0x3E);
        (void)dummy;
    }
    unsigned long ioReadTime = micros() - startTime;

    printPerOperation(F("I/O write"), iterations, ioWriteTime);
    printPerOperation(F("I/O read"), iterations, ioReadTime);

    // Calculate theoretical bandwidth
    float memoryBandwidth = 1000000.0 / ((float)(writeTime + readTime) / (iterations * 2));
    Serial.print(F("Theoretical memory bandwidth: "));
    Serial.print(memoryBandwidth, 0);
    Serial.println(F(" bytes/second"));
}

// Write a value to an address, read it back and put the byte that was there
// back. True when the address returned the value written.
bool probeWritable(uint16_t address, uint8_t pattern)
{
    uint8_t originalValue = Model1.readMemory(address);
    Model1.writeMemory(address, pattern);
    uint8_t readBack = Model1.readMemory(address);
    Model1.writeMemory(address, originalValue);

    return readBack == pattern;
}

// Print a label and 64 bits of line data as 16 hex digits
void printLineData(const __FlashStringHelper *label, uint64_t data)
{
    char hex[5]; // Four hex digits and the terminating zero
    Serial.print(label);
    for (int8_t shift = 48; shift >= 0; shift -= 16)
    {
        Serial.print(uint16ToHex((uint16_t)(data >> shift), hex));
    }
    Serial.println();
}

// Print how long the transfer of a block took and the rate that makes
void printBlockTiming(const __FlashStringHelper *label, uint16_t bytes, unsigned long totalMicros)
{
    Serial.print(label);
    Serial.print(F(" ("));
    Serial.print(bytes);
    Serial.print(F(" bytes): "));
    Serial.print(totalMicros);
    Serial.print(F(" us ("));
    Serial.print((float)bytes / totalMicros * 1000000, 0);
    Serial.println(F(" bytes/second)"));
}

// Print how long one of a number of operations took on average
void printPerOperation(const __FlashStringHelper *label, int operations, unsigned long totalMicros)
{
    Serial.print(label);
    Serial.print(F(" ("));
    Serial.print(operations);
    Serial.print(F(" ops): "));
    Serial.print((float)totalMicros / operations, 2);
    Serial.println(F(" us/op"));
}
