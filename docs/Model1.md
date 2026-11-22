# Model1 Class

The `Model1` class provides the main interface for interacting with the TRS-80 Model I system bus. It enables:

- Taking control of the bus with the `*TEST` signal.
- Reading and writing memory and I/O.
- Managing DRAM refresh.
- Triggering interrupts.
- Controlling the WAIT signal.
- Logging system state.

> WARNING: **Important:** Only one `Model1` instance should be active at a time, as the class manages exclusive control.

## Table of Contents

- [Constructor](#constructor)
- [Initialization](#initialization)
- [Loggers](#loggers)
- [Memory Refresh](#memory-refresh)
- [Address Space Checks](#address-space-checks)
- [Memory Access](#memory-access)
- [I/O Access](#io-access)
- [System Updates](#system-updates)
- [System Signals](#system-signals)
- [Interrupt Control](#interrupt-control)
- [TEST Signal Control](#test-signal-control)
- [WAIT Signal Control](#wait-signal-control)
- [State Reporting](#state-reporting)
- [Memory Display](#memory-display)
- [Version Info](#version-info)
- [Example Workflow](#example-workflow)
- [Notes](#notes)

## Constructor

- **`Model1()`** - Creates a new Model1 instance

## Initialization

- **`void begin(int refreshTimer = -1)`** - Initializes hardware pins and optional memory refresh
- **`void end()`** - Releases the bus, the TEST*, WAIT* and INT* signals and the refresh timer

## Initialization

- **`void begin(int refreshTimer = -1)`** - Initializes hardware pins and optional memory refresh
- **`void end()`** - Releases the bus, the TEST*, WAIT* and INT* signals and the refresh timer

The `begin()` method initializes hardware pins and optional memory refresh:

- `refreshTimer`:
  - `-1`: No DRAM refresh. This is the default.
  - `1`: Timer 1 refresh.
  - `2`: Timer 2 refresh.

If you setup a refresh timer here, make sure to provide the timer interrupt function:

```cpp
// For Timer 2 use TIMER2_COMPA_vect, otherwise TIMER1_COMPA_vect
ISR(TIMER2_COMPA_vect)
{
    // Trigger a refresh to happen
    Model1.nextUpdate();
}
```

Without that function the timer interrupt has no handler. As soon as refresh starts, which is at the first `activateTestSignal()`, the program jumps back to its start with the interrupt still switched on, and the interrupt fires again before `setup()` is reached. The sketch hangs, with the TEST signal still active, until the board is reset.

If a logger was set before `begin()`, `begin(1)` and `begin(2)` log one warning that names the interrupt function the sketch has to define and the M1Shield LED channels that lose PWM to the timer. See [Refresh Timers, PWM and the RGB LED](#refresh-timers-pwm-and-the-rgb-led).

You most likely never will need `end()`.

`end()` leaves nothing asserted and nothing driven. It releases the bus if the TEST signal is active, deasserts WAIT* and INT*, and makes TEST*, WAIT* and INT* inputs again, as they were before `begin()`. If `begin(1)` or `begin(2)` selected a refresh timer, its interrupt is switched off and the timer is put back into the configuration the Arduino core gives it (8-bit phase-correct PWM at a prescaler of 64), so `analogWrite()` works on its pins again. After `end()`, `activateTestSignal()` is refused until `begin()` has been called again.

`begin()` can be called again at any time, for example to select another refresh timer. It does what `end()` does first: a bus that is still taken is released in the right order, and the earlier timer selection does not survive.

`begin()` configures the pins listed in the [Pin Mapping](PinMapping.md). Several of them are also the Mega's Serial1, Serial2 and Serial3 pins, so those serial ports cannot be used together with this library.

### DRAM Refresh While the TEST Signal Is Active

WARNING: **With the default `begin()` the Model I's dynamic RAM is not refreshed while the TEST signal is active.**

While the TEST signal is active, the Arduino drives RAS*, so the only refresh cycles the Model I's RAM gets are the ones this library produces:

- After `begin(1)` or `begin(2)`, `activateTestSignal()` switches the timer interrupt on and `deactivateTestSignal()` switches it off again. Every interrupt has to call `Model1.nextUpdate()`, as shown above, which refreshes one of the 128 rows. The timer is set to one interrupt every 5.625 microseconds, which takes it through all 128 rows in 0.72 ms.
- After `begin()` or `begin(-1)` the library produces no refresh cycles at all. If a logger is set, the first `activateTestSignal()` after such a `begin()` logs one warning about it.

Dynamic RAM has to be refreshed every few milliseconds (typically every 2 ms for the Model I's RAM). If the TEST signal stays active for longer than that without refresh, the RAM contents can no longer be relied on.

What to do:

- If the RAM contents have to survive, or the TEST signal stays active for more than a short burst of accesses, call `begin(1)` or `begin(2)` and provide the matching interrupt function.
- Otherwise keep the default, but call `deactivateTestSignal()` as soon as the accesses are done. Do not print to `Serial`, wait, or handle user input while the TEST signal is active: collect the data first, release the bus, then process it.

### Refresh Timers, PWM and the RGB LED

A refresh timer counts up to the value in its compare register, OCR1A for Timer 1 or OCR2A for Timer 2, and raises its interrupt there. That value is the refresh period. The timer's pins are no longer free for PWM:

| Refresh timer | Its PWM pins on the Mega 2560 | On the M1Shield                                  |
| ------------- | ----------------------------- | ------------------------------------------------ |
| Timer 1       | 11 (OC1A), 12 (OC1B)          | Green and red channel of the RGB LED             |
| Timer 2       | 10 (OC2A), 9 (OC2B)           | Blue channel of the RGB LED, display chip select |

- `analogWrite()` with a value from 1 to 254 on pin 11 (Timer 1) or pin 10 (Timer 2) writes that compare register: refresh gets slower, or the interrupt comes so often that the sketch stalls. On pin 12 or pin 9 it leaves the period alone, but there is no PWM to be had from a timer that runs refresh.
- `M1Shield.setLEDColor()` takes this into account. It asks `getRefreshTimer()` and switches the LED channels of a selected timer on and off instead of using PWM; the other channels keep PWM. See [LED Intensity and the Model1 Refresh Timers](M1Shield.md#led-intensity-and-the-model1-refresh-timers).
- Do not call `analogWrite()` on these pins yourself while a refresh timer is selected. `activateMemoryRefresh()` sets the timer up again whenever refresh starts, so the damage ends there, but refresh that is already running stays disturbed until then.
- The Arduino `tone()` function runs on Timer 2 on the Mega and brings its own `TIMER2_COMPA_vect` function. A sketch that uses `begin(2)` and calls `tone()` does not link ("multiple definition of `__vector_13`"). With `begin(1)` the two do not meet.
- The M1Shield buzzer is not affected: `buzzerOn()`, `buzzerOff()` and `buzz()` switch pin 4, which belongs to Timer 0, and do not use `tone()`.

## Loggers

- **`void setLogger(ILogger &logger)`** - Sets the logger used for errors and warnings
- **`ILogger* getLogger()`** - Get the logger that was set, `nullptr` when there is none

This is often useful for debugging as it tells what went wrong.

The logger set here covers the whole hardware stack: a `Video`, `ROM`, `Keyboard` or `Cassette` object without a logger of its own logs to this one. A logger set on such an object with its own `setLogger()` wins for that object.

## Memory Refresh

- **`void activateMemoryRefresh()`** - Enable DRAM memory refresh cycles
- **`void deactivateMemoryRefresh()`** - Disable DRAM memory refresh cycles
- **`int getRefreshTimer()`** - Get the refresh timer selected in `begin()`: `1` or `2`, `-1` for none
- **`bool isMemoryRefreshActive()`** - Check if memory refresh cycles are running

`activateMemoryRefresh()` needs a refresh timer selected with `begin(1)` or `begin(2)`. Without one nothing would refresh, so it logs a warning and the state keeps reporting refresh as off.

`activateMemoryRefresh()` sets the timer up again every time, mode and period included, before it switches the interrupt on. `activateTestSignal()` starts refresh through it.

`getRefreshTimer()` reports the selection, not whether refresh is running: it is `1` or `2` from `begin(1)` or `begin(2)` until `end()` or the next `begin()`.

`isMemoryRefreshActive()` reports whether refresh is running: `true` from `activateMemoryRefresh()`, which `activateTestSignal()` calls when a timer is selected, until `deactivateMemoryRefresh()`, `deactivateTestSignal()` or `end()`. Without a refresh timer it is always `false`.

## Address Space Checks

Convenience methods for determining memory regions:

- **`bool isROMAddress(uint16_t address) const`** - Check if address is in ROM space
- **`bool isUnusedAddress(uint16_t address) const`** - Check if address is in unused space
- **`bool isMemoryMappedIOAddress(uint16_t address) const`** - Check if address is memory-mapped I/O
- **`bool isKeyboardAddress(uint16_t address) const`** - Check if address is keyboard I/O
- **`bool isVideoAddress(uint16_t address) const`** - Check if address is video RAM
- **`bool isSystemAddress(uint16_t address) const`** - Check if address is system space
- **`bool isLowerMemoryAddress(uint16_t address) const`** - Check if address is in lower memory
- **`bool isHigherMemoryAddress(uint16_t address) const`** - Check if address is in higher memory

Example:

```cpp
if (Model1.isVideoAddress(M1_VIDEO_START)) {
  // Handle video RAM
}
```

### Memory Map Constants

Every address lies in exactly one of the eight ranges. Their bounds have names in `M1MemoryMap.h`, which `Model1.h` includes, so a sketch that includes `Model1.h` can use them:

| Method                      | Range         | First Address               | Last Address              |
| --------------------------- | ------------- | --------------------------- | ------------------------- |
| `isROMAddress()`            | 0x0000-0x2FFF | `M1_ROM_START`              | `M1_ROM_END`              |
| `isUnusedAddress()`         | 0x3000-0x37DF | `M1_UNUSED_START`           | `M1_UNUSED_END`           |
| `isMemoryMappedIOAddress()` | 0x37E0-0x37FF | `M1_MEMORY_MAPPED_IO_START` | `M1_MEMORY_MAPPED_IO_END` |
| `isKeyboardAddress()`       | 0x3800-0x3BFF | `M1_KEYBOARD_START`         | `M1_KEYBOARD_END`         |
| `isVideoAddress()`          | 0x3C00-0x3FFF | `M1_VIDEO_START`            | `M1_VIDEO_END`            |
| `isSystemAddress()`         | 0x4000-0x41FF | `M1_SYSTEM_START`           | `M1_SYSTEM_END`           |
| `isLowerMemoryAddress()`    | 0x4200-0x7FFF | `M1_LOWER_RAM_START`        | `M1_LOWER_RAM_END`        |
| `isHigherMemoryAddress()`   | 0x8000-0xFFFF | `M1_HIGHER_RAM_START`       | `M1_HIGHER_RAM_END`       |

The other names in that file:

| Constant               | Value  | Meaning                                                                                              |
| ---------------------- | ------ | ---------------------------------------------------------------------------------------------------- |
| `M1_ROM_LENGTH`        | 0x1000 | Length of each of ROM A, B and C (4 KB), and the distance from the start of one ROM to the next      |
| `M1_ROM_D_START`       | 0x3000 | First address of the optional ROM D                                                                  |
| `M1_ROM_D_LENGTH`      | 0x0400 | Length of the optional ROM D (1 KB)                                                                  |
| `M1_KEYBOARD_ALL_ROWS` | 0x38FF | Address that reads all eight keyboard rows at once. Row n alone is at `M1_KEYBOARD_START + (1 << n)` |
| `M1_VIDEO_COLS`        | 64     | Character cells in a row of the screen                                                               |
| `M1_VIDEO_ROWS`        | 16     | Rows on the screen                                                                                   |
| `M1_RAM_START`         | 0x4000 | First address of RAM. The same address as `M1_SYSTEM_START`                                          |

All of them are `constexpr`, so they also work as array sizes and in `static_assert`:

```cpp
uint8_t screen[M1_VIDEO_COLS * M1_VIDEO_ROWS]; // 1024 bytes, one per character cell

for (uint16_t i = 0; i < sizeof(screen); i++) {
  screen[i] = Model1.readMemory(M1_VIDEO_START + i);
}
```

**ROM D is optional.** `isROMAddress()` covers ROM A, B and C. A fourth ROM, ROM D at 0x3000-0x33FF, is not fitted in every Model I, so its addresses belong to the unused range: for them `isUnusedAddress()` is `true` and `isROMAddress()` is `false`. The [`ROM`](ROM.md) class reads that range as ROM 3 all the same.

## Memory Access

**Note:** These require the bus to be active [`activateTestSignal`](#test-signal-control).

### Read Memory

- **`uint8_t readMemory(uint16_t address)`** - Read single byte from memory
- **`uint8_t* readMemory(uint16_t address, uint16_t length)`** - Read block from memory (heap-allocated buffer)

_(Remember to `free()` the buffer returned by block read. It returns `nullptr`, after one error in the log, when the bus is not mutable.)_

### Write Memory

- **`void writeMemory(uint16_t address, uint8_t data)`** - Write single byte to memory
- **`void writeMemory(uint16_t address, const uint8_t* data, uint16_t length)`** - Write block to memory
- **`void writeMemory(uint16_t address, const uint8_t* data, uint16_t length, uint16_t offset)`** - Write block with offset
- **`void copyMemory(uint16_t sourceAddress, uint16_t destinationAddress, uint16_t length)`** - Copy memory between addresses
- **`void fillMemory(uint8_t fillData, uint16_t address, uint16_t length)`** - Fill memory with a byte
- **`void fillMemory(const uint8_t* fillData, uint16_t length, uint16_t address, uint16_t lengthInBytes)`** - Fill `lengthInBytes` bytes from `address` by repeating a `length`-byte pattern

`copyMemory()` copies overlapping ranges correctly in both directions: when the destination starts inside the source range, it copies from the last byte down. Addresses wrap at 0xFFFF. The one copy it refuses, with an error in the log, is a range longer than half the address space that overlaps itself at both ends.

## I/O Access

**Note:** These also require the bus to be [active](#test-signal-control).

- **`uint8_t readIO(uint8_t address)`** - Read from I/O port
- **`void writeIO(uint8_t address, uint8_t data)`** - Write to I/O port

## System Updates

- **`void nextUpdate()`** - Trigger the next system update cycle (used in refresh timer interrupts)

## System Signals

- **`bool readSystemResetSignal() const`** - Returns true if the system reset signal (SYS_RES) is active
- **`bool readInterruptAcknowledgeSignal() const`** - Returns true if the CPU has acknowledged an interrupt request
- **`bool isPowered()`** - Returns true if the DETECT_5V line (Arduino pin 17) reads HIGH

These functions can be used for monitoring the CPU state without taking over the bus.

### Power Detection

`isPowered()` reads Arduino pin 17 (PH0; `PIN_DETECT_5V_ON` on `PIN_DETECT_5V_PORT` in `src/port_config.h`). The M1Shield wires that pin straight to edge pin 39 (net `DETECT_5V`), where a Model I supplies +5V while it is switched on, if its board revision has +5V on that pin at all. The pin is only ever read: the library never makes it an output and does not switch on its pull-up. The query needs neither `begin()` nor the TEST signal.

What the answer tells you depends on the machine and on the wiring:

| Setup                                                         | Pin 17   | `isPowered()`                         |
| ------------------------------------------------------------- | -------- | ------------------------------------- |
| M1Shield, Model I with +5V on edge pin 39, switched on        | HIGH     | `true`                                |
| The same Model I, switched off                                | LOW      | `false`                               |
| M1Shield, Model I with ground on edge pin 39                  | LOW      | `false`, also while it is switched on |
| M1Shield that is not plugged into a Model I, or direct wiring | Floating | Not defined, it can be either         |

So `true` is a sign of a running Model I only on a machine that supplies +5V on edge pin 39, connected through the shield. [Pin Mapping](PinMapping.md#power-and-ground) lists what is known about pin 39 on the different board revisions. The levels in the table follow from the shield's schematic and have not yet been measured on a Model I.

```cpp
if (!Model1.isPowered()) {
  Serial.println(F("Switch the Model I on first"));
}
```

`activateTestSignal()` reads the line as well. See [TEST Signal Control](#test-signal-control).

## Interrupt Control

- **`bool triggerInterrupt(uint8_t interrupt, uint16_t timeoutPolls = 1000)`** - Request an interrupt and answer its acknowledge with a byte
- **`void activateInterruptRequestSignal()`** - Manually activate the interrupt request signal
- **`void deactivateInterruptRequestSignal()`** - Manually deactivate the interrupt request signal
- **`bool hasActiveInterruptRequestSignal()`** - Check if the interrupt request signal (INT*) is currently active

`hasActiveInterruptRequestSignal()` reads the level of the INT* line, as `hasActiveTestSignal()` does for TEST*: it is `true` between `activateInterruptRequestSignal()` and `deactivateInterruptRequestSignal()`. Before `begin()` and after `end()` the pin is an input and the query reports what the Model I holds on the line.

`triggerInterrupt()` asserts INT*, waits for the CPU to acknowledge on INT_ACK*, puts `interrupt` on the data bus and releases INT* again. It returns `true` if the CPU acknowledged within the timeout.

- **The timeout is a number of polls, not a time.** `timeoutPolls` is how often INT_ACK* is read before the call gives up. One poll takes about 0.75 microseconds on the 16 MHz Mega, so the default of 1000 waits for about 0.75 ms.
- **The TEST signal must not be active.** TEST* holds the CPU off the bus, where it cannot acknowledge anything. With TEST* active the call is refused: it logs one error and returns `false` without asserting INT*.
- **The CPU must have interrupts enabled.** The Z80 acknowledges a request only after an `EI` instruction, and only between two instructions.
- **What `interrupt` means depends on the interrupt mode of the CPU.** In mode 0 the CPU executes the byte as an instruction (`0xFF` is `RST 38H`). In mode 1 it ignores the byte and calls 0x0038. In mode 2 the byte is the low half of the address of an entry in the vector table.

_When using manual control, you have to manage the interrupt identifier yourself._

### Known Limitation of triggerInterrupt()

`triggerInterrupt()` has not been seen to work on hardware. The ComprehensiveModel1 example calls it with the TEST signal released and gets a timeout for every byte it tries. The cause has not been established. What is still to be checked on a Model I:

- Whether the CPU had interrupts enabled when the request was made.
- Whether a poll sees the acknowledge at all. By the Z80 timing diagram INT_ACK* is low for about one and a half clock periods, which is about 0.85 microseconds at the Model I's 1.77 MHz and close to the time between two polls.
- Whether the byte is on the data bus in time. It gets there more than a microsecond after the poll that saw the acknowledge.

## TEST Signal Control

Controls whether the Arduino takes control of the bus.

- **`void activateTestSignal()`** - Take control of the bus and make it mutable
- **`void deactivateTestSignal()`** - Release control back to the CPU
- **`bool hasActiveTestSignal()`** - Check if TEST signal is currently active
- **`bool isMutable()`** - Check if the bus was taken with `activateTestSignal()` and can be driven

`activateTestSignal()` needs `begin()` first. Before `begin()`, and after `end()`, the TEST* pin is an input and cannot assert the signal, so the call is refused: it logs one error, drives no bus line and the bus stays immutable.

WARNING: While the TEST signal is active, the Model I's dynamic RAM is only refreshed if `begin(1)` or `begin(2)` selected a refresh timer. With the default `begin()` it is not, so release the bus again quickly. See [DRAM Refresh While the TEST Signal Is Active](#dram-refresh-while-the-test-signal-is-active).

`activateTestSignal()` does not check that the Model I is switched on, because it cannot tell on every setup. When a logger is set and the DETECT_5V line reads LOW ([`isPowered()`](#power-detection) is `false`), it logs one warning, once after each `begin()`, and then takes the bus exactly as it does otherwise. Driving the bus of a Model I that is switched off feeds current into it through its inputs, so test `isPowered()` yourself and hold back where your setup makes the answer reliable.

## WAIT Signal Control

Controls whether the CPU is held in a wait state.

- **`void activateWaitSignal()`** - Put CPU in wait state
- **`void deactivateWaitSignal()`** - Release CPU from wait state
- **`bool hasActiveWaitSignal()`** - Check if the WAIT signal is currently active

`hasActiveWaitSignal()` reads the level of the WAIT* line: it is `true` between `activateWaitSignal()` and `deactivateWaitSignal()`. Before `begin()` and after `end()` the pin is an input and the query reports what the Model I holds on the line.

## State Reporting

- **`char* getState() const`** - Get current state string (heap-allocated)
- **`void logState()`** - Log the current state using the configured logger, as several lines that each fit a log line
- **`uint64_t getStateData()`** - Get packed state data for efficient access (delegates to Model1LowLevel)
- **`uint64_t getStateConfigData()`** - Get packed configuration state data for pin directions (delegates to Model1LowLevel)

### State Data Implementation Notes

Both `getStateData()` and `getStateConfigData()` functions delegate to their respective `Model1LowLevel` implementations to ensure consistency and make Model1LowLevel the authoritative source for low-level state access.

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

### Usage Examples

```cpp
// Get complete system state
uint64_t state = model1.getStateData();

// Extract individual components using bit shifts
uint16_t address = (state >> 48) & 0xFFFF;
uint8_t data = (state >> 40) & 0xFF;
uint8_t memoryControls = (state >> 32) & 0xFF;
uint8_t systemSignals = (state >> 24) & 0xFF;

// Extract specific signals
bool rasActive = (state >> 39) & 1;
bool casActive = (state >> 38) & 1;
bool readActive = (state >> 36) & 1;
bool writeActive = (state >> 35) & 1;
bool waitActive = (state >> 27) & 1;

// Use with byte pointers for direct access
uint8_t* stateBytes = (uint8_t*)&state;
uint16_t addressFromBytes = (stateBytes[7] << 8) | stateBytes[6];  // Big-endian
uint8_t dataFromBytes = stateBytes[5];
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

### Configuration Data Usage Examples

```cpp
// Get complete pin configuration state
uint64_t configState = model1.getStateConfigData();

// Extract bus configurations
uint16_t addressBusConfig = (configState >> 48) & 0xFFFF;
uint8_t dataBusConfig = (configState >> 40) & 0xFF;

// Check specific pin configurations
bool rasIsOutput = (configState >> 39) & 1;  // 1 = OUTPUT, 0 = INPUT
bool wrIsInput = !((configState >> 35) & 1); // Inverted check for INPUT

// Check if entire address bus is configured as output
bool allAddressPinsOutput = (addressBusConfig == 0xFFFF);

// Combined state and configuration analysis
uint64_t state = model1.getStateData();
uint64_t config = model1.getStateConfigData();

// Only read signals from pins configured as inputs
if (!((config >> 39) & 1)) {  // RAS is configured as INPUT
    bool rasState = (state >> 39) & 1;
    // Process RAS input state...
}
```

## Memory Display

- **`bool printMemoryContents(uint16_t start, uint16_t length, PRINT_STYLE style = BOTH, bool relative = false, uint16_t bytesPerLine = 32)`** - Print memory contents to the logger set with `setLogger()`
- **`bool printMemoryContents(Print &output, uint16_t start, uint16_t length, PRINT_STYLE style = BOTH, bool relative = false, uint16_t bytesPerLine = 32)`** - Print memory contents to specified output stream

Both return `false` and print nothing when the bus is not mutable; one error is logged.

The first form prints through the logger and nowhere else: without a logger it prints nothing and returns `false`. To print to `Serial`, a file or a screen, use the second form, for example `Model1.printMemoryContents(Serial, 0x3C00, 1024)`.

PRINT_STYLE options:

- `ASCII` - ASCII representation only
- `HEXADECIMAL` - Hexadecimal values only
- `BOTH` - Both hex and ASCII (default)

## Version Info

- **`uint8_t getVersionMajor()`** - Get major version number
- **`uint8_t getVersionMinor()`** - Get minor version number
- **`uint8_t getVersionRevision()`** - Get revision number
- **`char* getVersion() const`** - Get version string (heap-allocated)

The same numbers are available at compile time from `M1Version.h`, which `Model1.h` and `M1Shield.h` include:

- **`M1_VERSION_MAJOR`**, **`M1_VERSION_MINOR`**, **`M1_VERSION_REVISION`** - The three parts
- **`M1_VERSION`** - One comparable number: major x 10000 + minor x 100 + revision

```cpp
#if M1_VERSION < 20000
#error "This sketch needs library version 2.0.0 or later"
#endif
```

## Example Workflow

```cpp
#include <Model1.h>

// Refreshes the Model I's RAM while the TEST signal is active (Timer 2)
ISR(TIMER2_COMPA_vect) {
  Model1.nextUpdate();
}

void setup() {
  Serial.begin(115200);

  // Timer 2 refresh: this sketch prints while it holds the bus, which takes
  // far longer than the RAM can go without refresh
  Model1.begin(2);

  // Take control of the bus
  Model1.activateTestSignal();

  // Read the first 256 bytes of ROM
  for (uint16_t i = 0x0000; i < 0x0100; i++) {
    uint8_t val = Model1.readMemory(i);
    Serial.print("0x");
    Serial.print(i, HEX);
    Serial.print(": ");
    Serial.println(val, HEX);
  }

  // Release control
  Model1.deactivateTestSignal();
}

void loop() {
}
```

## Notes

- Always call `activateTestSignal()` before memory or I/O operations.
- Remember to `free()` buffers returned by `readMemory()` block operations.
- Use proper timer interrupt handlers when enabling memory refresh.
- With the default `begin()` there is no memory refresh while the TEST signal is active. Use `begin(1)` or `begin(2)`, or release the bus again quickly. See [DRAM Refresh While the TEST Signal Is Active](#dram-refresh-while-the-test-signal-is-active).

## Dumping Memory to SD Card

```cpp
bool dumpMemoryToSD(uint16_t address, uint32_t length, const char *filename);
bool dumpMemoryToSD(uint16_t address, uint32_t length, String filename);
bool dumpMemoryToSDF(uint16_t address, uint32_t length, const __FlashStringHelper *filename);
```

Writes `length` bytes starting at `address` to a file as raw binary, reading in
64-byte chunks so the whole region is never held in RAM at once. `length` can
be up to 65536 (`0x10000`), the whole address space. A file that already exists
is replaced, so the file always holds exactly the dumped region. Returns
`false` if the bus is not mutable, the card cannot be initialised, the old file
cannot be removed, a read fails, or a write is short. The bus is checked first:
a dump that is refused because the bus is not mutable logs one error and leaves
an existing file as it is.

The file name is taken as a C-string, as an Arduino `String` or, with
`dumpMemoryToSDF()`, as a FlashString:
`Model1.dumpMemoryToSDF(0x3C00, 1024, F("video.bin"))`. The SD library needs
the name in RAM, so the FlashString form copies it to the heap for the length
of the call.

```cpp
Model1.activateTestSignal();
Model1.dumpMemoryToSD(0x3C00, 1024, "video.bin");  // Video RAM
Model1.dumpMemoryToSD(0x0000, 0x10000, "all.bin"); // The whole address space
Model1.deactivateTestSignal();
```

A dump keeps the TEST signal active for as long as the card takes to write. When the range includes RAM, initialize with `begin(1)` or `begin(2)`, or the RAM is not refreshed while it is being read. See [DRAM Refresh While the TEST Signal Is Active](#dram-refresh-while-the-test-signal-is-active).
