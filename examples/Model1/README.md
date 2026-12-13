# Model1 Interface Examples

Fifteen sketches that drive a TRS-80 Model I from an Arduino Mega 2560 through its 40-pin expansion edge connector. There are seven folders, each with a Simple and a Comprehensive sketch; the ROM folder also has ROMDumper, which writes the ROMs to the SD card.

## What You'll Learn

- How a sketch takes the Model I bus with the TEST signal and what it has to do for the Model I's dynamic RAM in that time
- How to read and write memory and I/O ports with `Model1`
- How to use the classes that build on `Model1`: `ROM`, `Keyboard`, `Video` and `Cassette`

## What It Does

| Folder                         | Class      | What its sketches do                                                                                                      |
| ------------------------------ | ---------- | ------------------------------------------------------------------------------------------------------------------------- |
| [Model1](Model1/README.md)     | `Model1`   | Read, write, fill and copy memory; request interrupts, switch WAIT\* and TEST\*, read the state of the lines, time access |
| [RAM](RAM/README.md)           | `Model1`   | Test RAM with patterns while a timer interrupt refreshes it                                                               |
| [ROM](ROM/README.md)           | `ROM`      | Identify the ROM set, print checksums, dump ROM A and write the ROMs and video memory to an SD card                       |
| [Keyboard](Keyboard/README.md) | `Keyboard` | Report key presses and releases of the Model I keyboard on Serial, and the key matrix                                     |
| [Video](Video/README.md)       | `Video`    | Write text and graphics characters to the whole Model I screen                                                            |
| [ViewPort](ViewPort/README.md) | `Video`    | Write text inside a rectangle of the screen                                                                               |
| [Cassette](Cassette/README.md) | `Cassette` | Switch between 64 and 32 characters per row, play tones, switch the cassette remote, read the cassette input              |

Every sketch calls `Model1.activateTestSignal()`, which holds the Model I's CPU off the bus. Thirteen of them call `Model1.begin(2)` and define `ISR(TIMER2_COMPA_vect)`, so that the library refreshes the Model I's dynamic RAM while the TEST signal is active:

```cpp
// Refreshes the Model 1's RAM while the TEST signal is active (Timer 2)
ISR(TIMER2_COMPA_vect)
{
    Model1.nextUpdate();
}
```

The two Cassette sketches call `Model1.begin()` without a refresh timer. Their README files say what that means for the Model I.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../docs/PinMapping.md).
- Serial Monitor at 115200 baud. SimpleVideo and SimpleViewPort print only their banner and the lines about pin 17 and a refused bus; their output is the Model I screen.

Switch the Arduino on first and the Model I right after it ([Power Order](../../docs/PinMapping.md#power-order)). Every sketch waits for the Model I before `Model1.begin()`: while pin 17 reads LOW, the sketch waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, ROMDumper returns without taking the bus, so that it replaces no file with the dump of a Model I that is off. The other sketches take the bus all the same, with a line of their own or, in the five sketches that attach a logger to `Model1` and take the bus, the library's warning: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs; on a Model I with the TEST modification the sketch holds TEST* through its reset at power-on until then ([The Model I Has to Be Out of Reset](../../docs/TESTMod.md#the-model-i-has-to-be-out-of-reset)). ROMDumper, which has taken no bus, needs the same reset to dump.

The nine sketches without a logger print `The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)` when `Model1.activateTestSignal()` refuses the bus: SimpleRAM skips that demonstration, the others stop. In the sketches with a logger on `Model1` the library logs why; ComprehensiveVideo and ComprehensiveViewPort then print `The bus was not taken; the log line above says why` and stop, since every call of `video` would be refused.

Only ROMDumper uses the M1Shield: it writes the ROMs to its SD card, and starts its display so that an SPI panel stays off the card's bus. No sketch uses the buttons.

## See Also

- [Model1](../../docs/Model1.md): the class all of these sketches use, and what happens to dynamic RAM while the TEST signal is active
- [TEST Signal Fix](../../docs/TESTMod.md): what taking the bus can do to a running Model I
- [M1Shield examples](../M1Shield/README.md) and [Logger examples](../Logger/README.md)
- [Troubleshooting](../../docs/Troubleshooting.md): what to check when something does not work
- [All examples](../README.md)
