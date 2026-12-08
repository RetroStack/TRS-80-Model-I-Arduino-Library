# SimpleVideo Example

Clears the Model I screen, prints text, positions the cursor and scrolls, with the `Video` class.

## What You'll Learn

- How to clear the screen with spaces, with one character or with a repeated string
- How to print at the cursor and at a column and row
- How to read and set the cursor position
- How to scroll by one row or several

## What It Does

`setup()` takes the bus, sets the 64-character mode with a `Cassette` object and tells `Video` that the machine has no lowercase modification, so lowercase letters are written as uppercase. `loop()` repeats four demonstrations, 2 seconds apart:

1. **Screen clearing**: `cls()`, `cls('*')` and `clsF(F("HELLO "))`, which fills the screen with the string over and over.
2. **Text output**: `BASIC VIDEO OUTPUT` at the top left, `SECOND LINE` in the row below and `POSITIONED TEXT` at column 10 of row 5.
3. **Cursor positioning**: prints `CURSOR AT: 11,0` from `getX()` and `getY()`, then `CENTER` at (25, 8) and `BOTTOM RIGHT` at (50, 14) with `setXY()`.
4. **Scrolling**: prints `LINE 1` to `LINE 20`. The screen has 16 rows, so it scrolls as the last rows are printed. Then `scroll()` moves the text up by one row and `scroll(3)` by three.

```cpp
    // Move cursor to center of screen
    video.setXY(25, 8);
    video.print(F("CENTER"));
```

When `Model1.activateTestSignal()` refuses the bus, the sketch prints `The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)` and stops: it attaches no logger to `Model1`, which would log the reason, and without the bus every read returns 0.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, with its screen, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud, for the lines the sketch prints while pin 17 reads LOW and when the bus was refused.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch prints `Pin 17 still reads LOW: the Model I appears to be off, ...` and takes the bus all the same: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs.

The sketch keeps the TEST signal active for as long as it runs, which holds the Model I's CPU off the bus. It calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the library refreshes the Model I's dynamic RAM in that time. What was on the screen is overwritten.

## Sample Output

On Serial the sketch prints its banner, `=== Simple Video Example ===`, and after it the lines about pin 17 and a refused bus described above, when they apply. Its output is the Model I screen, as described above.

## See Also

- [ComprehensiveVideo](../ComprehensiveVideo/README.md): character conversion, a memory dump and the 32-character mode
- [SimpleViewPort](../../ViewPort/SimpleViewPort/README.md): the same calls inside a rectangle of the screen
- [Video](../../../../docs/Video.md): reference of the class
- [Video examples](../README.md)
