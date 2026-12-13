# ComprehensiveViewPort Example

Switches the `Video` class between viewports of several sizes on the Model I screen, translates viewport positions to screen positions and addresses, and reads a viewport back, with a `SerialLogger` attached to `Model1` and `Video`.

## What You'll Learn

- How to lay out a screen with several viewports, set one after the other
- How to get from a viewport position to the screen position and the address in video memory
- How to read text from a viewport with `read()`
- How small viewports behave: a width of a few characters, one row, one cell

## What It Does

The sketch defines five viewports and switches between them with `setViewPort()`:

```cpp
ViewPort fullScreen = {0, 0, M1_VIDEO_COLS, M1_VIDEO_ROWS};
ViewPort mainWindow = {5, 2, 54, 12};
ViewPort smallWindow = {20, 5, 24, 6};
ViewPort narrowColumn = {M1_VIDEO_COLS - 4, 0, 4, M1_VIDEO_ROWS};
ViewPort statusBar = {0, M1_VIDEO_ROWS - 1, M1_VIDEO_COLS, 1};
```

`loop()` repeats six demonstrations, 4 seconds apart. Each prints a heading and a closing line on Serial; the rest is on the Model I screen.

1. **Multiple viewports**: fills the screen with dots, draws a bordered main window and a bordered small window on top of it, a status bar in the bottom row and a column of 4 characters at the right edge.
2. **Advanced operations**: prints width and height of the main window, its first and last cell on the screen and its size, then prints a text, reads 4 characters of it back with `read()` and prints them.
3. **Analysis**: prints ten viewport positions with the screen position `getAbsoluteX()` and `getAbsoluteY()` give for them, and for five of them the address from `getAddress()`.
4. **Dynamic switching**: sets nine centered viewports that grow from 10 by 3 to 50 by 16 characters and prints three lines into each. The lines wrap and scroll in the small ones.
5. **Memory operations**: fills the small window with `AB` repeated, reads its cells with `Model1.readMemory()` and prints them on Serial, then prints its first and last address on the screen.
6. **Edge cases**: a viewport of 4 by 2 characters, one of a single cell, a column along the right edge, the bottom row, and five lines printed into the 4 by 2 viewport, which scrolls.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, with its screen, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch takes the bus all the same, and the library logs a warning that pin 17 reads low: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs. When `Model1.activateTestSignal()` refuses the bus, the library logs why, and the sketch prints `The bus was not taken; the log line above says why` and stops.

The sketch keeps the TEST signal active for as long as it runs, which holds the Model I's CPU off the bus. It calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the library refreshes the Model I's dynamic RAM in that time. What was on the screen is overwritten.

## Sample Output

`Row 0` to `Row 5` are the six rows of the small window, 24 characters each, as read back from video memory. They are shown for a run in which every cell read back as written. The line about pin 17 at the top is that of a start in the Power Order, with the Model I still off: the sketch waits until pin 17 reads HIGH, and 2 seconds more, before it goes on. The `[WARN]` line is the notice of `Model1.begin(2)` about its refresh timer, which `setLogger()` passes on; it is not a fault. The `[DBUG]` line comes with the take-over of the bus.

```
Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on
[WARN] Model1: begin(): timer 2 runs memory refresh; its ISR(TIMER2_COMPA_vect) has to call Model1.nextUpdate(), and the M1Shield LED switches blue on and off without PWM
[DBUG] Model1: activateTestSignal(): taking the bus
=== Comprehensive ViewPort Example ===
Testing multiple viewport configurations
--- Multiple Viewport Demonstration ---
Multiple viewports created with different sizes
--- Advanced Viewport Operations ---
Advanced viewport operations completed
--- Viewport Analysis ---
Viewport coordinate analysis completed
--- Dynamic Viewport Switching ---
Dynamic viewport switching completed
--- Viewport Memory Operations ---
Viewport Memory Contents:
Row 0: ABABABABABABABABABABABAB
Row 1: ABABABABABABABABABABABAB
...
Row 5: ABABABABABABABABABABABAB
Viewport memory operations completed
--- Viewport Edge Cases ---
Edge case testing completed
```

## See Also

- [SimpleViewPort](../SimpleViewPort/README.md): one viewport, with wrapping and scrolling
- [ComprehensiveVideo](../../Video/ComprehensiveVideo/README.md): the whole screen, with a dump of video memory
- [Video](../../../../docs/Video.md): reference of the class
- [ViewPort examples](../README.md)
