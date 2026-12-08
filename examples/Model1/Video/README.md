# Video Examples

Two sketches that write text to the whole Model I screen, 64 columns by 16 rows, with the `Video` class.

## What You'll Learn

- How to clear the screen, print at the cursor and at a position, and scroll
- What happens at the last row with auto-scroll on and off
- How characters are converted on their way to video memory
- How the 32-character mode and the 32-column layout of `Video` go together
- How to write the graphics characters as codes and read codes back

## What It Does

| Sketch                                             | What it does                                                                                                                                                  |
| -------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [SimpleVideo](SimpleVideo/README.md)               | Clears the screen in three ways, prints text, positions the cursor and scrolls. On Serial its banner and the lines about pin 17 and a refused bus.            |
| [ComprehensiveVideo](ComprehensiveVideo/README.md) | Adds character conversion, a dump of video memory on Serial, the viewport getters, auto-scroll on and off, the 32-character mode and the graphics characters. |

Both sketches create a `Cassette` object as well, because the switch between 64 and 32 characters per row is a bit of the cassette port.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, with its screen, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud for ComprehensiveVideo. SimpleVideo prints there only its banner and the lines about pin 17 and a refused bus.

Both sketches keep the TEST signal active for as long as they run, which holds the Model I's CPU off the bus. They call `Model1.begin(2)` and define `ISR(TIMER2_COMPA_vect)`, so the Model I's dynamic RAM is refreshed in that time. What was on the screen is overwritten.

## See Also

- [Video](../../../docs/Video.md): reference of the class
- [Cassette](../../../docs/Cassette.md): `set64CharacterMode()` and `set32CharacterMode()`
- [ViewPort examples](../ViewPort/README.md): the same calls inside a rectangle of the screen
- [Model1 interface examples](../README.md)
