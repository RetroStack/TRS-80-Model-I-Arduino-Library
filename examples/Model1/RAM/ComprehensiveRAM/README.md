# ComprehensiveRAM Example

Tests video memory and RAM of the Model I with fill patterns, a walking bit, a hex dump, access timings and a 30-second stability test, with DRAM refresh on Timer 2 and a `SerialLogger` attached to `Model1`.

## What You'll Learn

- How to probe a memory region for RAM
- How to fill a range with a pattern and count the addresses that do not read it back
- How to find the data bit an error is on
- How to time memory access
- How to save a range before a test and restore it afterwards, in a buffer that `readMemory()` allocates or in an array of the sketch that `readMemory()` fills

## What It Does

`loop()` repeats five demonstrations. Each one activates the TEST signal, saves the range it overwrites, tests, restores the range and releases the bus.

1. **Memory map**: probes the first byte of three regions (video memory at 0x3C00, RAM at 0x4000 and RAM at 0x7000) by writing 0x55 and reading it back. The ROM line below the table is fixed text; the ROM is not read.
2. **Pattern tests**: fills 1024 bytes at 0x4000 with each of eight bytes (0x00, 0xFF, 0x55, 0xAA, 0x33, 0xCC, 0x0F, 0xF0) and verifies them, then does the same on 64 bytes with a single bit set, for each of the 8 bits.
3. **Region analysis**: for each region prints its first 32 bytes with `Model1.printMemoryContents()`, 8 to a line, as hex and text, then writes alternating 0x55 and 0xAA to its first 256 bytes and verifies them. On errors it prints how many fell on each data bit. The copy of those 256 bytes is an array on the stack, filled by `Model1.readMemory(address, buffer, length)`, so nothing is allocated; the pattern, performance and stability tests keep their copy in the buffer that `readMemory(address, length)` allocates.
4. **Performance**: times 1024 single-byte writes and reads at 0x4000.
5. **Stability**: writes a pattern to 512 bytes at 0x4000 and verifies it once a second for 30 seconds, with the bus held and the refresh interrupt running. It reports every 5 seconds and stops at the first error.

The tests on video memory show on the Model I screen until the range is restored.

```cpp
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
```

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I with 16 KB of RAM (0x4000 to 0x7FFF) that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch takes the bus all the same, and the library logs a warning that pin 17 reads low: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs.

While the TEST signal is active the Model I's CPU is held off the bus; the longest stretch is the 30-second stability test. The sketch calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the library refreshes the Model I's dynamic RAM in that time. Every test writes back the range it overwrote. That keeps the RAM as it was, not the Model I running: without the [TEST modification](../../../../docs/TESTMod.md) each take of the bus can catch the CPU in the middle of an access and crash or reset the machine, and the sketch takes the bus five times in each pass.

## Sample Output

`N` and `NN` stand for values that depend on the machine, `cccccccc` for the eight bytes of a dump line as text, a byte outside 32 to 126 as a dot. The other lines are those of a run without errors. The line about pin 17 at the top is that of a start in the Power Order, with the Model I still off: the sketch waits until pin 17 reads HIGH, and 2 seconds more, before it goes on. The `[WARN]` line is the notice of `Model1.begin(2)` about its refresh timer, which `setLogger()` passes on; it is not a fault. The `[DBUG]` lines come with each take-over and release of the bus.

```
Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on
[WARN] Model1: begin(): timer 2 runs memory refresh; its ISR(TIMER2_COMPA_vect) has to call Model1.nextUpdate(), and the M1Shield LED switches blue on and off without PWM
=== Comprehensive RAM Example ===
Advanced memory testing and analysis

--- TRS-80 Model I Memory Map Analysis ---
[DBUG] Model1: activateTestSignal(): taking the bus
Memory Region Analysis:
Address Range | Size    | Type       | Status
--------------|---------|------------|--------
0x3C00-0x3FFF |  1024 B | Video RAM  | R/W
0x4000-0x6FFF | 12288 B | RAM @4000  | R/W
0x7000-0x7FFF |  4096 B | RAM @7000  | R/W
ROM Regions (Read-Only):
0x0000-0x2FFF |   12 KB | System ROM | R/O
[DBUG] Model1: deactivateTestSignal(): bus released
--- Advanced Memory Tests ---
[DBUG] Model1: activateTestSignal(): taking the bus
Testing memory patterns:
Pattern All 0s (0x00): PASS
Pattern All 1s (0xFF): PASS
Pattern 0101 (0x55): PASS
Pattern 1010 (0xAA): PASS
Pattern 0011 (0x33): PASS
Pattern 1100 (0xCC): PASS
Pattern 0000/1111 (0x0F): PASS
Pattern 1111/0000 (0xF0): PASS
Walking bit test:
Walking bit 0 (0x01): PASS
...
Walking bit 7 (0x80): PASS
[DBUG] Model1: deactivateTestSignal(): bus released
--- Memory Region Analysis ---
[DBUG] Model1: activateTestSignal(): taking the bus
Analyzing Video RAM:
Memory sample (first 32 bytes):
3C00: NN NN NN NN NN NN NN NN  |cccccccc|
3C08: NN NN NN NN NN NN NN NN  |cccccccc|
3C10: NN NN NN NN NN NN NN NN  |cccccccc|
3C18: NN NN NN NN NN NN NN NN  |cccccccc|
Quick test (256 bytes): PASS
Analyzing RAM @4000:
...
Analyzing RAM @7000:
...
[DBUG] Model1: deactivateTestSignal(): bus released
--- Memory Performance Analysis ---
[DBUG] Model1: activateTestSignal(): taking the bus
Write performance: N.NN us/byte
Read performance: N.NN us/byte
Total bandwidth: N bytes/second
[DBUG] Model1: deactivateTestSignal(): bus released
--- Long-Term Stability Test ---
[DBUG] Model1: activateTestSignal(): taking the bus
Writing test pattern and monitoring for 30 seconds...
Time: 5 s, Errors: 0
Time: 10 s, Errors: 0
...
Time: 30 s, Errors: 0
Stability test complete
[DBUG] Model1: deactivateTestSignal(): bus released
```

A failed pattern prints `FAIL - N errors`, a region that does not read back 0x55 prints `ERROR`, and the stability test prints `Data corruption detected - refresh may be failing` and stops.

## See Also

- [SimpleRAM](../SimpleRAM/README.md): the same idea with three short tests
- [Model1](../../../../docs/Model1.md): memory access and DRAM refresh while the TEST signal is active
- [TEST Signal Fix](../../../../docs/TESTMod.md): what taking the bus can do to a running Model I
- [RAM examples](../README.md)
