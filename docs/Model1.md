# Model1

`Model1` is the interface to the TRS-80 Model I system bus. It is a global object that the library defines; a sketch includes `Model1.h` and uses it. It takes control of the bus with the TEST* signal, reads and writes memory and I/O, manages DRAM refresh, triggers interrupts, controls the WAIT* signal and logs the system state.

## Table of Contents

- [Global Instance](#global-instance)
- [Initialization](#initialization)
  - [DRAM Refresh While the TEST Signal Is Active](#dram-refresh-while-the-test-signal-is-active)
  - [Refresh Timers, PWM and the RGB LED](#refresh-timers-pwm-and-the-rgb-led)
- [Loggers](#loggers)
- [Memory Refresh](#memory-refresh)
- [Address Space Checks](#address-space-checks)
  - [Memory Map Constants](#memory-map-constants)
- [Memory Access](#memory-access)
  - [Read Memory](#read-memory)
  - [Write Memory](#write-memory)
- [I/O Access](#io-access)
- [System Updates](#system-updates)
- [System Signals](#system-signals)
  - [Power Detection](#power-detection)
- [Interrupt Control](#interrupt-control)
  - [Known Limitation of triggerInterrupt()](#known-limitation-of-triggerinterrupt)
- [TEST Signal Control](#test-signal-control)
- [WAIT Signal Control](#wait-signal-control)
- [State Reporting](#state-reporting)
  - [Text Helpers](#text-helpers)
- [Memory Display](#memory-display)
- [Dumping Memory to SD Card](#dumping-memory-to-sd-card)
- [Version Info](#version-info)
- [Notes](#notes)
  - [Bus Cycle Timing](#bus-cycle-timing)
- [Example](#example)
- [See Also](#see-also)

## Global Instance

`Model1` is the one object of the class `Model1Class`. The library defines it and `Model1.h` declares it (`extern Model1Class Model1;`), so every method on this page is called as `Model1.begin()`, `Model1.readMemory(...)` and so on. Do not create a second `Model1Class` object: both would drive the same pins, and each would keep its own record of whether the bus is taken.

## Initialization

- **`void begin(int refreshTimer = -1)`** - Initializes hardware pins and optional memory refresh
- **`void end()`** - Releases the bus, the TEST*, WAIT* and INT* signals and the refresh timer

The `begin()` method initializes hardware pins and optional memory refresh:

- `refreshTimer`:
  - `-1`: No DRAM refresh. This is the default.
  - `1`: Timer 1 refresh.
  - `2`: Timer 2 refresh.
  - Any other value counts as `-1` and is a warning in the log.

After `begin()` the address bus, the data bus and RAS*, CAS*, MUX, RD*, WR*, IN* and OUT* are inputs, SYS_RES* and INT_ACK* are inputs, and INT*, TEST* and WAIT* are inputs with their pull-ups on, which hold them at high, their inactive level. This board makes one of the three an output only to assert it, driving it low, and never drives one high: another device may pull the same line low. RAS*, CAS*, RD*, WR*, IN* and OUT* have their pull-ups on: they rest high, which is their idle level, and do not float while `activateTestSignal()` waits for the Model I to let go of them. Nothing on the bus is driven until `activateTestSignal()`.

If you setup a refresh timer here, make sure to provide the timer interrupt function:

```cpp
// For Timer 2 use TIMER2_COMPA_vect, otherwise TIMER1_COMPA_vect
ISR(TIMER2_COMPA_vect)
{
    // Trigger a refresh to happen
    Model1.nextUpdate();
}
```

Without that function the timer interrupt would have no handler: at the first refresh, which is at the first `activateTestSignal()`, the program would jump back to its start with the interrupt still switched on and hang there, with the TEST* signal still active, until the board is reset. So `begin(1)` and `begin(2)` look the function up in the interrupt vector table of the sketch first. Without it they select no refresh timer, as `begin()` does, and log one error: `Model1: begin(): timer 2 has no ISR(TIMER2_COMPA_vect); define one that calls Model1.nextUpdate(); memory refresh is disabled`. `getRefreshTimer()` then returns `-1`. A function that does not call `Model1.nextUpdate()` cannot be told from one that does: with it the timer runs and nothing is refreshed.

With the function there, `begin(1)` and `begin(2)` log one warning that names it, says that it has to call `Model1.nextUpdate()`, and names the M1Shield LED channels that lose PWM to the timer. See [Refresh Timers, PWM and the RGB LED](#refresh-timers-pwm-and-the-rgb-led). The warnings of `begin()` go to the logger that is set. When none is set yet, they are kept and `setLogger()` logs them, so the two calls can come in either order.

`begin()` switches the pull-ups of INT*, TEST* and WAIT* on, waits 50 microseconds and reads the three lines. A line that still reads low is held low by another device, or the Model I is off, and `begin()` names it in one warning: `Model1: begin(): read low on the pull-up: TEST* WAIT*; held low by another device, or the Model I is off`. The line stays low as long as that device holds it. A sketch that starts before the Model I is switched on, as in the [Power Order](PinMapping.md#power-order), gets the warning for all three lines.

You most likely never will need `end()`.

`end()` leaves nothing asserted and nothing driven. It releases the bus if the TEST* signal is active, deasserts WAIT* and INT*, and makes TEST*, WAIT*, INT*, SYS_RES* and INT_ACK* inputs without pull-up, as they were before `begin()`. It clears the latches of the strobes and of both buses as well, so that every bus pin is an input without pull-up. If `begin(1)` or `begin(2)` selected a refresh timer, its interrupt is switched off and the timer is put back into the configuration the Arduino core gives it (8-bit phase-correct PWM at a prescaler of 64), so `analogWrite()` works on its pins again. After `end()`, every call that asserts TEST*, WAIT* or INT* is refused until `begin()` has been called again.

`begin()` can be called again at any time, for example to select another refresh timer. It does what `end()` does first: a bus that is still taken is released in the right order, and the earlier timer selection does not survive. With a logger set, it logs what that `end()` logs, as [Loggers](#loggers) says.

`begin()` configures the pins listed in the [Pin Mapping](PinMapping.md). Several of them are also the Mega's Serial1, Serial2 and Serial3 pins, so those serial ports cannot be used together with this library. With a logger set, `begin()` reads whether the transmitter or the receiver of each of the three is on, and logs one warning for each port that is started, such as `Model1: begin(): Serial1 is started, and its pins 18 and 19 carry IN* and RD*; call Serial1.end()`. It changes no pin. Without a logger the ports are not read; `setLogger()` reads them when it is called after `begin()`, and warns of each port that is started then.

### DRAM Refresh While the TEST Signal Is Active

> **Warning:** With the default `begin()` the Model I's dynamic RAM is not refreshed while the TEST* signal is active.

While the TEST* signal is active, the Arduino drives RAS*, so the only refresh cycles the Model I's RAM gets are the ones this library produces:

- After `begin(1)` or `begin(2)`, `activateTestSignal()` switches the timer interrupt on and `deactivateTestSignal()` switches it off again. Every interrupt has to call `Model1.nextUpdate()`, as shown above, which refreshes one of the 128 rows. The timer is set to one interrupt every 5.625 microseconds, which takes it through all 128 rows in 0.72 ms.
- After `begin()` or `begin(-1)` the library produces no refresh cycles at all. If a logger is set that takes warnings, the first `activateTestSignal()` after such a `begin()` logs one warning about it.

While it runs, the refresh takes most of the processor. Its interrupt takes 71 processor cycles, from the moment it is taken to its return, and comes every 90 cycles: it takes about 80 % of the processor while TEST* is held, and the sketch runs at about a fifth of its speed until `deactivateTestSignal()`. The 71 cycles are counted in the compiled code of the examples, not measured; a [bench check](../extras/bench/README.md#speed-of-the-sketch-under-refresh-and-how-long-ram-lasts-without-it) is owed.

Dynamic RAM has to be refreshed every few milliseconds (typically every 2 ms for the Model I's RAM). If the TEST* signal stays active for longer than that without refresh, the RAM contents can no longer be relied on. How long the RAM of a given Model I really holds its contents has not been measured for this library.

What to do:

- If the RAM contents have to survive, or the TEST* signal stays active for more than a short burst of accesses, call `begin(1)` or `begin(2)` and provide the matching interrupt function.
- Otherwise keep the default, but call `deactivateTestSignal()` as soon as the accesses are done. Do not print to `Serial`, wait, or handle user input while the TEST* signal is active: collect the data first, release the bus, then process it.
- A sketch that holds the bus without refresh on purpose has to expect the Model I's RAM to lose its contents. The cassette examples do that, because the refresh interrupt would stretch their tones. Reset the Model I afterwards.

### Refresh Timers, PWM and the RGB LED

A refresh timer counts up to the value in its compare register, OCR1A for Timer 1 or OCR2A for Timer 2, and raises its interrupt there. That value is the refresh period. The timer's pins are no longer free for PWM:

| Refresh timer | Its PWM pins on the Mega 2560 | On the M1Shield                                  |
| ------------- | ----------------------------- | ------------------------------------------------ |
| Timer 1       | 11 (OC1A), 12 (OC1B)          | Green and red channel of the RGB LED             |
| Timer 2       | 10 (OC2A), 9 (OC2B)           | Blue channel of the RGB LED, display chip select |

- `analogWrite()` with a value from 1 to 254 on pin 11 (Timer 1) or pin 10 (Timer 2) writes that compare register: refresh gets slower, or the interrupt comes so often that the sketch stalls. On pin 12 or pin 9 it leaves the period alone, but there is no PWM to be had from a timer that runs refresh.
- `M1Shield.setLEDColor()` takes this into account. It asks `getRefreshTimer()` and switches the LED channels of a selected timer on and off instead of using PWM; the other channels keep PWM. See [LED Intensity and the Model1 Refresh Timers](M1Shield.md#led-intensity-and-the-model1-refresh-timers).
- Do not call `analogWrite()` on these pins yourself while a refresh timer is selected. `activateMemoryRefresh()` sets the timer up again whenever refresh starts, so the damage ends there, but refresh that is already running stays disturbed until then.
- The Arduino `tone()` function runs on Timer 2 on the Mega and brings its own `TIMER2_COMPA_vect` function. A sketch that uses `begin(2)` and calls `tone()` does not link ("multiple definition of `__vector_13`", [Troubleshooting](Troubleshooting.md#multiple-definition-of-__vector_13)). With `begin(1)` the two do not meet.
- The M1Shield buzzer is not affected: `buzzerOn()`, `buzzerOff()` and `buzz()` switch pin 4, which belongs to Timer 0, and do not use `tone()`.

## Loggers

- **`void setLogger(ILogger &logger)`** - Sets the logger used for errors, warnings and the state
- **`ILogger *getLogger() const`** - Get the logger that was set, `nullptr` when there is none

Without a logger nothing is logged; a method that returns a value still reports a refusal through it. With a logger, each refusal says why: a bus that is not mutable, for example, is one error line that names the method that met it, `Model1: readMemory(): bus is not mutable; call Model1.activateTestSignal() first`. A method that leaves the access to another one is refused under the name of that one: `fillMemory()` as `writeMemory()`. `setLogger()` also logs the warnings an earlier `begin()` could not log.

No bus cycle logs while it runs: a cycle has interrupts off, and a log line would hold up the refresh interrupt for milliseconds. A cycle goes by the record this class keeps of the direction of each bus, not by the direction registers. `deactivateTestSignal()` has one error for a cycle that found the address bus not writable and left it undriven; through this class it does not come, as a bus is always writable where a cycle drives it, and a write cycle makes the data bus writable itself. A direction changed with `Model1LowLevel` is not in that record and goes undetected: see [Taking the Bus First](Model1LowLevel.md#taking-the-bus-first).

At the debug level the interface says when it changes hands, in one line each: `activateTestSignal()` before TEST* goes low, as `Model1: activateTestSignal(): taking the bus`; `deactivateTestSignal()` once TEST* is released and the Model I has its bus back; and `end()` once every line is released, after a `begin()` only. Each is logged outside the take-over and the release, so that it holds neither the Model I nor the refresh up. A first `begin()` logs no such line, whether a logger is set or not. A `begin()` that follows an earlier one starts with `end()` and logs what that `end()` logs: the release of a bus that was still taken, and `Model1: end(): every line released`.

The logger set here covers the whole hardware stack: a `Video`, `ROM`, `Keyboard` or `Cassette` object without a logger of its own logs to this one. A logger set on such an object with its own `setLogger()` wins for that object.

## Memory Refresh

- **`bool activateMemoryRefresh()`** - Enable DRAM memory refresh cycles; `false` when refused
- **`void deactivateMemoryRefresh()`** - Disable DRAM memory refresh cycles
- **`int getRefreshTimer() const`** - Get the refresh timer selected in `begin()`: `1` or `2`, `-1` for none
- **`bool isMemoryRefreshActive() const`** - Check if memory refresh cycles are running

A sketch rarely calls the first two: `activateTestSignal()` starts refresh and `deactivateTestSignal()` stops it when a timer is selected.

`activateMemoryRefresh()` needs the bus. While the bus is not mutable it is refused: it logs one error, `Model1: activateMemoryRefresh(): bus is not mutable; call Model1.activateTestSignal() first`, returns `false`, and the state keeps reporting refresh as off. The refresh interrupt puts row addresses on the address bus and pulses RAS*; while the Model I owns the bus those pins are inputs, so the interrupt would refresh nothing and take most of the processor time. A sketch needs the call only to start refresh again after it stopped it with `deactivateMemoryRefresh()` while it holds the bus.

`activateMemoryRefresh()` also needs a refresh timer selected with `begin(1)` or `begin(2)`. Without one nothing would refresh, so it logs an error, returns `false`, and the state keeps reporting refresh as off.

`activateMemoryRefresh()` sets the timer up again every time, mode and period included, before it switches the interrupt on. `activateTestSignal()` starts refresh through it.

`getRefreshTimer()` reports the selection, not whether refresh is running: it is `1` or `2` from `begin(1)` or `begin(2)` until `end()` or the next `begin()`.

`isMemoryRefreshActive()` reports whether refresh is running: `true` from an `activateMemoryRefresh()` that was not refused, which `activateTestSignal()` calls when a timer is selected, until `deactivateMemoryRefresh()`, `deactivateTestSignal()` or `end()`. Without a refresh timer it is always `false`.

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

**Note:** These require the bus to be mutable: call [`activateTestSignal()`](#test-signal-control) first. While the bus is not mutable every method here is refused: it logs one error, runs no bus cycle and returns the value named below.

### Read Memory

- **`uint8_t readMemory(uint16_t address)`** - Read single byte from memory; `0` when refused
- **`uint8_t *readMemory(uint16_t address, uint16_t length)`** - Read block from memory into a new buffer; `nullptr` when refused
- **`bool readMemory(uint16_t address, uint8_t *buffer, uint16_t length)`** - Read block from memory into a buffer of the caller; `false` when refused

The single-byte read cannot tell a refusal from a byte that is 0. Where that matters, test [`isMutable()`](#test-signal-control) before reading.

The first block read allocates `length` bytes with `malloc()`, and the caller has to `free()` them. It returns `nullptr` when the bus is not mutable or the buffer cannot be allocated, each after one error in the log, and for a `length` of 0, after a warning. The error about the buffer is logged only while 800 bytes are free between the heap and the stack, and counted otherwise: see the [ILogger notes](ILogger.md#notes).

```cpp
uint8_t *row = Model1.readMemory(M1_VIDEO_START, M1_VIDEO_COLS); // The first row of the screen
if (row) {
  for (uint8_t i = 0; i < M1_VIDEO_COLS; i++) {
    Serial.print(row[i], HEX);
    Serial.print(' ');
  }
  free(row);
}
```

The block read into a buffer of the caller allocates nothing: `buffer` has to hold `length` bytes, and it can be an array on the stack or a global one. The bus is checked once for the whole block, as above. It returns `true` when the bytes were read and `false` when the bus is not mutable, after one error in the log, and leaves `buffer` as it was then. A null `buffer` is refused with an error, `Model1: readMemory(): buffer is null`, and a `length` of 0 is a warning and returns `true`, before the bus is checked.

```cpp
uint8_t row[M1_VIDEO_COLS];
if (Model1.readMemory(M1_VIDEO_START, row, sizeof(row))) { // The first row of the screen
  Serial.print(row[0], HEX);
}
```

**The I/O registers at 0x37E0 to 0x37FF.** On a Model I with an Expansion Interface this range, the one `isMemoryMappedIOAddress()` names, holds registers and not memory: the interrupt latch at 0x37E0 and the floppy disk controller at 0x37EC to 0x37EF. Reading them can clear what they hold. A read of 0x37E0 acknowledges a pending clock interrupt, and a read of the status or the data register of the controller clears its interrupt or its data request. A read, a print, a copy or a dump that covers the range changes what the program of the Model I finds when it gets the bus back: a DOS that waits on the disk can miss an interrupt or lose a byte. Leave the range out unless it is meant. This follows from the data sheet of the FD1771 and was not tried on a machine.

### Write Memory

- **`bool writeMemory(uint16_t address, uint8_t data)`** - Write single byte to memory
- **`bool writeMemory(uint16_t address, const uint8_t *data, uint16_t length)`** - Write block to memory
- **`bool writeMemory(uint16_t address, const uint8_t *data, uint16_t length, uint16_t offset)`** - Write block that starts at `data[offset]`
- **`bool copyMemory(uint16_t sourceAddress, uint16_t destinationAddress, uint16_t length)`** - Copy memory between addresses
- **`bool fillMemory(uint8_t fillData, uint16_t address, uint16_t length)`** - Fill memory with a byte
- **`bool fillMemory(const uint8_t *fillData, uint16_t length, uint16_t address, uint16_t lengthInBytes)`** - Fill `lengthInBytes` bytes from `address` by repeating a `length`-byte pattern

Each returns `true` when it did what was asked and `false` when it was refused: the bus is not mutable, or `data` or `fillData` is null. A length of 0 is not a refusal: it is a warning in the log, nothing is written and the result is `true`, before the bus is checked. None of them reads back what it wrote, so `true` does not mean that the Model I took the byte: a write to ROM returns `true` as well.

In the block write with `offset`, the offset counts into the source buffer and not into the address: byte `data[offset + i]` goes to `address + i`, for `i` from 0 to `length - 1`.

`copyMemory()` copies overlapping ranges correctly in both directions: when the destination starts inside the source range, it copies from the last byte down. Addresses wrap at 0xFFFF. The one copy it refuses, with an error in the log, is a range longer than half the address space that overlaps itself at both ends. A copy onto itself, with the same source and destination, is a warning and returns `true`.

The pattern fill stops at `lengthInBytes`, so the last repetition of the pattern is cut where the region ends.

## I/O Access

**Note:** These also require the bus to be [mutable](#test-signal-control), and are refused in the same way while it is not.

- **`uint8_t readIO(uint8_t address)`** - Read from I/O port; `0` when refused
- **`bool writeIO(uint8_t address, uint8_t data)`** - Write to I/O port; `false` when refused

The port number goes out on A0 to A7, with A8 to A15 at zero. The [`Cassette`](Cassette.md) class uses these two for port 0xFF.

## System Updates

- **`void nextUpdate()`** - Refresh the next row of the Model I's dynamic RAM

`nextUpdate()` puts the next of the 128 row addresses on the address bus and pulses RAS* low. It is what the refresh interrupt function calls, as shown under [Initialization](#initialization). It checks nothing and logs nothing, to stay short: the library switches the interrupt on only while the bus is taken, and a sketch must not call it at any other time.

## System Signals

- **`bool readSystemResetSignal() const`** - Returns true while the system reset line (SYS_RES*) reads low, which is its active level
- **`bool readInterruptAcknowledgeSignal() const`** - Returns true while the interrupt acknowledge line (INT_ACK*) reads low
- **`bool isPowered() const`** - Returns true if the DETECT_5V line (Arduino pin 17) reads HIGH

These functions can be used for monitoring the CPU state without taking over the bus. Each reads the level of its pin at the moment of the call; this class never drives these three pins. By the timing diagram of the Z80 an acknowledge lasts about 0.85 microseconds on a Model I (not measured), so a sketch that polls `readInterruptAcknowledgeSignal()` will usually miss it. `triggerInterrupt()` polls in a tight loop for that reason.

### Power Detection

`isPowered()` reads Arduino pin 17 (PH0; `PIN_DETECT_5V_ON` on `PIN_DETECT_5V_PORT` in `src/port_config.h`). The M1Shield wires that pin straight to edge pin 39 (net `DETECT_5V`), where a Model I supplies +5V while it is switched on, if its board revision has +5V on that pin at all. The pin is only ever read: the library never makes it an output and does not switch on its pull-up. The query needs neither `begin()` nor the TEST* signal.

What the answer tells you depends on the machine and on the wiring:

| Setup                                                         | Pin 17   | `isPowered()`                         |
| ------------------------------------------------------------- | -------- | ------------------------------------- |
| M1Shield, Model I with +5V on edge pin 39, switched on        | HIGH     | `true`                                |
| The same Model I, switched off                                | LOW      | `false`                               |
| M1Shield, Model I with ground on edge pin 39                  | LOW      | `false`, also while it is switched on |
| M1Shield that is not plugged into a Model I, or direct wiring | Floating | Not defined, it can be either         |

So `true` is a sign of a running Model I only on a machine that supplies +5V on edge pin 39, connected through the shield. [Pin Mapping](PinMapping.md#power-and-ground) lists what is known about pin 39 on the different board revisions. The levels in the table follow from the shield's schematic and have not yet been measured on a Model I. Not measured either: whether the pull-ups the Arduino switches on in `begin()` can lift the line of a Model I that is switched off.

```cpp
if (!Model1.isPowered()) {
  Serial.println(F("Switch the Model I on, then reset the Arduino"));
}
```

`activateTestSignal()` reads the line as well. See [TEST Signal Control](#test-signal-control).

## Interrupt Control

- **`bool triggerInterrupt(uint8_t interrupt, uint16_t timeoutPolls = 1000)`** - Request an interrupt and answer its acknowledge with a byte
- **`bool activateInterruptRequestSignal()`** - Manually activate the interrupt request signal; `false` when refused
- **`void deactivateInterruptRequestSignal()`** - Manually deactivate the interrupt request signal
- **`bool hasActiveInterruptRequestSignal() const`** - Check if the INT* line is low, which is its active level

`hasActiveInterruptRequestSignal()` reads the level of the INT* line, as `hasActiveTestSignal()` does for TEST*: it is `true` between `activateInterruptRequestSignal()` and `deactivateInterruptRequestSignal()`, and also while another device pulls the line low, as a Model I that is switched off does. Before `begin()` and after `end()` the query reports what the Model I holds on the line.

`activateInterruptRequestSignal()` and `triggerInterrupt()` need `begin()` first. Before `begin()`, and after `end()`, this board has not taken the INT* pin over, so the call is refused: it logs one error, `Model1: triggerInterrupt(): not initialized; call begin() first` with the name of the method, and both return `false`, `triggerInterrupt()` without polling. Otherwise `activateInterruptRequestSignal()` returns `true`: this board asserts INT*, also when it already did.

`activateInterruptRequestSignal()` asserts INT*: it writes the latch of the pin low and makes the pin an output, which drives the line low. `deactivateInterruptRequestSignal()` releases it: the pin becomes an input again, with its pull-up on. Neither does anything else. A call that finds the signal in the state it asks for, asserted or released by this board, changes nothing and is a warning in the log. A sketch that uses them has to watch INT_ACK* and answer with a byte on the data bus by itself, with [Model1LowLevel](Model1LowLevel.md). `triggerInterrupt()` does all of it.

`triggerInterrupt()` asserts INT*, waits for the CPU to acknowledge on INT_ACK* and answers: it puts `interrupt` on the data bus, releases INT* and makes the data bus pins inputs again as soon as INT_ACK* reads high, which is when the CPU has read the byte. It returns `true` if the CPU acknowledged within the timeout. Without an acknowledge it releases INT*, logs one error and returns `false`; the error names WAIT* when this board holds it.

- **The timeout is a number of polls, not a time.** `timeoutPolls` is how often INT_ACK* is read before the call gives up. One poll takes about 0.69 microseconds on the 16 MHz Mega (11 processor cycles, counted in the build of the ComprehensiveModel1 example, which passes a constant; a timeout that is computed while the sketch runs costs a few cycles more per poll), so the default of 1000 waits for about 0.7 ms. Interrupts are off for 5 of the 11 cycles and on between two polls, so `millis()` and the serial port keep running. An interrupt of the Arduino that falls into the wait makes it longer; the count stays the same.
- **The answer runs with interrupts off and leaves the bus in time.** The poll that sees the acknowledge leaves interrupts off until the data bus is released, so no interrupt of the Arduino can stretch the answer. Counted from the start of that poll in the compiled code: after 8 processor cycles (0.5 microseconds) the byte is in the port and the pins are outputs, after 13 the INT* pin is an input again, which ends the request, and one more poll of INT_ACK* follows. If INT_ACK* reads high there, the pins are inputs again after 19 cycles (1.19 microseconds), otherwise after 23 (1.44 microseconds), the most. Only then does INT* get its pull-up back, after 25 or 29 cycles: for 0.75 to 1 microsecond it has none, while the CPU ignores INT* until its program enables interrupts again. The CPU writes its return address to the stack soon after the acknowledge, and the data bus has to be free by then. Level II BASIC runs the CPU in interrupt mode 1, where the byte is not used: there the answer is only about leaving the bus in time.
- **The TEST* signal must not be active.** TEST* holds the CPU off the bus, where it cannot acknowledge anything. With TEST* active the call is refused: it logs one error and returns `false` without asserting INT*.
- **WAIT* must not be active.** A CPU held in a wait state does not end its instruction and so never acknowledges. The call is not refused: it times out, and when this board holds WAIT* its error says so, `Model1: triggerInterrupt(): no INT_ACK* within 1000 polls; WAIT* is active and holds the CPU`. This follows from the Z80 timing diagrams and has not been measured.
- **The CPU must have interrupts enabled.** The Z80 acknowledges a request only after an `EI` instruction, and only between two instructions.
- **What `interrupt` means depends on the interrupt mode of the CPU.** In mode 0 the CPU executes the byte as an instruction (`0xFF` is `RST 38H`). In mode 1 it ignores the byte and calls 0x0038. In mode 2 the byte is the low half of the address of an entry in the vector table.
- **An acknowledged request interrupts whatever the Model I is running.** What happens next is up to the code the CPU is sent to. Do not try it with a program on the Model I that you want to keep.

### Known Limitation of triggerInterrupt()

`triggerInterrupt()` has not yet been seen to be acknowledged on a real Model I. The ComprehensiveModel1 example requests six interrupts with the TEST* signal released and prints for each whether it was acknowledged or timed out; what it prints on a real machine is not known. Only a Model I can show:

- Whether its CPU has interrupts enabled at the time of the request, and which interrupt mode it is in. That depends on what the Model I is running.
- Whether a poll sees the acknowledge at all. By the Z80 timing diagram INT_ACK* is low for about one and a half clock periods, which is about 0.85 microseconds at the Model I's 1.77 MHz, against about 0.69 microseconds from one poll to the next.
- Whether the byte is on the data bus in time, and gone in time. The data bus is written and made an output only after a poll has seen the acknowledge, 0.5 microseconds after the start of that poll, and is released 1.19 or 1.44 microseconds after it. An acknowledge that begins just after a poll is seen one poll later, and then the byte can come after the CPU has read the bus; in interrupt mode 1 that does not matter.

## TEST Signal Control

Controls whether the Arduino takes control of the bus.

- **`bool activateTestSignal()`** - Take control of the bus and make it mutable; `false` when the bus is not taken
- **`void deactivateTestSignal()`** - Release control back to the CPU
- **`bool hasActiveTestSignal() const`** - Check if the TEST* line is low, which is its active level
- **`bool isMutable() const`** - Check if the bus was taken with `activateTestSignal()` and can be driven

`activateTestSignal()` asserts TEST*, as `activateInterruptRequestSignal()` asserts INT*, waits 5 microseconds for the Model I to let go of the bus and reads TEST* back. Only when it reads low does it make the address bus and the seven bus strobes outputs at their idle levels, make the data bus an input with its latches cleared, and mark the bus as mutable. With a refresh timer selected it then starts memory refresh. `deactivateTestSignal()` undoes this in the opposite order: refresh off, bus immutable, every bus pin an input, the latches of both buses cleared, TEST* released to its pull-up, 5 microseconds. [Taking the Bus First](Model1LowLevel.md#taking-the-bus-first) lists the steps one by one. An `activateTestSignal()` that finds TEST* already asserted by this board changes nothing. After an earlier call that took the bus it is a warning in the log. TEST* asserted through `Model1LowLevel` alone does not take the bus: the call logs one error, `Model1: activateTestSignal(): TEST* was asserted through Model1LowLevel and the bus is not taken; call deactivateTestSignal() first`, and `deactivateTestSignal()` releases that TEST*, so that the next `activateTestSignal()` takes the bus. A TEST* that still reads high after the 5 microseconds is driven high by another device, which the Model I does not let go of the bus for: the call releases TEST* again, logs one error, `Model1: activateTestSignal(): TEST* does not read low after 5 us, so another device drives it high; TEST* released, bus not taken`, and drives no bus line. The call returns `true` when the bus is taken, also by an earlier call, and `false` when it is not: it was refused, before `begin()`, while this board holds WAIT*, while a Model I that pin 17 reads as switched on holds SYS_RES* low, or while TEST* is asserted through `Model1LowLevel` alone, or TEST* did not read low.

`deactivateTestSignal()` releases the bus pins whatever TEST* reads, and before it logs anything. It stops refresh, makes the bus immutable and makes the seven strobes and every pin of both buses an input on each call, also a pin whose direction a sketch wrote through [Model1LowLevel](Model1LowLevel.md). The latches of both buses are cleared after that, so that no address or data pin keeps a pull-up. Only then does it look at TEST*: a TEST* that this board does not assert gets a warning in the log and is left alone.

The bus is mutable from `activateTestSignal()` to `deactivateTestSignal()` or `end()`. Every method of the library that reads or writes memory or I/O tests this first and is refused while it is `false`; `isMutable()` lets a sketch ask the same question without a refusal in the log.

`activateTestSignal()` needs `begin()` first. Before `begin()`, and after `end()`, this board has not taken TEST* and the bus pins over, so the call is refused: it logs one error, drives no bus line and the bus stays immutable. `deactivateTestSignal()` is refused with the same error there, after it has released the bus pins as on every call.

`activateTestSignal()` is also refused while this board holds the WAIT* signal active: it logs one error, `Model1: activateTestSignal(): WAIT* is active and the CPU cannot give up the bus; call deactivateWaitSignal() first`, leaves TEST* released and drives no bus line. [WAIT Signal Control](#wait-signal-control) has the reason.

`activateTestSignal()` is refused as well while the CPU of a Model I that is switched on is in reset: when pin 17 reads HIGH ([`isPowered()`](#power-detection) is `true`) and SYS_RES* reads LOW, it logs one error, `Model1: activateTestSignal(): SYS_RES* is active and the CPU is in reset; call it again once the Model I runs`, leaves TEST* released and drives no bus line. A CPU in reset gives the bus to nobody, and a Model I with the TEST modification keeps its buffers on until it does ([The Model I Has to Be Out of Reset](TESTMod.md#the-model-i-has-to-be-out-of-reset)). SYS_RES* is read last, right before TEST* is asserted, and only where pin 17 reads HIGH, so that a Model I that is off, whose SYS_RES* reads low as well, is not refused for it. Where pin 17 cannot tell, on a board revision with ground on edge pin 39 or with pin 17 not wired, SYS_RES* is not read. With direct wiring that brings pin 17 but not SYS_RES* (Mega pin 45), the open input floats and can refuse the bus at random: wire SYS_RES* as well.

> **Warning:** While the TEST* signal is active, the Model I's dynamic RAM is only refreshed if `begin(1)` or `begin(2)` selected a refresh timer. With the default `begin()` it is not, so release the bus again quickly. See [DRAM Refresh While the TEST Signal Is Active](#dram-refresh-while-the-test-signal-is-active).

`activateTestSignal()` does not refuse a Model I that pin 17 reads as switched off, because it cannot tell on every setup; it reads pin 17 for the reset check above only. When a logger is set that takes warnings and the DETECT_5V line reads LOW ([`isPowered()`](#power-detection) is `false`), it logs one warning, once after each `begin()`, and then takes the bus exactly as it does otherwise. Driving the bus of a Model I that is switched off feeds current into it through its inputs, so test `isPowered()` yourself and hold back where your setup makes the answer reliable.

Nor does `activateTestSignal()` refuse a TEST* or WAIT* line that another device holds low. When a logger is set that takes warnings and either line reads low on its pull-up before TEST* is asserted, the call reads it again after 50 microseconds, the time `begin()` gives the pull-ups, and logs one warning for the lines that still read low, once after each `begin()`: `Model1: activateTestSignal(): read low on the pull-up: TEST* WAIT*; held low by another device, or the Model I is off; TEST* is activated anyway`. Then it takes the bus as it does otherwise. A TEST* held low means that another device has asked for the bus; a WAIT* held low keeps the CPU in a wait state, in which a Model I with the TEST modification does not let go of its bus (see [WAIT Signal Control](#wait-signal-control)). A Model I that is switched off is expected to read low on both. Without a logger, or with one that is muted or drops warnings, the lines are not read, and the call takes no longer. Such a logger does not use up any of the three warnings: each comes at the first call after `begin()` whose logger takes it.

## WAIT Signal Control

Controls whether the CPU is held in a wait state.

- **`bool activateWaitSignal()`** - Put CPU in wait state; `false` when refused
- **`void deactivateWaitSignal()`** - Release CPU from wait state
- **`bool hasActiveWaitSignal() const`** - Check if the WAIT* line is low, which is its active level

`activateWaitSignal()` asserts WAIT* and `deactivateWaitSignal()` releases it to its pull-up, as the INT* calls do. Neither needs the TEST* signal. `activateWaitSignal()` needs `begin()` first: before `begin()`, and after `end()`, this board has not taken the WAIT* pin over, so the call is refused with one error in the log and returns `false`. Otherwise it returns `true`: this board asserts WAIT*, also when it already did. A call that finds the signal in the state it asks for, asserted or released by this board, changes nothing and is a warning in the log. By the Z80 manual a CPU that is held in a wait state runs no refresh cycles, so a long wait puts the contents of dynamic RAM at risk as a held bus does. This has not been measured on a Model I.

**Release WAIT* before you take the bus.** The order is `deactivateWaitSignal()` first, then `activateTestSignal()`. A Z80 answers a bus request at the end of a machine cycle, and a CPU that is held in a wait state does not end its cycle. A Model I with the [TEST modification](TESTMod.md#the-wait-signal-has-to-be-released-first) lets go of its bus only when the CPU has granted it, so it would go on driving the address and control lines while the Arduino starts to drive them as well. `activateTestSignal()` is therefore refused while this board holds WAIT* active, on every Model I: the library cannot tell which one has the modification. A WAIT* that another device holds low is not refused, as a Model I that is switched off reads low there as well; with a logger the call warns of it, as [TEST Signal Control](#test-signal-control) says. The other order is not refused: `activateWaitSignal()` while the bus is taken holds the CPU once the bus is given back, and WAIT* then has to be released before the bus can be taken again. All of this follows from the timing diagrams of the Z80 and the circuit of the modification; it has not been measured on a Model I.

`hasActiveWaitSignal()` reads the level of the WAIT* line, as `hasActiveTestSignal()` does for TEST*: it is `true` between `activateWaitSignal()` and `deactivateWaitSignal()`, and also while another device pulls the line low, as a Model I that is switched off does. Before `begin()` and after `end()` the pin is an input and the query reports what the Model I holds on the line.

## State Reporting

- **`char *getState() const`** - Get the current state as a new string; `nullptr` when there is no memory for it
- **`void logState() const`** - Log the current state to the logger, as several lines that each fit a log line
- **`uint64_t getStateData() const`** - Get the levels of the buses, of every control signal and of DETECT_5V, packed into 64 bits
- **`uint64_t getStateConfigData() const`** - Get the direction of every bus and control pin and of the DETECT_5V pin, packed into 64 bits

None of the four needs the TEST* signal or changes anything: they read the pins as they are.

`getState()` allocates 255 bytes with `malloc()`, and the caller has to `free()` them. The string names every signal with the direction of its pin (`o` for output, `i` for input) and its level, and each bus with the direction of its pins (`?` when they are not all the same), the direction this class has recorded for it (`w` or `r`) and its levels in binary:

```
Mut<T>, RfshEn<F>, RfshRow<  0>, RD<o>(1), WR<o>(1), IN<o>(1), OUT<o>(1), ADDR<o-w>(0000000000000000), DATA<i-r>(11111111), RAS<o>(1), CAS<o>(1), MUX<o>(0), SYS_RES<i>(1), INT_ACK<i>(1), INT<i>(1), TEST<o>(0), WAIT<i>(1), PWR<1>
```

`Mut` is [`isMutable()`](#test-signal-control), `RfshEn` is [`isMemoryRefreshActive()`](#memory-refresh), `RfshRow` is the row the next refresh cycle takes and `PWR` is the level of DETECT_5V, 1 when [`isPowered()`](#system-signals) is `true`. The levels shown are an example, not a recording.

`logState()` logs that string at the info level, cut between two fields into parts of up to 100 characters, each logged as one line that starts with `Model1: State: `. Without a logger, with a muted one or with one whose minimum level is above info it does nothing, and does not read the pins either.

```cpp
char *state = Model1.getState();
if (state) {
  Serial.println(state);
  free(state);
}
```

`getStateData()` and `getStateConfigData()` return what [`Model1LowLevel::getStateData()`](Model1LowLevel.md#state-data-functions) and `Model1LowLevel::getStateConfigData()` return; the bit layout is described there, once for both classes. In short: the address bus is in bits 63-48, the data bus in bits 47-40, one bit for each of the twelve control signals in bits 39-33 and 31-27, and DETECT_5V in bit 32. The bits of the first are the levels of the pins, so a signal that is active low reads 0 while it is asserted; the bits of the second are 1 for an output and 0 for an input.

```cpp
uint64_t state = Model1.getStateData();
uint16_t address = (state >> 48) & 0xFFFF;
uint8_t data = (state >> 40) & 0xFF;
bool testAsserted = ((state >> 28) & 1) == 0; // TEST* is bit 28 and active low
```

### Text Helpers

```cpp
char *uint8ToBinary(uint8_t value, char *buffer);
char *uint16ToBinary(uint16_t value, char *buffer);
char *uint8ToHex(uint8_t value, char *buffer);
char *uint16ToHex(uint16_t value, char *buffer);
char pinStatus(bool value);
char busStatus(uint8_t value);
char busStatus16(uint16_t value);
```

`Model1.h` brings these functions of `BusText.h` into every sketch: they need no include of their own, and the Model1 examples print their hex with them. `utils.h`, with `freeMemory()` and the helpers of the screens, is not among what `Model1.h` brings in.

Each of the four conversions writes into a buffer of the caller and returns it, or `nullptr` for a null buffer; nothing is allocated. `uint8ToHex()` writes two upper-case hex digits and needs 3 bytes, `uint16ToHex()` four and 5 bytes, `uint8ToBinary()` eight `0` and `1` digits and 9 bytes, `uint16ToBinary()` sixteen and 17 bytes. The most significant digit comes first, leading zeros are written, and the last byte is the terminating zero.

```cpp
char hex[3];
Serial.print(F("First byte of ROM A: 0x"));
Serial.println(uint8ToHex(Model1.readMemory(0x0000), hex));
```

`pinStatus()`, `busStatus()` and `busStatus16()` give the direction characters of [`getState()`](#state-reporting). `pinStatus()` gives `o` for `true`, an output, and `i` for `false`. `busStatus()` and `busStatus16()` take the direction register of an 8-bit or a 16-bit bus, one bit for each pin and set for an output, and give `o` when every pin is an output, `i` when every pin is an input and `?` for a mix of the two.

## Memory Display

- **`bool printMemoryContents(uint16_t start, uint16_t length, PRINT_STYLE style = BOTH, bool relative = false, uint16_t bytesPerLine = 32)`** - Print memory contents to the logger set with `setLogger()`
- **`bool printMemoryContents(Print &output, uint16_t start, uint16_t length, PRINT_STYLE style = BOTH, bool relative = false, uint16_t bytesPerLine = 32)`** - Print memory contents to specified output stream

Both print `length` bytes from `start` as a hex dump, one line per `bytesPerLine` bytes:

```
3C00: 48 45 4C 4C 4F 20 20 20  |HELLO   |
```

- `style` selects the columns, with the values of the `PRINT_STYLE` enum:
  - `ASCII` - The characters only; a byte outside 32 to 126 shows as a dot
  - `HEXADECIMAL` - The hexadecimal values only
  - `BOTH` - Hexadecimal values, then the characters between two bars (default)
- `relative` set to `true` starts the address column at `0000` instead of at `start`.
- `bytesPerLine` has to be 1 to 60. Any other value is an error in the log, and nothing is printed.

Both return `false` and print nothing when the bus is not mutable, when `bytesPerLine` is out of range or when there is no memory for a line; one error is logged, the one about memory only while 800 bytes are free between the heap and the stack, as the [ILogger notes](ILogger.md#notes) explain. A `length` of 0 is a warning, prints nothing and returns `true`, before the bus is checked.

The first form prints through the logger and nowhere else: without a logger it prints nothing and returns `false`. To print to `Serial`, a file or a screen, use the second form, for example `Model1.printMemoryContents(Serial, 0x3C00, 1024)`. Give that form `start` and `length` both: `printMemoryContents(Serial, 0)` does not compile. Before 2.2.0 the compiler took it for the logger form, with `Serial` as the start address 1 and the second number as the length.

A dump prints while the bus is held, and printing is slow: 1024 bytes in the default layout are about 4400 characters, which take about 0.4 seconds at 115200 baud. Use `begin(1)` or `begin(2)` for a dump of RAM. The 0.4 seconds are what the serial line needs. With a refresh timer the refresh takes about 80 % of the processor while the bus is held, as [DRAM Refresh While the TEST Signal Is Active](#dram-refresh-while-the-test-signal-is-active) says, and the dump can take longer; how much longer has not been measured.

## Dumping Memory to SD Card

```cpp
bool dumpMemoryToSD(uint16_t address, uint32_t length, const char *filename);
bool dumpMemoryToSD(uint16_t address, uint32_t length, String filename);
bool dumpMemoryToSDF(uint16_t address, uint32_t length, const __FlashStringHelper *filename);
```

**Needs `#include <SDCard.h>` in the sketch.** The include brings the SD library into the build, and the library compiles its SD code only into a sketch that has it. Without it the sketch does not link, and the error names `sketch_needs_include_SDCard_h_for_the_SD_card()` ([SDCard](SDCard.md#the-sd-library-in-a-build)).

Writes `length` bytes starting at `address` to a file as raw binary, reading in
64-byte chunks on the stack so the whole region is never held in RAM at once. `length` can
be 1 to 65536 (`0x10000`), the whole address space; a range that runs past
0xFFFF carries on at 0x0000. A file that already exists is replaced, so the
file always holds exactly the dumped region. Returns `false`, after one error
in the log, if the file name is null or empty, `length` is 0 or more than
65536, the bus is not mutable, the card cannot be mounted, the old file cannot
be removed, the new file cannot be opened, or a write is short. The bus is
checked before the card: a dump that is refused because the bus is not mutable
leaves an existing file as it is. A dump that fails later has already removed
the old file, and what it wrote up to then stays on the card.

`true` means that the SD library took every byte. The last block and the size
of the file reach the card only when the file is closed at the end of the call,
and the SD library reports nothing from that step: a card that is pulled or
fails in those last milliseconds can leave a file of size 0 although the call
returned `true`. Keep the card in until the call has returned.

The card is mounted again for every dump, through
[`SDCard.remount()`](SDCard.md), so a card that was swapped is no problem. When
that mount fails, the dump asks the card why with
[`SDCard.getStatus()`](SDCard.md#card-status), with a logger or without. A card
that answers is mounted by that question and the dump goes on, as after a blank
or an exFAT card, whose first block the SD library still holds. With no card in
the slot each of the two takes about two seconds, so the dump fails after about
four. The question also empties the block the SD library keeps: where a card was
pulled during a write and the card in the slot refuses that block, no card
mounts after it until reset ([Card Swaps](SDCard.md#card-swaps)), so put the
same card back first. The SD library opens 8.3 file names only (`video.bin`, not `screen_dump.bin`), and
only in a folder that exists. A file it does not open is logged as
`Model1: dumpMemoryToSD(): cannot open screen_dump.bin for writing (8.3 names only, in a folder that exists)`. A
dump of more than 4096 bytes logs its progress at the debug level after every
4096 bytes, and every dump logs one info line when it is done.

The file name is taken as a C-string, as an Arduino `String` or, with
`dumpMemoryToSDF()`, as a FlashString:
`Model1.dumpMemoryToSDF(0x3C00, 1024, F("video.bin"))`. The SD library needs
the name in RAM, so the FlashString form copies it to the heap for the length
of the call; without the heap for it the call returns `false` after an error
that says so. A `String` without text, as one that found no memory has, is
refused with `false` and the error `Model1: dumpMemoryToSD(): a String argument
has no text, as when it found no memory`, a line about a failed allocation, which is skipped and counted while less than 800 bytes are free between the heap and the stack ([ILogger](ILogger.md#notes)).

```cpp
Model1.activateTestSignal();
Model1.dumpMemoryToSD(0x3C00, 1024, "video.bin");  // Video RAM
Model1.dumpMemoryToSD(0x0000, 0x37E0, "low.bin");  // ROM and the unused range, up to the I/O registers
Model1.dumpMemoryToSD(0x3800, 0xC800, "high.bin"); // Keyboard, video and RAM, to the end of the address space
Model1.deactivateTestSignal();
```

The two last calls leave out the I/O registers at 0x37E0 to 0x37FF, whose flags a read clears: see [Read Memory](#read-memory). A dump keeps the TEST* signal active for as long as the card takes to write. When the range includes RAM, initialize with `begin(1)` or `begin(2)`, or the RAM is not refreshed while it is being read. See [DRAM Refresh While the TEST Signal Is Active](#dram-refresh-while-the-test-signal-is-active).

## Version Info

- **`uint8_t getVersionMajor() const`** - Get major version number
- **`uint8_t getVersionMinor() const`** - Get minor version number
- **`uint8_t getVersionRevision() const`** - Get revision number
- **`char *getVersion() const`** - Get the version as a new string such as `2.1.0`; `nullptr` when there is no memory for it

`getVersion()` allocates 12 bytes with `malloc()`, room for `255.255.255`, and the caller has to `free()` them. It copies `M1_VERSION_STRING` from flash into them, so it needs no formatter. The three numbers cost no memory.

The same numbers are available at compile time from `M1Version.h`, which `Model1.h` and `M1Shield.h` include:

- **`M1_VERSION_MAJOR`**, **`M1_VERSION_MINOR`**, **`M1_VERSION_REVISION`** - The three parts
- **`M1_VERSION`** - One comparable number: major x 10000 + minor x 100 + revision
- **`M1_VERSION_STRING`** - The version as a string literal such as `"2.1.0"`, made from the three parts by the compiler: `Serial.println(F(M1_VERSION_STRING))` prints it without a buffer

```cpp
#if M1_VERSION < 20100
#error "This sketch needs library version 2.1.0 or later"
#endif
```

## Notes

- Always call `activateTestSignal()` before memory or I/O operations.
- `free()` what the block `readMemory()` without a buffer, `getState()` and `getVersion()` return.
- A sketch that calls `begin(1)` or `begin(2)` has to define the matching interrupt function.
- With the default `begin()` there is no memory refresh while the TEST* signal is active. Use `begin(1)` or `begin(2)`, or release the bus again quickly. See [DRAM Refresh While the TEST Signal Is Active](#dram-refresh-while-the-test-signal-is-active).
- The pins and timers are those of the Arduino Mega 2560; the library does not compile for another board.

### Bus Cycle Timing

Every memory and I/O cycle runs with interrupts off and restores them when it is done, so a refresh interrupt that comes due waits for the end of the cycle. The waits inside the cycles, as they are in the compiled library (avr-gcc 7.3 with the Arduino build settings, 62.5 ns per processor cycle at 16 MHz):

| Where                                                                    | Wait         |
| ------------------------------------------------------------------------ | ------------ |
| Memory read: from CAS* low to the sample of the data bus                 | 1.75 us      |
| Memory write and I/O write: strobes low with the data on the bus         | 1.25 us      |
| I/O read: from CAS* low to the sample of the data bus                    | 1.25 us      |
| `activateTestSignal()` and `deactivateTestSignal()`: after TEST* changes | 5 us         |
| `triggerInterrupt()`: from the poll that sees INT_ACK* to D0-D7 inputs   | 1.19-1.44 us |

The numbers are counted from the instructions of the compiled code. Nothing here has been measured on a Model I with an oscilloscope, and the instructions that set and clear the strobes add a few processor cycles to each wait. An I/O read waits as long as a write holds its strobes; whether every device on a Model I answers within that time is not known.

## Example

```cpp
#include <Model1.h>

// Refreshes the Model I's RAM while the TEST* signal is active (Timer 2)
ISR(TIMER2_COMPA_vect)
{
    Model1.nextUpdate();
}

void setup()
{
    Serial.begin(115200);

    // Runs at reset: switch the Arduino on, then the Model I, and press reset once the Model I runs (PinMapping.md#power-order)
    // Timer 2 refresh: this sketch prints while it holds the bus, which takes
    // far longer than the RAM can go without refresh
    Model1.begin(2);

    // Take control of the bus
    if (!Model1.activateTestSignal())
    {
        Serial.println(F("The bus was not taken; attach a logger to see why"));
        return;
    }

    // Read the first 256 bytes of ROM
    for (uint16_t i = 0x0000; i < 0x0100; i++)
    {
        uint8_t val = Model1.readMemory(i);
        Serial.print(F("0x"));
        Serial.print(i, HEX);
        Serial.print(F(": "));
        Serial.println(val, HEX);
    }

    // Release control
    Model1.deactivateTestSignal();
}

void loop()
{
}
```

## See Also

- [Model1LowLevel](Model1LowLevel.md) - direct access to every pin, and the bit layout of the packed state
- [Video](Video.md), [Keyboard](Keyboard.md), [ROM](ROM.md) and [Cassette](Cassette.md) - the classes that use the bus through `Model1`
- [ILogger](ILogger.md) - the loggers that `setLogger()` takes
- [SDCard](SDCard.md) - the card the dumps are written to
- [M1Shield](M1Shield.md) - the shield, whose RGB LED shares its timers with memory refresh
- [Pin Mapping](PinMapping.md) - the Arduino pin and the edge connector pin of every signal
- [TEST Signal Modification](TESTMod.md) - a flaw in how the Model I hands over its bus, and the hardware fix for it
- [Troubleshooting](Troubleshooting.md) - what to check when the Model I does not answer, and what each log line means
