# SimpleRAM Example

Writes test values to the start of the Model I's RAM at 0x4000, reads them back and reports the result, with DRAM refresh on Timer 2.

## What You'll Learn

- How to select a refresh timer with `Model1.begin(2)` and provide its interrupt function
- How to take the bus for a test and release it afterwards
- How to write, read back and compare bytes
- How to keep what a test overwrites and put it back

## What It Does

`loop()` repeats three demonstrations, 3 seconds apart. Each one activates the TEST signal, keeps the bytes it is about to overwrite, runs its test, writes the bytes back and releases the bus.

1. **Basic memory operations**: writes 0xAA to 0x4000 and reads it back.
2. **DRAM refresh demonstration**: writes six bytes from 0x4000, waits 5 seconds with the bus still taken and compares each byte. The Timer 2 interrupt refreshes the RAM during the wait. It prints `Pattern kept for 5 seconds with refresh on` when every byte matches, and `Pattern lost within 5 seconds: refresh may not be working` otherwise. A kept pattern does not prove that the refresh runs: a dynamic RAM may hold its contents that long without it, and how long the RAM of a Model I does has not been measured ([bench check](../../../../extras/bench/README.md#speed-of-the-sketch-under-refresh-and-how-long-ram-lasts-without-it)). [ComprehensiveRAM](../ComprehensiveRAM/README.md) holds a pattern for 30 seconds.
3. **Simple memory test**: writes the low byte of the offset to each of 256 bytes from 0x4000, reads them back, prints the first 10 mismatches and the error count.

The interrupt function that the refresh timer needs:

```cpp
// Timer interrupt for DRAM refresh
ISR(TIMER2_COMPA_vect)
{
    // Critical: Refresh DRAM to prevent data loss
    Model1.nextUpdate();
}
```

When `Model1.activateTestSignal()` refuses the bus, the demonstration prints `The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)` and is skipped, and the next pass tries again. The sketch attaches no logger to `Model1`, which would log the reason, and without the bus every read returns 0.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch prints `Pin 17 still reads LOW: the Model I appears to be off, ...` and takes the bus all the same: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs.

While the TEST signal is active the Model I's CPU is held off the bus; the longest stretch is the 5-second wait. The sketch calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the library refreshes the Model I's dynamic RAM in that time. The start of RAM at 0x4000 is where the Model I keeps data of its own, which is why every test writes the original bytes back. That keeps the RAM as it was, not the Model I running: without the [TEST modification](../../../../docs/TESTMod.md) each take of the bus can catch the CPU in the middle of an access and crash or reset the machine, and the sketch takes the bus three times in each pass.

## Sample Output

A run in which every byte read back as written. The line about pin 17 at the top is that of a start in the Power Order, with the Model I still off: the sketch waits until pin 17 reads HIGH, and 2 seconds more, before it goes on.

```
Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on
=== Simple RAM Example ===
Basic RAM operations and refresh demonstration

--- Basic Memory Operations ---
Activating TEST signal...
Writing 0xAA to address 0x4000
Read back: 0xAA
Basic memory operation: SUCCESS
Deactivating TEST signal...

--- DRAM Refresh Demonstration ---
DRAM requires periodic refresh to retain data
Timer 2 interrupt handles automatic refresh

Writing test pattern...
Waiting 5 seconds (refresh active)...
Verifying data integrity:
Address 0x4000: Expected 0x55, Read 0x55 - OK
Address 0x4001: Expected 0xAA, Read 0xAA - OK
Address 0x4002: Expected 0xFF, Read 0xFF - OK
Address 0x4003: Expected 0x00, Read 0x00 - OK
Address 0x4004: Expected 0x33, Read 0x33 - OK
Address 0x4005: Expected 0xCC, Read 0xCC - OK
Pattern kept for 5 seconds with refresh on

--- Simple Memory Test ---
Testing 256 bytes starting at 0x4000
Writing test pattern...
Verifying test pattern...
Test complete: 0 errors out of 256 bytes
Memory test: PASSED
```

A byte that differs prints `FAILED` for its test, and the memory test then ends with `Memory test: FAILED (N.N% error rate)`.

## See Also

- [ComprehensiveRAM](../ComprehensiveRAM/README.md): more patterns, three regions and timings
- [Model1](../../../../docs/Model1.md): memory access and DRAM refresh while the TEST signal is active
- [TEST Signal Fix](../../../../docs/TESTMod.md): what taking the bus can do to a running Model I
- [RAM examples](../README.md)
