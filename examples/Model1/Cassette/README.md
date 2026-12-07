# Cassette Examples

Two sketches that use the `Cassette` class: the 64 and 32 character modes of the Model I screen, tones on the cassette output and the cassette remote.

## What You'll Learn

- How to switch between 64 and 32 characters per row and read the mode back
- How to play a tone with `play()` and a melody with `playSong()` or, from flash, `playSongPGM()`
- How to switch the cassette remote on and off, and how to read the cassette input
- Why these sketches run without a refresh timer, and what that costs

## What It Does

| Sketch                                                   | What it does                                                                                                                                      |
| -------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------- |
| [SimpleCassette](SimpleCassette/README.md)               | Switches the character mode, plays a scale and three tones and switches the remote on and off.                                                    |
| [ComprehensiveCassette](ComprehensiveCassette/README.md) | Times mode switches and tones, plays the Pac-Man theme from flash and three short melodies, polls the cassette input and checks 50 mode switches. |

The tones are a square wave on the cassette output of the Model I. A melody is an array of frequencies in Hz and an array of durations in fractions of a whole note, played at a tempo in beats per minute.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../docs/PinMapping.md).
- Something that makes the cassette output audible, to hear the tones. The Model I has no speaker.
- Serial Monitor at 115200 baud.

Both sketches keep the TEST signal active for as long as they run, which holds the Model I's CPU off the bus. They call `Model1.begin()` without a refresh timer, because the refresh interrupt would stretch the tones. With the default `begin()` the Model I's dynamic RAM is not refreshed while the TEST signal is active, so its contents can no longer be relied on: reset the Model I afterwards.

## See Also

- [Cassette](../../../docs/Cassette.md): reference of the class
- [Model1](../../../docs/Model1.md): DRAM refresh while the TEST signal is active
- [Video examples](../Video/README.md): text in the 32-character mode
- [Model1 interface examples](../README.md)
