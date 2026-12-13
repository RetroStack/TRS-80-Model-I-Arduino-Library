# ComprehensiveModel1 Example

Probes the memory regions of the Model I, requests interrupts, switches the WAIT\* and TEST\* signals, prints the state of all lines and times memory and I/O access, with a `SerialLogger` attached to `Model1`.

## What You'll Learn

- How to probe an address for RAM without losing what it holds
- How `triggerInterrupt()` is called and how to tell a refused request from one that timed out
- How to switch WAIT\* and to release and take the bus again
- How to read the TEST\*, WAIT\* and SYS_RES\* lines
- How to get the levels and directions of all lines at once with `getStateData()` and `getStateConfigData()`, and how to read a pin through `Model1LowLevel` without driving it
- What a memory or I/O access through the library costs in time

## What It Does

`setup()` calls `Model1.begin(2)`, sets the logger and takes the bus. `loop()` repeats five demonstrations, 4 seconds apart:

1. **Advanced Memory Operations**: prints the memory map as fixed text, reads 0x0000, and probes 0x3C00, 0x4000 and 0x7000 by writing 0x55, reading it back and restoring the byte. It then times the write and the read of a 1024-byte block at 0x4000 and compares the two: the write once its test pattern is built, the read with the allocation of the buffer that `readMemory()` returns. The block's own contents are saved first and written back. Three buffers of 1 KB are allocated at once, 3 KB of the Mega's 8 KB of SRAM.
2. **Interrupt Operations**: see below.
3. **Advanced Bus Control**: activates WAIT\* for a second, reads the line back with `hasActiveWaitSignal()`, reads 0x3C00 and releases WAIT\*. The TEST signal is active all the while, so the CPU is off the bus, runs no machine cycles and does not look at WAIT\*: the line is asserted and does nothing to the CPU, and the read works because the bus is taken. A WAIT\* that holds a running CPU needs the bus given back, and [WAIT Signal Control](../../../../docs/Model1.md#wait-signal-control) says what that costs the Model I's RAM. Then it releases the bus for 100 microseconds and takes it again, five times, and reads 0x3C00 each time.
4. **System Diagnostics**: prints whether TEST\*, WAIT\* and SYS_RES\* are active, then the levels of all lines from `getStateData()` and their directions from `getStateConfigData()`, each as 16 hex digits laid out as [State Data Functions](../../../../docs/Model1LowLevel.md#state-data-functions) describes, and the levels of the TEST\* and WAIT\* pins from `Model1LowLevel::readTEST()` and `readWAIT()`. It reads 0x0000 and probes 0x3C00 and 0x4000. The sketch only reads through `Model1LowLevel`: that class has none of the checks of `Model1`, and a write through it could drive a line against the Model I.
5. **Performance Analysis**: times 1000 single-byte writes and reads at 0x4000, 1000 writes to I/O port 0x3F and 1000 reads of port 0x3E, and prints the average per operation. The timings include the share of the refresh interrupt.

Every probe and test puts back the byte or block it overwrote.

### Interrupt Operations

`reportInterrupt()` calls `Model1.triggerInterrupt()` with a timeout of 10000 polls and prints one of three results:

```cpp
    const bool testSignalActive = Model1.hasActiveTestSignal();

    unsigned long startTime = micros();
    bool acknowledged = Model1.triggerInterrupt(interrupt, INTERRUPT_TIMEOUT_POLLS);
    unsigned long responseTime = micros() - startTime;
```

- `REFUSED`: the TEST signal was active. The CPU is off the bus then and cannot acknowledge, so the library refuses the call and asserts nothing. The sketch makes one such request on purpose before it releases the TEST signal.
- `ACKNOWLEDGED`: the CPU answered on INT_ACK\* and was given the byte. The time printed is how long the call took.
- `TIMED OUT`: the CPU did not answer within the 10000 polls of INT_ACK\* that the sketch allows. The CPU acknowledges only while it has interrupts enabled.

The bytes offered are the Z80 restart instructions `RST 10H` to `RST 38H` (0xD7, 0xDF, 0xE7, 0xEF, 0xF7 and 0xFF). What the CPU does with the byte depends on its interrupt mode: in mode 0 it executes the byte, in mode 1 it ignores the byte and calls 0x0038, in mode 2 the byte is the low half of the address of an entry in the vector table.

**Not confirmed on a real Model I.** `triggerInterrupt()` has not yet been seen to be acknowledged on hardware; the open points are listed under "Known Limitation of triggerInterrupt()" in [Model1](../../../../docs/Model1.md). An acknowledged request interrupts whatever the Model I is running, and what happens next is up to the code the CPU is sent to: do not run this sketch with a program on the Model I that you want to keep.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- 16 KB of RAM (0x4000 to 0x7FFF) for the probe at 0x7000. On a 4 KB machine, whose RAM ends at 0x4FFF, that line is no verdict on the RAM.
- Serial Monitor at 115200 baud.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch takes the bus all the same, and the library logs a warning that pin 17 reads low: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs.

The sketch holds the TEST signal for most of the time it runs, which holds the Model I's CPU off the bus. It calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the library refreshes the Model I's dynamic RAM in that time. The CPU runs only during the interrupt requests and the five short releases of the bus.

## Sample Output

`N` and `NN` stand for values that depend on the machine. The lines in brackets, such as `[ERR ]`, are the library's, written by the logger. The interrupt lines are those of a run in which no request was acknowledged. The line about pin 17 at the top is that of a start in the Power Order, with the Model I still off: the sketch waits until pin 17 reads HIGH, and 2 seconds more, before it goes on. The `[WARN]` line is the notice of `Model1.begin(2)` about its refresh timer, which `setLogger()` passes on; it is not a fault. The `[DBUG]` lines come with each take-over and release of the bus. Each `Cycle N: ` is followed by the two `[DBUG]` lines of the release and the take-over before its `Read 0xNN`.

```
Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on
[WARN] Model1: begin(): timer 2 runs memory refresh; its ISR(TIMER2_COMPA_vect) has to call Model1.nextUpdate(), and the M1Shield LED switches blue on and off without PWM
[DBUG] Model1: activateTestSignal(): taking the bus
=== Comprehensive Model1 Example ===
Advanced hardware interface operations and diagnostics

--- Advanced Memory Operations ---
TRS-80 Model I Memory Map Analysis:
0x0000-0x2FFF: ROM (12 KB) - System BASIC
0x3C00-0x3FFF: Video RAM (1 KB)
0x4000-0x7FFF: RAM of a 16 KB machine

Testing ROM at 0x0000: Read 0xNN (ROM - read only)
Testing Video RAM at 0x3C00: R/W accessible
Testing RAM start at 0x4000: R/W accessible
Testing RAM 16K top at 0x7000: R/W accessible
Advanced block operations:
Block write (1024 bytes): N us (N bytes/second)
Block read (1024 bytes): N us (N bytes/second)
Data integrity: PASS
--- Interrupt Operations ---
Requesting an interrupt with the TEST signal active:
[ERR ] Model1: triggerInterrupt(): TEST* is active and the CPU cannot acknowledge; INT* not asserted
RST 38H (0xFF): REFUSED (the TEST signal is active)
[DBUG] Model1: deactivateTestSignal(): bus released
Requesting interrupts with the TEST signal released:
[ERR ] Model1: triggerInterrupt(): no INT_ACK* within 10000 polls
RST 10H (0xD7): TIMED OUT (no acknowledge within 10000 polls of INT_ACK*)
...
[ERR ] Model1: triggerInterrupt(): no INT_ACK* within 10000 polls
RST 38H (0xFF): TIMED OUT (no acknowledge within 10000 polls of INT_ACK*)
[DBUG] Model1: activateTestSignal(): taking the bus
--- Advanced Bus Control ---
Testing WAIT signal control:
Activating WAIT signal (no effect while TEST* holds the CPU off the bus)...
WAIT* read back: ACTIVE
Memory read with TEST* active: 0xNN
Deactivating WAIT signal...
Testing rapid bus control switching:
Cycle 1: [DBUG] Model1: deactivateTestSignal(): bus released
[DBUG] Model1: activateTestSignal(): taking the bus
Read 0xNN
...
Cycle 5: [DBUG] Model1: deactivateTestSignal(): bus released
[DBUG] Model1: activateTestSignal(): taking the bus
Read 0xNN
--- System Diagnostics ---
Current system state:
TEST signal: ACTIVE
Wait signal: INACTIVE
Reset signal: INACTIVE
Line levels: 0xNNNNNNNNNNNNNNNN
Line directions: 0xNNNNNNNNNNNNNNNN
TEST* pin: LOW, WAIT* pin: HIGH
Memory map verification:
ROM @ 0x0000: 0xNN (should be readable)
Video RAM test: PASS (R/W accessible)
RAM test (0x4000): PASS (R/W accessible)
--- Performance Analysis ---
Memory access timing analysis:
Single byte write (1000 ops): N.NN us/op
Single byte read (1000 ops): N.NN us/op
I/O operation timing:
I/O write (1000 ops): N.NN us/op
I/O read (1000 ops): N.NN us/op
Theoretical memory bandwidth: N bytes/second
```

An address that does not read back what was written prints `Access failed`, `FAIL (not writable)` or `Data integrity: FAIL`.

## See Also

- [SimpleModel1](../SimpleModel1/README.md): the memory calls on their own
- [Model1](../../../../docs/Model1.md): reference of the class, with the interrupt, TEST and WAIT sections
- [SerialLogger](../../../../docs/SerialLogger.md): the logger this sketch attaches
- [Model1 examples](../README.md)
