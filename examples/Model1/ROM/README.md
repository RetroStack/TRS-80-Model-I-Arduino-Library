# ROM Examples

Two sketches that read the system ROMs of the Model I with the `ROM` class.

## What You'll Learn

- How the library numbers the ROMs: 0 to 3 for ROM A to D
- How to get the checksum of a ROM and the name of the ROM set
- How to tell a ROM slot that holds nothing from one that holds a ROM

## What It Does

| Sketch                                         | What it does                                                                                                                     |
| ---------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------- |
| [SimpleROM](SimpleROM/README.md)               | Prints the name of the ROM set, the checksum of each ROM and whether each slot looks filled.                                     |
| [ComprehensiveROM](ComprehensiveROM/README.md) | Adds address ranges, a hex dump of the start of ROM A, repeated checksums and a print of all of ROM A, with a logger attached.   |

The address ranges the `ROM` class reads:

| ROM | Number | Start  | Length                   |
| --- | ------ | ------ | ------------------------ |
| A   | 0      | 0x0000 | 4 KB                     |
| B   | 1      | 0x1000 | 4 KB                     |
| C   | 2      | 0x2000 | 4 KB                     |
| D   | 3      | 0x3000 | 1 KB, an optional ROM    |

Both sketches only read from the Model I.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

Both sketches keep the TEST signal active for as long as they run, which holds the Model I's CPU off the bus. They call `Model1.begin(2)` and define `ISR(TIMER2_COMPA_vect)`, so the Model I's dynamic RAM is refreshed in that time.

## See Also

- [ROM](../../../docs/ROM.md): reference of the class, with the calls that dump a ROM to an SD card
- [Model1](../../../docs/Model1.md): the bus access underneath
- [RAM examples](../RAM/README.md)
- [Model1 interface examples](../README.md)
