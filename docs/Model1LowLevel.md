# Model1LowLevel Class

## Overview

The `Model1LowLevel` class provides direct, low-level access to all TRS-80 Model 1 hardware control signals and buses. This class bypasses the safety mechanisms of the main `Model1` class and should be used with extreme caution.

**WARNING: WARNING:** This class provides direct hardware access that can potentially damage your Arduino or connected hardware if used incorrectly. Only use if you fully understand the TRS-80 Model 1 hardware architecture.

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Taking the Bus First](#taking-the-bus-first)
- [Configuration Functions](#configuration-functions)
- [Configuration Readers](#configuration-readers)
- [Signal Writers](#signal-writers)
- [Signal Readers](#signal-readers)
- [Bus Control Functions](#bus-control-functions)
- [State Data Functions](#state-data-functions)
- [Usage Examples](#usage-examples)
- [Performance Notes](#performance-notes)

## Features

- **Direct Pin Configuration**: Set pins as INPUT or OUTPUT
- **Pin Configuration Reading**: Check current INPUT/OUTPUT state
- **Signal Control**: Set pins HIGH or LOW
- **Signal Reading**: Read current pin states
- **Bus Control**: Complete address and data bus manipulation
- **High Performance**: Static inline functions with zero call overhead
- **Macro Integration**: Uses optimized port macros for maximum speed

## Taking the Bus First

WARNING: **Never make a bus pin an output while the Model I owns the bus.**

The Model I drives the address bus, the data bus and the RAS*, CAS*, MUX, RD*, WR*, IN* and OUT* lines itself. If the Arduino drives one of them at the same time, two outputs fight on the same line. That can damage the Model I, the Arduino or both.

Asserting TEST* is what makes the Model I let go of those lines. So TEST* has to go low, and the Model I has to be given time to release the bus, before any of those pins becomes an output. The `Model1` class does this for you:

`Model1.activateTestSignal()`

1. drives TEST* low,
2. waits 4 microseconds,
3. makes the address bus an output (the data bus stays an input),
4. sets RAS* high, MUX low and CAS* high and makes them outputs,
5. sets RD*, WR*, IN* and OUT* high and makes them outputs.

`Model1.deactivateTestSignal()`

1. makes RD*, WR*, IN* and OUT* inputs,
2. makes RAS*, MUX and CAS* inputs,
3. makes the address bus an input,
4. drives TEST* high,
5. waits 4 microseconds.

Every sample on this page that drives a bus pin is bracketed by those two calls:

```cpp
Model1.begin();                 // Once: every bus pin an input, TEST* an output at high
Model1.activateTestSignal();    // Take the bus
// ... drive the bus with Model1LowLevel ...
Model1.deactivateTestSignal();  // Give it back
```

Rules for the part in between:

- Finish every cycle you start. Bring each strobe back to its idle level (RAS*, CAS*, RD*, WR*, IN* and OUT* high, MUX low) before you release the bus.
- If you make the data bus an output with `configWriteDataBus()`, make it an input again with `configWriteDataBus(0x00)` before you call `deactivateTestSignal()`. `Model1` keeps its own record of the data bus direction and does not undo a change it did not make.
- Do not turn a control line into an input while you hold the bus. Nothing would drive it.
- Keep it short. With the default `Model1.begin()` nothing refreshes the Model I's dynamic RAM while TEST* is active. See [DRAM Refresh While the TEST Signal Is Active](Model1.md#dram-refresh-while-the-test-signal-is-active).

Reading (`read...()`, `configRead...()`, `getStateData()`, `getStateConfigData()`) never needs the bus and is always safe.

The Arduino pins behind these functions, and the Mega peripherals that must not be used because they share those pins (Serial1, Serial2 and Serial3 among them), are listed in the [Pin Mapping](PinMapping.md).

## Configuration Functions

Set pin direction (INPUT/OUTPUT mode). A bus pin may only become an output while the bus is taken: see [Taking the Bus First](#taking-the-bus-first).

- **`static void configWriteRAS(uint8_t outputMode)`** - Configure RAS (Row Address Strobe) pin direction
- **`static void configWriteCAS(uint8_t outputMode)`** - Configure CAS (Column Address Strobe) pin direction
- **`static void configWriteMUX(uint8_t outputMode)`** - Configure MUX (Address Multiplexer) pin direction
- **`static void configWriteRD(uint8_t outputMode)`** - Configure RD (Read signal) pin direction
- **`static void configWriteWR(uint8_t outputMode)`** - Configure WR (Write signal) pin direction
- **`static void configWriteIN(uint8_t outputMode)`** - Configure IN (Input signal) pin direction
- **`static void configWriteOUT(uint8_t outputMode)`** - Configure OUT (Output signal) pin direction
- **`static void configWriteINT(uint8_t outputMode)`** - Configure INT (Interrupt signal) pin direction
- **`static void configWriteTEST(uint8_t outputMode)`** - Configure TEST (Test signal) pin direction
- **`static void configWriteWAIT(uint8_t outputMode)`** - Configure WAIT (Wait signal) pin direction
- **`static void configWriteSYS_RES(uint8_t outputMode)`** - Configure SYS_RES (System Reset) pin direction
- **`static void configWriteINT_ACK(uint8_t outputMode)`** - Configure INT_ACK (Interrupt Acknowledge) pin direction
- **`static void configWriteAddressBus(uint16_t outputMode)`** - Configure all address bus pins
- **`static void configWriteDataBus(uint8_t outputMode)`** - Configure all data bus pins

**Example:**

```cpp
Model1.begin();
Model1.activateTestSignal();                    // Take the bus first

// Configure individual pins and the address bus.
// activateTestSignal() has already made these outputs; the calls only show the syntax.
Model1LowLevel::configWriteRAS(OUTPUT);         // Set RAS as output
Model1LowLevel::configWriteAddressBus(0xFFFF);  // All address pins as output

// Configure the data bus. It is an input until a write cycle needs it.
Model1LowLevel::configWriteDataBus(0xFF);       // All data pins as output
Model1LowLevel::configWriteDataBus(0x00);       // All data pins as input again

Model1.deactivateTestSignal();                  // Release the bus: every bus pin is an input again
```

## Configuration Readers

Read current pin direction configuration.

- **`static uint8_t configReadRAS()`** - Read RAS pin configuration state
- **`static uint8_t configReadCAS()`** - Read CAS pin configuration state
- **`static uint8_t configReadMUX()`** - Read MUX pin configuration state
- **`static uint8_t configReadRD()`** - Read RD pin configuration state
- **`static uint8_t configReadWR()`** - Read WR pin configuration state
- **`static uint8_t configReadIN()`** - Read IN pin configuration state
- **`static uint8_t configReadOUT()`** - Read OUT pin configuration state
- **`static uint8_t configReadINT()`** - Read INT pin configuration state
- **`static uint8_t configReadTEST()`** - Read TEST pin configuration state
- **`static uint8_t configReadWAIT()`** - Read WAIT pin configuration state
- **`static uint8_t configReadSYS_RES()`** - Read SYS_RES pin configuration state
- **`static uint8_t configReadINT_ACK()`** - Read INT_ACK pin configuration state
- **`static uint16_t configReadAddressBus()`** - Read address bus configuration state
- **`static uint8_t configReadDataBus()`** - Read data bus configuration state

**Example:**

```cpp
// Check if pin is configured as output
uint8_t rasConfig = Model1LowLevel::configReadRAS();
if (rasConfig == OUTPUT) {
    // RAS is configured as output
}

// Check bus configuration
uint16_t addrConfig = Model1LowLevel::configReadAddressBus();
uint8_t dataConfig = Model1LowLevel::configReadDataBus();
```

## Signal Writers

Write pin states (HIGH/LOW). Pin must be configured as OUTPUT first, and a bus pin may only be an output while the bus is taken: see [Taking the Bus First](#taking-the-bus-first).

- **`static void writeRAS(uint8_t value)`** - Write RAS (Row Address Strobe) signal state
- **`static void writeCAS(uint8_t value)`** - Write CAS (Column Address Strobe) signal state
- **`static void writeMUX(uint8_t value)`** - Write MUX (Address Multiplexer) signal state
- **`static void writeRD(uint8_t value)`** - Write RD (Read signal) state
- **`static void writeWR(uint8_t value)`** - Write WR (Write signal) state
- **`static void writeIN(uint8_t value)`** - Write IN (Input signal) state
- **`static void writeOUT(uint8_t value)`** - Write OUT (Output signal) state
- **`static void writeINT(uint8_t value)`** - Write INT (Interrupt signal) state
- **`static void writeTEST(uint8_t value)`** - Write TEST (Test signal) state
- **`static void writeWAIT(uint8_t value)`** - Write WAIT (Wait signal) state
- **`static void writeSYS_RES(uint8_t value)`** - Write SYS_RES (System Reset) signal state
- **`static void writeINT_ACK(uint8_t value)`** - Write INT_ACK (Interrupt Acknowledge) signal state

## Bus Control Functions

- **`static void writeAddressBus(uint16_t address)`** - Write complete 16-bit address on address bus
- **`static void writeDataBus(uint8_t data)`** - Write 8-bit data on data bus
- **`static uint16_t readAddressBus()`** - Read complete 16-bit address from address bus
- **`static uint8_t readDataBus()`** - Read 8-bit data from data bus

**Example:**

```cpp
Model1.begin();
Model1.activateTestSignal();              // Take the bus first: RAS is now an output, written high

// Write bus values
Model1LowLevel::writeAddressBus(0x0005);  // Write address to 0x0005

// Write individual signals: one RAS-only (refresh) cycle for the row on the
// address bus, the same cycle Model1.nextUpdate() performs
noInterrupts();                           // No interrupt may stretch the pulse
Model1LowLevel::writeRAS(LOW);            // Write RAS low
delayMicroseconds(2);
Model1LowLevel::writeRAS(HIGH);           // Write RAS high
interrupts();

Model1.deactivateTestSignal();            // Release the bus
```

`writeDataBus()` and the WR signal belong inside a complete write cycle. See [Memory Address/Data Bus Control](#memory-addressdata-bus-control).

## Signal Readers

Read current pin states.

- **`static uint8_t readRAS()`** - Read RAS (Row Address Strobe) signal current state
- **`static uint8_t readCAS()`** - Read CAS (Column Address Strobe) signal current state
- **`static uint8_t readMUX()`** - Read MUX (Address Multiplexer) signal current state
- **`static uint8_t readRD()`** - Read RD (Read signal) current state
- **`static uint8_t readWR()`** - Read WR (Write signal) current state
- **`static uint8_t readIN()`** - Read IN (Input signal) current state
- **`static uint8_t readOUT()`** - Read OUT (Output signal) current state
- **`static uint8_t readINT()`** - Read INT (Interrupt signal) current state
- **`static uint8_t readTEST()`** - Read TEST (Test signal) current state
- **`static uint8_t readWAIT()`** - Read WAIT (Wait signal) current state
- **`static uint8_t readSYS_RES()`** - Read SYS_RES (System Reset) signal current state
- **`static uint8_t readINT_ACK()`** - Read INT_ACK (Interrupt Acknowledge) signal current state

**Example:**

```cpp
// Read individual signals
uint8_t rasState = Model1LowLevel::readRAS();
if (rasState == HIGH) {
    // RAS is currently high
}

// Read bus values
uint16_t address = Model1LowLevel::readAddressBus();
uint8_t data = Model1LowLevel::readDataBus();
```

## State Data Functions

- **`static uint64_t getStateData()`** - Get packed state data for efficient access
- **`static uint64_t getStateConfigData()`** - Get packed configuration state data for pin directions

### getStateData() Bit Layout

The `getStateData()` function returns all TRS-80 system state in a single 64-bit value with byte-aligned boundaries for optimal performance:

```
Bits 63-48: Address Bus (16 bits)
Bits 47-40: Data Bus (8 bits)  
Bits 39-32: Memory Control Signals (8 bits)
  - Bit 39: RAS (Row Address Strobe)
  - Bit 38: CAS (Column Address Strobe)
  - Bit 37: MUX (Address Multiplexer)
  - Bit 36: RD (Read Signal)
  - Bit 35: WR (Write Signal)
  - Bits 34-32: Reserved

Bits 31-24: System Control Signals (8 bits)
  - Bit 31: IN (Input Signal)
  - Bit 30: OUT (Output Signal)
  - Bit 29: INT (Interrupt Signal)
  - Bit 28: TEST (Test Signal)
  - Bit 27: WAIT (Wait Signal)
  - Bit 26: SYS_RES (System Reset)
  - Bit 25: INT_ACK (Interrupt Acknowledge)
  - Bit 24: Reserved

Bits 23-0: Reserved for future expansion (24 bits)
```

**Example:**

```cpp
// Get complete system state efficiently
uint64_t state = Model1LowLevel::getStateData();

// Extract individual components using bit shifts
uint16_t address = (state >> 48) & 0xFFFF;
uint8_t data = (state >> 40) & 0xFF;
uint8_t memoryControls = (state >> 32) & 0xFF;
uint8_t systemSignals = (state >> 24) & 0xFF;

// Extract specific signals
bool rasActive = (state >> 39) & 1;
bool casActive = (state >> 38) & 1;
bool waitActive = (state >> 27) & 1;
```

### getStateConfigData() Bit Layout

The `getStateConfigData()` function returns all TRS-80 pin configuration states in a single 64-bit value:

```
Bits 63-48: Address Bus Config (16 bits) - Pin direction for each address line
Bits 47-40: Data Bus Config (8 bits) - Pin direction for each data line
Bits 39-32: Memory Control Signal Configs (8 bits)
  - Bit 39: RAS configuration (0=INPUT, 1=OUTPUT)
  - Bit 38: CAS configuration (0=INPUT, 1=OUTPUT)
  - Bit 37: MUX configuration (0=INPUT, 1=OUTPUT)
  - Bit 36: RD configuration (0=INPUT, 1=OUTPUT)
  - Bit 35: WR configuration (0=INPUT, 1=OUTPUT)
  - Bits 34-32: Reserved

Bits 31-24: System Control Signal Configs (8 bits)
  - Bit 31: IN configuration (0=INPUT, 1=OUTPUT)
  - Bit 30: OUT configuration (0=INPUT, 1=OUTPUT)
  - Bit 29: INT configuration (0=INPUT, 1=OUTPUT)
  - Bit 28: TEST configuration (0=INPUT, 1=OUTPUT)
  - Bit 27: WAIT configuration (0=INPUT, 1=OUTPUT)
  - Bit 26: SYS_RES configuration (0=INPUT, 1=OUTPUT)
  - Bit 25: INT_ACK configuration (0=INPUT, 1=OUTPUT)
  - Bit 24: Reserved

Bits 23-0: Reserved for future expansion (24 bits)
```

**Example:**

```cpp
// Get complete pin configuration state
uint64_t configState = Model1LowLevel::getStateConfigData();

// Extract bus configurations
uint16_t addressBusConfig = (configState >> 48) & 0xFFFF;
uint8_t dataBusConfig = (configState >> 40) & 0xFF;
uint8_t memoryControlsConfig = (configState >> 32) & 0xFF;
uint8_t systemSignalsConfig = (configState >> 24) & 0xFF;

// Check specific pin configurations
bool rasIsOutput = (configState >> 39) & 1;  // 1 = OUTPUT, 0 = INPUT
bool wrIsInput = !((configState >> 35) & 1); // Inverted check for INPUT
bool testIsOutput = (configState >> 28) & 1;

// Check if all address pins are configured as outputs
bool allAddressPinsOutput = (addressBusConfig == 0xFFFF);
```

## Usage Examples

### Basic Signal Control

```cpp
#include <Model1.h>
#include <Model1LowLevel.h>

void setup() {
    Serial.begin(115200);

    // Every bus pin becomes an input; TEST, WAIT and INT become outputs, written high
    Model1.begin();

    // Reading never needs the bus. WR is an input here and shows what the Model I does.
    uint8_t wrState = Model1LowLevel::readWR();
    if (wrState == HIGH) {
        Serial.println("WR signal is high");
    }

    // Driving a bus signal is only safe while TEST is active
    Model1.activateTestSignal();          // RAS is now an output, written high

    noInterrupts();                       // No interrupt may stretch the pulse
    Model1LowLevel::writeRAS(LOW);        // Write RAS low ...
    delayMicroseconds(2);
    Model1LowLevel::writeRAS(HIGH);       // ... and high again: one RAS-only (refresh) cycle
    interrupts();

    Model1.deactivateTestSignal();        // RAS is an input again
}

void loop() {
}
```

### Memory Address/Data Bus Control

Use `Model1.readMemory()` and `Model1.writeMemory()` unless you need a cycle of your own: they run the cycle below and refuse to run when the bus has not been taken. The two functions here bypass that check. They use the signal order of `Model1::writeMemory()` and `Model1::readMemory()` (RAS, then RD or WR, MUX and CAS), and they must only be called between `Model1.activateTestSignal()` and `Model1.deactivateTestSignal()`.

```cpp
#include <Model1.h>
#include <Model1LowLevel.h>

void writeToMemory(uint16_t address, uint8_t data) {
    uint8_t oldSREG = SREG;
    noInterrupts();                             // No interrupt may stretch the cycle

    // Write address and data
    Model1LowLevel::configWriteDataBus(0xFF);   // All data pins output
    Model1LowLevel::writeAddressBus(address);
    Model1LowLevel::writeDataBus(data);

    // Control signals
    Model1LowLevel::writeRAS(LOW);
    delayMicroseconds(2);
    Model1LowLevel::writeWR(LOW);               // Assert write
    Model1LowLevel::writeMUX(HIGH);
    Model1LowLevel::writeCAS(LOW);
    delayMicroseconds(2);                       // Hold time

    // Back to idle
    Model1LowLevel::writeWR(HIGH);              // Deassert write
    Model1LowLevel::writeCAS(HIGH);
    Model1LowLevel::writeRAS(HIGH);
    Model1LowLevel::writeMUX(LOW);
    Model1LowLevel::configWriteDataBus(0x00);   // All data pins input again

    SREG = oldSREG;
}

uint8_t readFromMemory(uint16_t address) {
    uint8_t oldSREG = SREG;
    noInterrupts();                             // No interrupt may stretch the cycle

    // Write address; the data bus stays an input
    Model1LowLevel::writeAddressBus(address);

    // Control signals
    Model1LowLevel::writeRAS(LOW);
    Model1LowLevel::writeRD(LOW);               // Assert read
    Model1LowLevel::writeMUX(HIGH);
    Model1LowLevel::writeCAS(LOW);
    delayMicroseconds(2);                       // Access time

    // Read data
    uint8_t data = Model1LowLevel::readDataBus();

    // Back to idle
    Model1LowLevel::writeCAS(HIGH);
    Model1LowLevel::writeRD(HIGH);              // Deassert read
    Model1LowLevel::writeRAS(HIGH);
    Model1LowLevel::writeMUX(LOW);

    SREG = oldSREG;
    return data;
}

void setup() {
    Serial.begin(115200);
    Model1.begin();

    // Take the bus, do the work, release the bus. Nothing slow in between:
    // with the default begin() the Model I's RAM is not refreshed while TEST is active.
    Model1.activateTestSignal();
    uint8_t before = readFromMemory(0x3C00);    // First cell of the video RAM
    writeToMemory(0x3C00, 0x2A);
    uint8_t after = readFromMemory(0x3C00);
    writeToMemory(0x3C00, before);              // Put the old value back
    Model1.deactivateTestSignal();

    Serial.print("Was 0x");
    Serial.print(before, HEX);
    Serial.print(", read back 0x");
    Serial.println(after, HEX);
}

void loop() {
}
```

The waits use `delayMicroseconds(2)`. Do not shorten them to `delayMicroseconds(1)`: on a 16 MHz board that call returns immediately, and the Arduino build can inline it away completely, which leaves no wait at all. `Model1` itself uses shorter, cycle-counted waits. This sample has not been timed on a Model I.

### Configuration Checking

```cpp
void printPinConfigurations() {
    Serial.println("Pin Configuration Status:");

    // Check individual pin configurations
    Serial.print("RAS: ");
    Serial.println(Model1LowLevel::configReadRAS() == OUTPUT ? "OUTPUT" : "INPUT");

    Serial.print("CAS: ");
    Serial.println(Model1LowLevel::configReadCAS() == OUTPUT ? "OUTPUT" : "INPUT");

    Serial.print("WR: ");
    Serial.println(Model1LowLevel::configReadWR() == OUTPUT ? "OUTPUT" : "INPUT");

    // Check bus configurations
    uint16_t addrConfig = Model1LowLevel::configReadAddressBus();
    Serial.print("Address Bus Config: 0x");
    Serial.println(addrConfig, HEX);

    uint8_t dataConfig = Model1LowLevel::configReadDataBus();
    Serial.print("Data Bus Config: 0x");
    Serial.println(dataConfig, HEX);
}
```

## Performance Notes

- **Static Inline Functions**: All functions are `static inline` for maximum performance
- **Zero Call Overhead**: No function call overhead when compiled with optimization
- **Direct Port Manipulation**: Uses optimized port macros for fastest access
- **Time-Critical Suitable**: Appropriate for time-critical applications requiring precise timing
