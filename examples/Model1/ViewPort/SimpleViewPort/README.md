# SimpleViewPort Example

Confines the output of the `Video` class to a rectangle of 44 by 10 characters in the middle of the Model I screen.

## What You'll Learn

- How to fill in a `ViewPort` and apply it with `setViewPort()`
- That positions count from the top left corner of the viewport
- That text wraps at the right edge of the viewport and that a position past the edge is moved to the last column
- That scrolling moves only the rows of the viewport

## What It Does

`setup()` takes the bus and sets a viewport that starts at column 10 of row 3. The sketch keeps it in one global, which the demonstrations set again:

```cpp
// The viewport the demonstrations work in - a rectangular area that
// constrains all video operations: 10 characters from the left edge, 3 rows
// from the top, 44 characters wide and 10 rows tall
ViewPort workingViewPort = {10, 3, 44, 10};
```

`loop()` repeats four demonstrations, 3 seconds apart:

1. **Boundaries**: sets a viewport of the whole screen and fills it with dots, sets the 44 by 10 viewport again, clears it and draws a border along its edge with `VIEWPORT AREA` and `44x10 CHARS` inside.
2. **Basic operations**: prints lines from the top left corner of the viewport, two texts at a position and `SCREEN: (10,3)` from `getStartX()` and `getStartY()`.
3. **Wrapping**: prints a line of 81 characters, which carries on in the next row. `EDGE TEXT` at column 40 of row 5 wraps into row 6. `CLAMPED` is printed at column 45, which is past the last column, 43: it starts in column 43 and wraps into row 7.
4. **Scrolling**: prints 15 numbered lines into the 10 rows, so the viewport scrolls, then calls `scroll(2)` and `scroll()`.

The dots outside the viewport stay untouched from the first demonstration on.

When `Model1.activateTestSignal()` refuses the bus, the sketch prints `The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)` and stops: it attaches no logger to `Model1`, which would log the reason, and without the bus every read returns 0.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, with its screen, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud, for the lines the sketch prints while pin 17 reads LOW and when the bus was refused.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch prints `Pin 17 still reads LOW: the Model I appears to be off, ...` and takes the bus all the same: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs.

The sketch keeps the TEST signal active for as long as it runs, which holds the Model I's CPU off the bus. It calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the library refreshes the Model I's dynamic RAM in that time. What was on the screen is overwritten.

## Sample Output

On Serial the sketch prints its banner, `=== Simple ViewPort Example ===`, and after it the lines about pin 17 and a refused bus described above, when they apply. Its output is the Model I screen, as described above.

## See Also

- [ComprehensiveViewPort](../ComprehensiveViewPort/README.md): several viewports, coordinates and addresses
- [SimpleVideo](../../Video/SimpleVideo/README.md): the same calls on the whole screen
- [Video](../../../../docs/Video.md): reference of the class
- [ViewPort examples](../README.md)
