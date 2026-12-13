# SimpleROM Example

Names the ROM set of the Model I, prints the checksum of each ROM and says which ROM slots look filled.

## What You'll Learn

- How to identify the ROM set with `rom.identifyROM()`
- How to get the checksum of ROM A to D with `rom.getChecksum(0)` to `rom.getChecksum(3)`
- How to recognize a slot without a ROM by its checksum

## What It Does

`loop()` repeats three demonstrations:

1. **System identification**: prints the name `identifyROM()` returns for the four checksums. When ROM A reads the same byte at every address, nothing answered on the bus, and it prints `No ROM answered: is the Model I on, the shield seated and the edge connector clean? (docs/Troubleshooting.md)`. A set that answers and is not in the library's table prints `Unknown ROM combination` and asks you to clean the edge connector and read again, since a bus line that does not connect reads as an unknown set, and then to send the checksums of step 2 with the version of the library it names in a [hardware report](../../../../.github/ISSUE_TEMPLATE/hardware_report.yml) on GitHub. `identifyROM()` warns of both through a logger, which this sketch does not attach.
2. **ROM checksums**: prints the 16-bit checksum of each ROM.
3. **ROM verification**: reports a slot as `empty or faulty` when its checksum is that of a slot that reads the same byte, 0x00 or 0xFF, at every address, and as `valid` otherwise; when no slot is valid it prints `Warning: No valid ROMs detected` and the `No ROM answered` line of step 1. A slot without a ROM reads 0xFF where the data bus floats and 0x00 where it is pulled low, so its checksum is the length of the slot times that byte, cut to 16 bits like every checksum. `romChecksumIsEmpty()` from `utils.h` makes that test:

```cpp
        uint16_t checksum = rom.getChecksum(romSlot);

        if (!romChecksumIsEmpty(checksum, rom.getROMLength(romSlot)))
```

The sketch only reads from the Model I.

When `Model1.activateTestSignal()` refuses the bus, the sketch prints `The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)` and stops: it attaches no logger to `Model1`, which would log the reason, and without the bus every read returns 0.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch prints `Pin 17 still reads LOW: the Model I appears to be off, ...` and takes the bus all the same: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs.

The sketch keeps the TEST signal active for as long as it runs, which holds the Model I's CPU off the bus. It calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the library refreshes the Model I's dynamic RAM in that time.

## Sample Output

For a Model I with the Level II BASIC 1.3 ROMs, whose name and checksums are in the library's table, and no ROM D. `NNNN` stands for the checksum the empty slot gives on your machine. The line about pin 17 at the top is that of a start in the Power Order, with the Model I still off: the sketch waits until pin 17 reads HIGH, and 2 seconds more, before it goes on.

```
Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on
=== Simple ROM Example ===
Reading TRS-80 Model I system ROMs

--- System Identification ---
Detected system: LII v1.3

--- ROM Checksums ---
ROM A checksum: 0xB078
ROM B checksum: 0xDA45
ROM C checksum: 0x4006
ROM D checksum: 0xNNNN

--- ROM Verification ---
ROM A appears valid
ROM B appears valid
ROM C appears valid
ROM D appears empty or faulty
System has valid ROMs - ready for operation
```

## See Also

- [ComprehensiveROM](../ComprehensiveROM/README.md): address ranges, a hex dump and repeated checksums
- [ROM](../../../../docs/ROM.md): reference of the class
- [ROM examples](../README.md)
