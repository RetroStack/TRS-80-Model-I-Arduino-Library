# ComprehensiveVideo Example

Writes to the corners of the Model I screen, converts characters, dumps video memory on Serial, shows the viewport getters, auto-scroll on and off and the 32-character mode, and draws the 64 graphics characters, with a `SerialLogger` attached to `Model1` and `Video`.

## What You'll Learn

- How to place text in the corners and the center of the screen
- How `convertLocalCharacterToModel1()` and `convertModel1CharacterToLocal()` change a character
- How to read video memory a row at a time with `Model1.readMemory()`, print it as hex and text, and free the buffer it returns
- What `setAutoScroll(false)` changes at the last row
- How to switch to 32 characters per row with `Cassette` and lay text out for it with `set32CharacterLayout()`
- How to write the graphics characters 0x80 to 0xBF as codes with `clsRaw()` and `writeRaw()`, and read codes back with `read()`, into a buffer of the sketch or a new string

## What It Does

`loop()` repeats seven demonstrations, 3 seconds apart. Each prints a heading and a closing line on Serial; the rest is on the Model I screen.

1. **Advanced Screen Operations**: fills the screen with `*-*-`, then prints `TESTING BOUNDARIES` in the top row, a label in each of the four corners at fixed positions, and `CENTER` in the middle, placed with `getWidth()` and `getHeight()`.
2. **Character Conversion**: prints `ABCabc123!@#` as it is, converted to Model I codes and converted back. The sketch sets no lowercase modification, so all three rows show `ABCABC123!@#`.
3. **Memory Operations**: reads video memory a screen row of 64 bytes at a time into a buffer that `readMemory()` allocates, prints the row on Serial and frees the buffer, so the dump needs 64 bytes of SRAM and not 1024. A row that finds no memory for its buffer ends the dump with a line that says so.
4. **Viewport Information**: prints width, height, start, end and size of the viewport, which is the whole screen here, and the address of column 10 in row 5.
5. **Auto-scroll**: prints 25 lines with auto-scroll on, so the screen scrolls, then 20 lines with auto-scroll off, where the cursor goes back to the top row after the last one and the text overwrites what is there.
6. **Character Mode Switching**: prints a row of characters in 64-character mode, switches the Model I to 32 characters per row and `Video` to the 32-column layout, prints again, and switches both back.
7. **Graphics Characters**: fills the screen with 0x80, the graphics character with no block lit, through `clsRaw()`, and writes the 64 graphics codes 0x80 to 0xBF side by side in row 8 with `writeRaw()`. Bits 0 to 5 of a code light the six blocks of its cell. It then prints the first eight codes of the row as the `read()` that fills a buffer of the sketch gives them with `raw` true, and the same cells as text from the `read()` that returns a new string: a space for 0x80 and `#` for each code that lights a block.

```cpp
    cassette.set32CharacterMode();
    delay(500);

    video.cls(); // Still in the 64-column layout: clears the cells that are not shown as well
    video.set32CharacterLayout(true);
    video.println(F("32-CHAR MODE:"));
```

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, with its screen, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch takes the bus all the same, and the library logs a warning that pin 17 reads low: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs. When `Model1.activateTestSignal()` refuses the bus, the library logs why, and the sketch prints `The bus was not taken; the log line above says why` and stops.

The sketch keeps the TEST signal active for as long as it runs, which holds the Model I's CPU off the bus. It calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the library refreshes the Model I's dynamic RAM in that time. What was on the screen is overwritten.

## Sample Output

`NN` stands for a byte of video memory in hex and `c` for one as text. Each dump row has eight groups of eight bytes and then the 64 characters of the row. The line about pin 17 at the top is that of a start in the Power Order, with the Model I still off: the sketch waits until pin 17 reads HIGH, and 2 seconds more, before it goes on. The `[WARN]` line is the notice of `Model1.begin(2)` about its refresh timer, which `setLogger()` passes on; it is not a fault. The `[DBUG]` line comes with the take-over of the bus.

```
Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on
[WARN] Model1: begin(): timer 2 runs memory refresh; its ISR(TIMER2_COMPA_vect) has to call Model1.nextUpdate(), and the M1Shield LED switches blue on and off without PWM
[DBUG] Model1: activateTestSignal(): taking the bus
=== Comprehensive Video Example ===
Demonstrating advanced video operations
--- Advanced Screen Operations ---
Cleared with pattern: *-*-
Positioned text at screen boundaries and center
--- Character Conversion ---
Character conversion test completed
--- Memory Operations ---
=== VIDEO MEMORY DUMP ===
Row      | Hex Data, 8 bytes per group | ASCII
Row 00   | NN NN NN NN NN NN NN NN | NN NN NN NN NN NN NN NN | ... | cccccccc...
Row 01   | NN NN NN NN NN NN NN NN | NN NN NN NN NN NN NN NN | ... | cccccccc...
...
Row 15   | NN NN NN NN NN NN NN NN | NN NN NN NN NN NN NN NN | ... | cccccccc...
--- Viewport Information ---
Viewport information displayed
--- Auto-scroll ---
Auto-scroll test completed
--- Character Mode Switching ---
Character mode switching completed
--- Graphics Characters ---
Raw codes in row 8: 80 81 82 83 84 85 86 87
The same cells as text: ' #######'
Graphics characters completed
```

## See Also

- [SimpleVideo](../SimpleVideo/README.md): clearing, printing, cursor and scrolling only
- [ComprehensiveViewPort](../../ViewPort/ComprehensiveViewPort/README.md): several rectangles of the screen
- [Video](../../../../docs/Video.md) and [Cassette](../../../../docs/Cassette.md): reference of the two classes
- [Video examples](../README.md)
