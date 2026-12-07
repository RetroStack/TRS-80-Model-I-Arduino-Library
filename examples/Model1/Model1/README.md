# Model1 Examples

Two sketches that use the `Model1` class directly: memory, I/O ports and the bus signals of the TRS-80 Model I.

## What You'll Learn

- How to take the bus, read and write memory and give back what a sketch overwrote
- How the TEST\*, WAIT\* and INT\* signals are switched from a sketch
- How long a memory or I/O access through the library takes

## What It Does

| Sketch                                               | What it does                                                                                                                                                              |
| ---------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [SimpleModel1](SimpleModel1/README.md)               | Reads, writes, fills and copies bytes in video memory and puts the original contents back.                                                                                |
| [ComprehensiveModel1](ComprehensiveModel1/README.md) | Probes ROM, video memory and RAM, requests interrupts, switches WAIT\* and TEST\*, prints the state of all lines and times memory and I/O access, with a logger attached. |

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

Both sketches call `Model1.begin(2)` and define `ISR(TIMER2_COMPA_vect)`, so the Model I's dynamic RAM is refreshed while they hold the TEST signal.

## See Also

- [Model1](../../../docs/Model1.md): reference of the class
- [RAM examples](../RAM/README.md) and [ROM examples](../ROM/README.md): the same calls put to work
- [Model1 interface examples](../README.md)
