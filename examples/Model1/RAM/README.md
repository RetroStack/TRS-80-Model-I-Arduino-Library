# RAM Examples

Two sketches that test the Model I's RAM with `Model1.readMemory()` and `Model1.writeMemory()` while a timer interrupt keeps it refreshed.

## What You'll Learn

- Why a sketch that holds the TEST signal has to refresh the Model I's dynamic RAM, and how `Model1.begin(2)` with `ISR(TIMER2_COMPA_vect)` does it
- How to test RAM with patterns and count the addresses that fail
- How to save the range a test overwrites and write it back, so that the Model I carries on afterwards

## What It Does

| Sketch                                         | What it does                                                                                                                                       |
| ---------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| [SimpleRAM](SimpleRAM/README.md)               | Writes and verifies one byte, six bytes across a 5-second wait and a 256-byte pattern at 0x4000.                                                   |
| [ComprehensiveRAM](ComprehensiveRAM/README.md) | Probes three regions, runs eight fill patterns and a walking bit test, dumps and times memory, and watches a pattern for 30 seconds, with a logger. |

Both sketches take the bus for each demonstration and release it afterwards, with the original contents written back.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

While the TEST signal is active the Model I's CPU is held off the bus. Both sketches call `Model1.begin(2)` and define `ISR(TIMER2_COMPA_vect)`, so the dynamic RAM is refreshed in that time.

## See Also

- [Model1](../../../docs/Model1.md): memory access and DRAM refresh while the TEST signal is active
- [TEST Signal Fix](../../../docs/TESTMod.md): what taking the bus can do to a running Model I
- [Model1 examples](../Model1/README.md) and [ROM examples](../ROM/README.md)
- [Model1 interface examples](../README.md)
