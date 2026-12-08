# SimpleModel1 Example

Reads, writes, fills and copies bytes in the Model I's video memory with the `Model1` class.

## What You'll Learn

- How to initialize `Model1` with a refresh timer and take the bus with `activateTestSignal()`
- How to read and write one byte with `readMemory()` and `writeMemory()`
- How to read and write a block, and that the buffer `readMemory(address, length)` returns has to be checked and freed
- How to use `fillMemory()` and `copyMemory()`

## What It Does

`setup()` calls `Model1.begin(2)` and `Model1.activateTestSignal()`. `loop()` then repeats two demonstrations, 3 seconds apart:

1. **Basic memory operations**: reads the byte at 0x3C00, the top left cell of the screen, writes 0x20 (a space), reads it back, says whether the two match and writes the original byte back.
2. **Memory block operations**: keeps a copy of the first 30 bytes of the second screen row (0x3C40), writes `HELLO`, reads it back, fills 10 bytes with `A`, copies the first 5 bytes to position 20 and writes the copy back.

Both write to video memory, so what they write shows on the Model I screen until it is put back.

`readMemory()` with an address and a length returns a buffer that it allocates, or `nullptr` when it cannot:

```cpp
    uint8_t *originalArea = Model1.readMemory(baseAddress, testAreaLength);
    if (!originalArea)
    {
        Serial.println(F("Could not read the test area - demonstration skipped"));
        Serial.println();
        return;
    }
```

When `Model1.activateTestSignal()` refuses the bus, the sketch prints `The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)` and stops: it attaches no logger to `Model1`, which would log the reason, and without the bus every read returns 0.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch prints `Pin 17 still reads LOW: the Model I appears to be off, ...` and takes the bus all the same: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs.

The sketch keeps the TEST signal active for as long as it runs, which holds the Model I's CPU off the bus. It calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the library refreshes the Model I's dynamic RAM in that time.

## Sample Output

`NN` stands for a value that depends on the machine. The other lines are those of a run in which every byte read back as written. The line about pin 17 at the top is that of a start in the Power Order, with the Model I still off: the sketch waits until pin 17 reads HIGH, and 2 seconds more, before it goes on.

```
Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on
=== Simple Model1 Example ===
Basic hardware interface operations

--- Basic Memory Operations ---
Original value at 0x3C00: 0xNN
Wrote 0x20 (space character)
Read back: 0x20
Memory write/read: SUCCESS
Original value restored

--- Memory Block Operations ---
Writing 'HELLO' to video memory...
Read back: HELLO
Filling 10 bytes with 'A' character...
Copying first 5 bytes to position 20...
Restoring test area...
```

## See Also

- [ComprehensiveModel1](../ComprehensiveModel1/README.md): interrupts, WAIT\*, timings and a logger
- [Model1](../../../../docs/Model1.md): reference of the class
- [Model1 examples](../README.md)
