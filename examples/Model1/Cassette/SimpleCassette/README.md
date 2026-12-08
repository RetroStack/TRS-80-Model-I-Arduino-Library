# SimpleCassette Example

Switches the Model I between 64 and 32 characters per row, plays a scale and three tones on the cassette output and switches the cassette remote, with the `Cassette` class.

## What You'll Learn

- How to set the character mode with `set64CharacterMode()` and `set32CharacterMode()` and read it with `is64CharacterMode()`
- How to play a melody from two arrays with `playSong()`
- How to play one tone with `play()`
- How to switch the remote with `activateRemote()` and `deactivateRemote()`

## What It Does

`loop()` repeats three demonstrations, 3 seconds apart:

1. **Character mode control**: prints the current mode, sets 64 characters per row, then 32, printing the mode read back each time, and returns to 64. The Model I screen changes with it: in 32-character mode every other cell is shown at double width.
2. **Simple sound generation**: plays the scale from C4 to C5 at 120 beats per minute, then 262 Hz, 440 Hz and 523 Hz for 900 ms each.
3. **Remote control**: activates the cassette remote for 2 seconds and deactivates it.

```cpp
// Simple melody data for demonstration
int simpleMelody[] = {
    NOTE_C4, NOTE_D4, NOTE_E4, NOTE_F4, NOTE_G4, NOTE_A4, NOTE_B4, NOTE_C5 // C4 to C5 scale
};

float simpleDurations[] = {
    0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 1.0};
```

The notes are frequencies in Hz, named by the [note constants](../../../../docs/Cassette.md#note-constants) of `Cassette.h`; the durations are in fractions of a whole note.

When `Model1.activateTestSignal()` refuses the bus, the sketch prints `The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)` and stops: it attaches no logger to `Model1`, which would log the reason, and without the bus every read returns 0.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, with its screen, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Something that makes the cassette output audible, to hear the tones. The Model I has no speaker.
- Serial Monitor at 115200 baud.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch prints `Pin 17 still reads LOW: the Model I appears to be off, ...` and takes the bus all the same: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs.

The sketch keeps the TEST signal active for as long as it runs, which holds the Model I's CPU off the bus. It calls `Model1.begin()` without a refresh timer, because the refresh interrupt would stretch the tones. With the default `begin()` the Model I's dynamic RAM is not refreshed while the TEST signal is active, so its contents can no longer be relied on: reset the Model I afterwards. The sketch says so on Serial after its banner.

## Sample Output

The first `Current mode` line shows the mode the Model I was in. The line about pin 17 at the top is that of a start in the Power Order, with the Model I still off: the sketch waits until pin 17 reads HIGH, and 2 seconds more, before it goes on.

```
Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on
=== Simple Cassette Example ===
Basic cassette and video control operations
The Model I's RAM is not refreshed while this runs: reset the Model I afterwards.

--- Character Mode Control ---
Current mode: 64 characters
Setting 64-character mode...
Mode is now: 64 characters
Setting 32-character mode...
Mode is now: 32 characters
Returning to 64-character mode...

--- Simple Sound Generation ---
Playing simple scale...
Scale complete
Playing individual tones:
Middle C (262 Hz)
A440 (440 Hz)
High C (523 Hz)

--- Remote Control Operations ---
Activating remote control...
Remote is now active
(This would typically start a cassette motor)
Deactivating remote control...
Remote is now inactive
(This would typically stop a cassette motor)
Remote control demonstration complete
```

## See Also

- [ComprehensiveCassette](../ComprehensiveCassette/README.md): timings and a melody from flash
- [Cassette](../../../../docs/Cassette.md): reference of the class
- [Model1](../../../../docs/Model1.md): DRAM refresh while the TEST signal is active
- [Cassette examples](../README.md)
