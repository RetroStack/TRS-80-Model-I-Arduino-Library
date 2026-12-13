# ComprehensiveROM Example

Prints the address range, checksum and state of each ROM slot of the Model I, dumps the start of ROM A, sums ROM A through a function of the sketch, checks that checksums repeat and prints all of ROM A, with a `SerialLogger` attached to `Model1` and `ROM`.

## What You'll Learn

- How to get the start address and length of a ROM with `getROMStartAddress()` and `getROMLength()`
- How to print the start of a ROM as hex and text with `Model1.printMemoryContents()`
- How to hand a ROM to a function of the sketch, a `ContentPrinter`, with `printROMContents(rom, printer)`
- How to check that a ROM reads the same every time
- How to print a whole ROM with `printROMContents()`

## What It Does

`loop()` repeats five demonstrations, 4 seconds apart:

1. **System analysis**: prints the name of the ROM set and, for each of ROM A to D, its address range, its checksum and `Present` or `Missing`. A slot is `Missing` when its checksum is that of a slot that reads 0x00 or 0xFF at every address, which `romChecksumIsEmpty()` from `utils.h` tests.
2. **Content analysis**: prints the first 64 bytes of ROM A with `Model1.printMemoryContents()` to `Serial`, 8 to a line, as hex and text, and says whether the first byte is 0xC3 or 0xF3, the jump or the DI instruction a Z80 ROM starts with. Then it hands ROM A to `countBlock()` of the sketch with `rom.printROMContents(0, countBlock)`, which reads the ROM in blocks of up to 64 bytes on the stack, allocates nothing and needs no logger. `countBlock()` counts the blocks, notes where the last one ends and adds up the bytes; the sketch prints the three and whether the sum, cut to 16 bits, is the checksum `getChecksum()` returns.
3. **Memory mapping**: prints the first byte of each ROM.
4. **Integrity check**: computes the checksum of each ROM three times and prints `STABLE` when the three agree, `UNSTABLE` with the three values otherwise.
5. **Comparison**: names two ROMs that have the same checksum, if there are any, and prints ROM A in full through the logger: 128 lines of 32 bytes.

```cpp
    // Display full ROM contents for ROM A (if present)
    if (!romChecksumIsEmpty(checksums[0], rom.getROMLength(0)))
    {
        Serial.println(F("Displaying ROM A contents:"));
        rom.printROMContents(0);
    }
```

The function `printROMContents()` hands each block to has the type `ContentPrinter`. It gets the bytes of a block, their number and where the block starts in the ROM, and the bytes are valid only during the call:

```cpp
void countBlock(const uint8_t *data, uint16_t length, uint16_t offset)
{
    walkBlocks++;
    walkBytes = offset + length; // The blocks come in order: this one ends the walk so far
    for (uint16_t i = 0; i < length; i++)
    {
        walkSum += data[i];
    }
}
```

There is one checksum: the sum of the bytes of a ROM, cut to 16 bits. The sketch only reads from the Model I.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch takes the bus all the same, and the library logs a warning that pin 17 reads low: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs.

The sketch keeps the TEST signal active for as long as it runs, which holds the Model I's CPU off the bus. It calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the library refreshes the Model I's dynamic RAM in that time.

## Sample Output

For a Model I with the Level II BASIC 1.3 ROMs, whose name and checksums are in the library's table, and no ROM D. `NN` and `NNNN` stand for values that depend on the machine, `c` for a byte as text. The line about pin 17 at the top is that of a start in the Power Order, with the Model I still off: the sketch waits until pin 17 reads HIGH, and 2 seconds more, before it goes on. The `[WARN]` line is the notice of `Model1.begin(2)` about its refresh timer, which `setLogger()` passes on; it is not a fault. The `[DBUG]` line comes with the take-over of the bus, which the sketch keeps.

```
Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on
[WARN] Model1: begin(): timer 2 runs memory refresh; its ISR(TIMER2_COMPA_vect) has to call Model1.nextUpdate(), and the M1Shield LED switches blue on and off without PWM
[DBUG] Model1: activateTestSignal(): taking the bus
=== Comprehensive ROM Example ===
Advanced ROM analysis and diagnostics

--- Comprehensive System Analysis ---
System identification: LII v1.3
ROM A: 0x0000-0x0FFF | Checksum: 0xB078 | Status: Present
ROM B: 0x1000-0x1FFF | Checksum: 0xDA45 | Status: Present
ROM C: 0x2000-0x2FFF | Checksum: 0x4006 | Status: Present
ROM D: 0x3000-0x33FF | Checksum: 0xNNNN | Status: Missing
Summary: 3 ROM(s) detected
System appears complete for operation
--- ROM Content Analysis ---
Analyzing ROM A content:
First 64 bytes (hex dump):
0000: NN NN NN NN NN NN NN NN  |cccccccc|
...
0038: NN NN NN NN NN NN NN NN  |cccccccc|
Looking for ROM signatures:
ROM appears to start with valid Z80 instructions
Walked ROM A in 64 blocks: 4096 bytes, sum 0xB078, as getChecksum() gives it
--- ROM Memory Mapping ---
Memory mapping verification:
ROM A @ 0x0000: 0xNN
ROM B @ 0x1000: 0xNN
ROM C @ 0x2000: 0xNN
ROM D @ 0x3000: 0xNN
--- ROM Integrity Check ---
Multiple checksum verification:
ROM A: STABLE (0xB078)
ROM B: STABLE (0xDA45)
ROM C: STABLE (0x4006)
ROM D: STABLE (0xNNNN)
--- ROM Comparison Analysis ---
Analyzing ROM differences:
Displaying ROM A contents:
0000: NN NN NN ... NN  |cccccccccccccccccccccccccccccccc|
...
0FE0: NN NN NN ... NN  |cccccccccccccccccccccccccccccccc|
```

A ROM set that is not in the table prints `System identification: Unknown/Custom`, after a `[WARN]` line of the logger with the four checksums, which asks you to clean the edge connector and read again, then to send them in a hardware report on GitHub: a bus line that does not connect gives the same line, and the Integrity check above tells only one that comes and goes ([Troubleshooting](../../../../docs/Troubleshooting.md#the-model-i-does-not-answer-or-crashes), step 12). When ROM A reads the same byte at every address, the `[WARN]` line asks instead whether the Model I is on and the shield seated.

## See Also

- [SimpleROM](../SimpleROM/README.md): identification and checksums only
- [ROM](../../../../docs/ROM.md): reference of the class
- [Model1](../../../../docs/Model1.md): `printMemoryContents()`, which prints the start of ROM A and formats the ROM print
- [ROM examples](../README.md)
