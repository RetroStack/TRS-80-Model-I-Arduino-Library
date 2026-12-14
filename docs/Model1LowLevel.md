# Model1LowLevel

The `Model1LowLevel` class provides direct, low-level access to all TRS-80 Model I hardware control signals and buses. Every function is `static`, so there is no object: a sketch includes `Model1LowLevel.h` and calls `Model1LowLevel::readRAS()`. The class checks nothing and logs nothing. It bypasses the safety mechanisms of the main [`Model1`](Model1.md) class and should be used with extreme caution.

> **Warning:** This class provides direct hardware access that can potentially damage your Arduino or connected hardware if used incorrectly. Only use it if you fully understand the TRS-80 Model I hardware architecture.

## Table of Contents

- [Signals](#signals)
- [Taking the Bus First](#taking-the-bus-first)
- [Configuration Functions](#configuration-functions)
- [Configuration Readers](#configuration-readers)
- [Signal Writers](#signal-writers)
- [Signal Readers](#signal-readers)
- [Bus Control Functions](#bus-control-functions)
- [State Data Functions](#state-data-functions)
  - [Bit Layout](#bit-layout)
- [Notes](#notes)
- [Example](#example)
  - [Basic Signal Control](#basic-signal-control)
  - [Memory Address/Data Bus Control](#memory-addressdata-bus-control)
  - [Configuration Checking](#configuration-checking)
- [See Also](#see-also)

## Signals

The twelve control signals, each with four functions (`configWrite...`, `configRead...`, `write...`, `read...`):

| Name in a function | Signal   | Level when asserted          |
| ------------------ | -------- | ---------------------------- |
| `RD`               | RD*      | low                          |
| `WR`               | WR*      | low                          |
| `IN`               | IN*      | low                          |
| `OUT`              | OUT*     | low                          |
| `RAS`              | RAS*     | low                          |
| `CAS`              | CAS*     | low                          |
| `MUX`              | MUX      | high in a cycle, low at rest |
| `SYS_RES`          | SYS_RES* | low                          |
| `INT_ACK`          | INT_ACK* | low                          |
| `INT`              | INT*     | low                          |
| `TEST`             | TEST*    | low                          |
| `WAIT`             | WAIT*    | low                          |

The functions deal in pin levels, not in "active" and "inactive": `readWAIT() == LOW` means that WAIT* is asserted, by this board or by another device. A write sets the latch of the pin, which drives the line only while the pin is an output. After `Model1.begin()` TEST*, WAIT* and INT* are inputs with their pull-ups on while released, so `writeTEST(LOW)` alone asserts nothing and switches the pull-up off; the `Model1` class asserts TEST* with `writeTEST(LOW)` followed by `configWriteTEST(OUTPUT)` and releases it with `configWriteTEST(INPUT)` followed by `writeTEST(HIGH)`, so that the line is never driven high. The [Pin Mapping](PinMapping.md) has the Arduino pin and the edge connector pin of each signal.

## Taking the Bus First

> **Warning:** Never make a bus pin an output while the Model I owns the bus.

The Model I drives the address bus, the data bus and the RAS*, CAS*, MUX, RD*, WR*, IN* and OUT* lines itself. If the Arduino drives one of them at the same time, two outputs fight on the same line. That can damage the Model I, the Arduino or both.

Asserting TEST* is what makes the Model I let go of those lines. So TEST* has to go low, and the Model I has to be given time to release the bus, before any of those pins becomes an output. The `Model1` class does this for you:

`Model1.activateTestSignal()` first refuses, with one error in the log and `false`, before `Model1.begin()`, while this board holds WAIT*, while TEST* is asserted through `Model1LowLevel` alone, and while a Model I that pin 17 reads as switched on holds SYS_RES* low, its CPU in reset. It drives nothing then. Otherwise it

1. asserts TEST*: its latch low, then the pin an output,
2. waits 5 microseconds,
3. reads TEST* back, and if it does not read low releases it again and returns `false` with an error: the Model I still owns its bus,
4. makes the address bus an output and the data bus an input, whatever direction the data bus had, then clears the latches of the data bus, so that no pull-up lifts a read,
5. sets RAS* high, MUX low and CAS* high and makes them outputs,
6. sets RD*, WR*, IN* and OUT* high and makes them outputs,
7. starts memory refresh, if `begin(1)` or `begin(2)` selected a timer for it.

`Model1.deactivateTestSignal()`

1. stops memory refresh, if a timer runs it,
2. makes RD*, WR*, IN* and OUT* inputs,
3. makes RAS*, MUX and CAS* inputs,
4. makes the data bus and the address bus inputs, whatever direction they had, then clears their latches, so that no pull-up stays on,
5. releases TEST*: the pin an input, then its pull-up on,
6. waits 5 microseconds.

Steps 1 to 4 are taken on every call, before anything is logged. A call that finds TEST* not asserted by this board stops after them with a warning, and a call before `Model1.begin()` with an error: neither has a line to release, and both still leave no bus pin driven.

The 5 microseconds are counted from the instructions of the compiled library; how long a Model I takes to release its bus has not been measured.

Every sample on this page that drives a bus pin does so only after `Model1.activateTestSignal()` has returned `true`, and gives the bus back afterwards:

```cpp
Model1.begin();                     // Once: every bus pin an input; TEST*, WAIT* and INT* inputs with their pull-ups on
if (Model1.activateTestSignal()) {  // Take the bus; false: the Model I still owns it
    // ... drive the bus with Model1LowLevel ...
    Model1.deactivateTestSignal();  // Give it back
}
```

Rules for the part in between:

- Drive nothing unless `activateTestSignal()` returned `true`. When it returns `false` the Model I still owns its bus: a call of `Model1` is then refused, but a call of this class drives against the Model I.
- Finish every cycle you start. Bring each strobe back to its idle level (RAS*, CAS*, RD*, WR*, IN* and OUT* high, MUX low) before you release the bus.
- If you make the data bus an output with `configWriteDataBus()`, make it an input again with `configWriteDataBus(0x00)` and then clear its latches with `writeDataBus(0x00)` before the next read, your own or one of `Model1`. On an input a latch bit of 1 switches the pull-up on, and an address where nothing answers, such as an empty ROM slot, would read back the last byte written. Clear the latches after the direction, not before, or the pins drive 0x00 for a moment. `Model1` keeps its own record of the data bus direction. Its read cycles do not undo a change it did not make; a write cycle makes the pins inputs at its end and clears their latches. `deactivateTestSignal()` makes every pin of both buses an input whatever that record says, and clears their latches.
- Do not turn a control line into an input while you hold the bus. Nothing would drive it.
- Keep it short. With the default `Model1.begin()` nothing refreshes the Model I's dynamic RAM while TEST* is active. See [DRAM Refresh While the TEST Signal Is Active](Model1.md#dram-refresh-while-the-test-signal-is-active).
- With `Model1.begin(1)` or `Model1.begin(2)` the refresh interrupt writes the address bus and pulses RAS* every 5.625 microseconds while TEST* is active. Switch interrupts off around a cycle of your own, as the samples below do, or the interrupt changes the address in the middle of it.

SYS_RES* and INT_ACK* are driven by the Model I and stay inputs, whether TEST* is active or not: never make either pin an output. `writeSYS_RES()` and `writeINT_ACK()` only switch their pull-ups. `Model1.begin()` and `Model1.end()` leave both inputs without pull-up.

Reading (`read...()`, `configRead...()`, `getStateData()`, `getStateConfigData()`) never needs the bus and is always safe.

The Arduino pins behind these functions, and the Mega peripherals that must not be used because they share those pins (Serial1, Serial2 and Serial3 among them), are listed in the [Pin Mapping](PinMapping.md).

## Configuration Functions

Set pin direction (INPUT/OUTPUT mode). A bus pin may only become an output while the bus is taken: see [Taking the Bus First](#taking-the-bus-first).

The twelve signal functions take `OUTPUT` to make the pin an output; any other value makes it an input. The two bus functions take one bit per pin instead, 1 for an output and 0 for an input: `configWriteAddressBus(0xFFFF)` makes all sixteen address pins outputs and `configWriteDataBus(0x00)` makes all eight data pins inputs.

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
- **`static void configWriteSYS_RES(uint8_t outputMode)`** - Configure SYS_RES (System Reset) pin direction; input only: the Model I drives the line
- **`static void configWriteINT_ACK(uint8_t outputMode)`** - Configure INT_ACK (Interrupt Acknowledge) pin direction; input only: the Model I drives the line
- **`static void configWriteAddressBus(uint16_t outputMode)`** - Configure all address bus pins
- **`static void configWriteDataBus(uint8_t outputMode)`** - Configure all data bus pins

**Example:**

```cpp
Model1.begin();
if (Model1.activateTestSignal()) {                  // Take the bus first; nothing below runs without it
    // Configure individual pins and the address bus.
    // activateTestSignal() has already made these outputs; the calls only show the syntax.
    Model1LowLevel::configWriteRAS(OUTPUT);         // Set RAS as output
    Model1LowLevel::configWriteAddressBus(0xFFFF);  // All address pins as output

    // Configure the data bus. It is an input until a write cycle needs it.
    Model1LowLevel::configWriteDataBus(0xFF);       // All data pins as output
    Model1LowLevel::configWriteDataBus(0x00);       // All data pins as input again

    Model1.deactivateTestSignal();                  // Release the bus: every bus pin is an input again
}
```

## Configuration Readers

Read current pin direction configuration. The twelve signal functions return `OUTPUT` (1) or `INPUT` (0). The two bus functions return one bit per pin, 1 for an output: `0xFFFF` and `0xFF` when the whole bus is an output, 0 when all of it is an input.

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

Write pin states: `HIGH` drives the pin high, any other value drives it low. The pin must be configured as OUTPUT first, and a bus pin may only be an output while the bus is taken: see [Taking the Bus First](#taking-the-bus-first). On a pin that is an input nothing is driven: the write switches the pull-up of the pin on (`HIGH`) or off.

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
- **`static void writeSYS_RES(uint8_t value)`** - Write SYS_RES (System Reset) signal state; the pin has to stay an input, where this only switches its pull-up
- **`static void writeINT_ACK(uint8_t value)`** - Write INT_ACK (Interrupt Acknowledge) signal state; the pin has to stay an input, where this only switches its pull-up

## Signal Readers

Read current pin states: `HIGH` (1) or `LOW` (0), the level on the pin whether the pin is an input or an output.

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

## Bus Control Functions

- **`static void writeAddressBus(uint16_t address)`** - Write complete 16-bit address on address bus
- **`static void writeDataBus(uint8_t data)`** - Write 8-bit data on data bus
- **`static uint16_t readAddressBus()`** - Read complete 16-bit address from address bus
- **`static uint8_t readDataBus()`** - Read 8-bit data from data bus

The two readers return the levels on the pins, whoever drives them. The two writers set the output latch of every pin of the bus, the address bus as two bytes with the low byte first; what they write appears on the bus only while its pins are outputs.

**Example:**

```cpp
Model1.begin();
if (Model1.activateTestSignal()) {            // Take the bus first: RAS is now an output, written high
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
}
```

`writeDataBus()` and the WR signal belong inside a complete write cycle. See [Memory Address/Data Bus Control](#memory-addressdata-bus-control).

## State Data Functions

- **`static uint64_t getStateData()`** - Get the levels of the buses, of every control signal and of DETECT_5V, packed into 64 bits
- **`static uint64_t getStateConfigData()`** - Get the direction of every bus and control pin and of the DETECT_5V pin, packed into 64 bits

Both read the pins as they are, need no bus and change nothing. They use the same bit layout: where `getStateData()` has the level of a pin, `getStateConfigData()` has its direction. `Model1.getStateData()` and `Model1.getStateConfigData()` return the same two values.

### Bit Layout

| Bits  | `getStateData()`: level, 1 = high | `getStateConfigData()`: direction, 1 = output |
| ----- | --------------------------------- | --------------------------------------------- |
| 63-48 | Address bus, A15 in bit 63        | Address bus pins, A15 in bit 63               |
| 47-40 | Data bus, D7 in bit 47            | Data bus pins, D7 in bit 47                   |
| 39    | RD*                               | RD* pin                                       |
| 38    | WR*                               | WR* pin                                       |
| 37    | IN*                               | IN* pin                                       |
| 36    | OUT*                              | OUT* pin                                      |
| 35    | RAS*                              | RAS* pin                                      |
| 34    | CAS*                              | CAS* pin                                      |
| 33    | MUX                               | MUX pin                                       |
| 32    | DETECT_5V                         | DETECT_5V pin                                 |
| 31    | SYS_RES*                          | SYS_RES* pin                                  |
| 30    | INT_ACK*                          | INT_ACK* pin                                  |
| 29    | INT*                              | INT* pin                                      |
| 28    | TEST*                             | TEST* pin                                     |
| 27    | WAIT*                             | WAIT* pin                                     |
| 26-0  | Not used, always 0                | Not used, always 0                            |

The bits of `getStateData()` are the levels of the pins. Every signal but MUX is active low, so its bit is 0 while the signal is asserted and 1 while it is not: a set bit 28 means that TEST* is released.

**Example:**

```cpp
uint64_t state = Model1LowLevel::getStateData();

// The buses
uint16_t address = (state >> 48) & 0xFFFF;
uint8_t data = (state >> 40) & 0xFF;

// Levels of single signals: 1 is high
bool rdHigh = (state >> 39) & 1;
bool rasHigh = (state >> 35) & 1;

// An active-low signal is asserted while its bit is 0
bool testAsserted = ((state >> 28) & 1) == 0;
bool waitAsserted = ((state >> 27) & 1) == 0;
```

```cpp
uint64_t config = Model1LowLevel::getStateConfigData();

// The buses: one bit per pin, 1 for an output
uint16_t addressBusConfig = (config >> 48) & 0xFFFF;
uint8_t dataBusConfig = (config >> 40) & 0xFF;
bool allAddressPinsOutput = (addressBusConfig == 0xFFFF);

// Single pins
bool rasIsOutput = (config >> 35) & 1;
bool wrIsInput = ((config >> 38) & 1) == 0;
bool testIsOutput = (config >> 28) & 1;
```

## Notes

- **Direct Port Access**: Every function reads or writes the port registers of the ATmega2560 itself, without `pinMode()`, `digitalWrite()` or `digitalRead()`.
- **Static Inline Functions**: All functions are `static inline`. Most are one or two port register accesses; the two state packers, `getStateData()` and `getStateConfigData()`, read the ports of both buses and the thirteen other pins.
- **Usually Expanded in Place**: The compiler expands most calls where they stand. It is free not to: in the build of the ComprehensiveModel1 example, `readTEST()` is a function that is called. Code that depends on the exact length of a cycle has to be checked in the compiled sketch.
- **Not Always Atomic**: MUX, WR*, OUT*, SYS_RES*, INT_ACK*, INT*, TEST* and WAIT* are on ports H, J and L of the ATmega2560, where setting one pin takes three instructions: read the port, change one bit, write the port back. An interrupt function that changes another pin of the same port in between loses its change. The refresh interrupt of `Model1` does not touch those ports; an interrupt function of your own that uses this class can.

## Example

### Basic Signal Control

```cpp
#include <Model1.h>
#include <Model1LowLevel.h>

void setup()
{
    Serial.begin(115200);

    // Runs at reset: switch the Arduino on, then the Model I, and press reset once the Model I runs (PinMapping.md#power-order)
    // Every bus pin becomes an input; TEST*, WAIT* and INT* become inputs with their pull-ups on, so they rest high
    Model1.begin();

    // Reading never needs the bus. WR is an input here and shows what the Model I does.
    uint8_t wrState = Model1LowLevel::readWR();
    if (wrState == HIGH)
    {
        Serial.println(F("WR signal is high"));
    }

    // Driving a bus signal is only safe while this board holds the bus
    if (!Model1.activateTestSignal())
    {
        Serial.println(F("The bus was not taken; attach a logger to see why"));
        return;
    }

    // RAS is now an output, written high
    noInterrupts();                       // No interrupt may stretch the pulse
    Model1LowLevel::writeRAS(LOW);        // Write RAS low ...
    delayMicroseconds(2);
    Model1LowLevel::writeRAS(HIGH);       // ... and high again: one RAS-only (refresh) cycle
    interrupts();

    Model1.deactivateTestSignal();        // RAS is an input again
}

void loop()
{
}
```

### Memory Address/Data Bus Control

Use `Model1.readMemory()` and `Model1.writeMemory()` unless you need a cycle of your own: they run the cycle below and refuse to run when the bus has not been taken. The two functions here bypass that check. They use the signal order of `Model1.writeMemory()` and `Model1.readMemory()` (RAS, then RD or WR, MUX and CAS), and they must only be called between `Model1.activateTestSignal()` and `Model1.deactivateTestSignal()`.

```cpp
#include <Model1.h>
#include <Model1LowLevel.h>

void writeToMemory(uint16_t address, uint8_t data)
{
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
    Model1LowLevel::writeDataBus(0x00);         // Latch cleared: no pull-up on the next read

    SREG = oldSREG;
}

uint8_t readFromMemory(uint16_t address)
{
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

void setup()
{
    Serial.begin(115200);

    // Runs at reset: switch the Arduino on, then the Model I, and press reset once the Model I runs (PinMapping.md#power-order)
    Model1.begin();

    // Take the bus, do the work, release the bus. Nothing slow in between:
    // with the default begin() the Model I's RAM is not refreshed while TEST* is active.
    if (!Model1.activateTestSignal())
    {
        Serial.println(F("The bus was not taken; attach a logger to see why"));
        return;
    }
    uint8_t before = readFromMemory(0x3C00);    // First cell of the video RAM
    writeToMemory(0x3C00, 0x2A);
    uint8_t after = readFromMemory(0x3C00);
    writeToMemory(0x3C00, before);              // Put the old value back
    Model1.deactivateTestSignal();

    Serial.print(F("Was 0x"));
    Serial.print(before, HEX);
    Serial.print(F(", read back 0x"));
    Serial.println(after, HEX);
}

void loop()
{
}
```

The waits use `delayMicroseconds(2)`. Do not shorten them to `delayMicroseconds(1)`: on a 16 MHz board that call returns immediately, and the Arduino build can inline it away completely, which leaves no wait at all. `Model1` itself uses shorter, cycle-counted waits. This sample has not been timed on a Model I.

### Configuration Checking

```cpp
#include <Model1.h>
#include <Model1LowLevel.h>

void printDirection(const __FlashStringHelper *name, uint8_t config)
{
    Serial.print(name);
    Serial.println(config == OUTPUT ? F(": OUTPUT") : F(": INPUT"));
}

void printPinConfigurations()
{
    Serial.println(F("Pin Configuration Status:"));

    // Check individual pin configurations
    printDirection(F("RAS"), Model1LowLevel::configReadRAS());
    printDirection(F("CAS"), Model1LowLevel::configReadCAS());
    printDirection(F("WR"), Model1LowLevel::configReadWR());

    // Check bus configurations: one bit per pin, 1 for an output
    Serial.print(F("Address Bus Config: 0x"));
    Serial.println(Model1LowLevel::configReadAddressBus(), HEX);

    Serial.print(F("Data Bus Config: 0x"));
    Serial.println(Model1LowLevel::configReadDataBus(), HEX);
}

void setup()
{
    Serial.begin(115200);

    // Runs at reset: switch the Arduino on, then the Model I, and press reset once the Model I runs (PinMapping.md#power-order)
    Model1.begin();

    printPinConfigurations();       // Every bus pin is an input

    Model1.activateTestSignal();
    printPinConfigurations();       // RAS, CAS, WR and the address bus are outputs
    Model1.deactivateTestSignal();
}

void loop()
{
}
```

## See Also

- [Model1](Model1.md) - takes the bus, runs whole memory and I/O cycles and refuses them while the bus is not taken
- [Pin Mapping](PinMapping.md) - the Arduino pin and the edge connector pin of every signal, and the Mega peripherals that share them
- [TEST Signal Modification](TESTMod.md) - a flaw in how the Model I hands over its bus, and the hardware fix for it
- [Troubleshooting](Troubleshooting.md) - what to check when the Model I does not answer, and what each log line means
