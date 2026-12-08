# ViewPort Examples

Two sketches that confine the output of the `Video` class to a rectangle of the Model I screen with `setViewPort()`.

## What You'll Learn

- How to describe a rectangle with a `ViewPort` and apply it
- That columns and rows count from the top left corner of the viewport once one is set
- What happens to text at the right edge and at the last row of a viewport
- How to use several viewports one after the other

## What It Does

| Sketch                                                   | What it does                                                                                                                                                               |
| -------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [SimpleViewPort](SimpleViewPort/README.md)               | Draws a border around one viewport of 44 by 10 characters and prints, wraps and scrolls text inside it. On Serial its banner and the lines about pin 17 and a refused bus. |
| [ComprehensiveViewPort](ComprehensiveViewPort/README.md) | Switches between viewports from 54 by 12 characters down to a single cell, translates coordinates and reads a viewport back.                                               |

How `Video` treats a viewport in these sketches:

- `cls()` and `scroll()` change only the cells of the viewport.
- Text that reaches the right edge carries on at the start of the next row. Nothing is cut off.
- A column or row past the edge is set to the last column or row of the viewport. A logger, if one is set, gets a warning.
- After the last row the viewport scrolls up by one row when the next character arrives. That is auto-scroll, which is on unless a sketch switches it off.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, with its screen, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud for ComprehensiveViewPort. SimpleViewPort prints there only its banner and the lines about pin 17 and a refused bus.

Both sketches keep the TEST signal active for as long as they run, which holds the Model I's CPU off the bus. They call `Model1.begin(2)` and define `ISR(TIMER2_COMPA_vect)`, so the Model I's dynamic RAM is refreshed in that time. What was on the screen is overwritten.

## See Also

- [Video](../../../docs/Video.md): reference of the class, with `setViewPort()`
- [Video examples](../Video/README.md): the same calls on the whole screen
- [Model1 interface examples](../README.md)
