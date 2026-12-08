# ComprehensiveCassette Example

Times the character mode switch and tones of seven frequencies, plays the Pac-Man theme from flash and three melodies built in the sketch, polls the cassette input while the remote is on, and checks that 50 mode switches read back correctly, with the `Cassette` class.

## What You'll Learn

- How to keep a melody in flash and play it with `playSongPGM()`
- How to read a melody in flash to work out its length, range and duration
- How long a mode switch, a remote switch and a tone take through the library
- How to verify a mode switch with `is64CharacterMode()`
- How to poll the cassette input with `readRaw(level)`, and what `isRemoteActive()` reports

## What It Does

`loop()` repeats six demonstrations:

1. **Character modes**: times `set64CharacterMode()` and `set32CharacterMode()`, then switches back and forth 10 times and prints the mode read back.
2. **Sound generation**: plays 100, 200, 440, 880, 1000, 2000 and 4000 Hz for 540 ms each, naming the two that are notes, A4 and A5, prints how long each `play()` took and pauses 60 ms after it, then plays three notes in a row with `playSong()`.
3. **Melody library**: prints a table of the melodies, which holds the Pac-Man theme alone, with note count, tempo and the duration worked out from its notes: the sum of `noteDurationMs()` over the notes, the time `playSongPGM()` gives each of them. It then prints the range and average note length of the melody, plays it with `playSongPGM()` and prints how long that took.
4. **Remote control**: times `activateRemote()` and `deactivateRemote()`. For the 100 ms between the two, while the remote keeps a recorder's motor running, it polls the cassette input with `readRaw(level)`, which also resets the flip-flop that holds the input, and counts the reads that found the input bit set. It prints what `isRemoteActive()` reported while the remote was on and after it was switched off: the answer comes from the state the object keeps, not from the port.
5. **Diagnostics**: switches to 32 and back to 64 characters 50 times, counts the cycles in which both modes read back correctly, and prints the totals of the melodies played so far.
6. **Custom melodies**: plays a pentatonic pattern, an arpeggio and a melody of 16 notes that a formula in the sketch generates, the same on every pass.

The notes and durations of the theme are `PROGMEM` arrays in `CassetteSongData.cpp`, written with the `NOTE_*` constants of `Cassette.h`. They are played from flash:

```cpp
        unsigned long playStart = millis();
        cassette.playSongPGM(melody.melody, melody.durations, melody.length, melody.tempo);
        unsigned long actualPlayTime = millis() - playStart;
```

When `Model1.activateTestSignal()` refuses the bus, the sketch prints `The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)` and stops: it attaches no logger to `Model1`, which would log the reason, and without the bus every read returns 0.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, with its screen, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Something that makes the cassette output audible, to hear the tones. The Model I has no speaker.
- Serial Monitor at 115200 baud.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch prints `Pin 17 still reads LOW: the Model I appears to be off, ...` and takes the bus all the same: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs.

The sketch keeps the TEST signal active for as long as it runs, which holds the Model I's CPU off the bus. It calls `Model1.begin()` without a refresh timer, because the refresh interrupt would stretch the tones. With the default `begin()` the Model I's dynamic RAM is not refreshed while the TEST signal is active, so its contents can no longer be relied on: reset the Model I afterwards. The sketch says so on Serial after its banner.

## Sample Output

The first pass of `loop()`. `N` stands for a time that varies; the other numbers follow from the data in the sketch, and the mode lines are those of a run in which every switch read back correctly. The line about pin 17 at the top is that of a start in the Power Order, with the Model I still off: the sketch waits until pin 17 reads HIGH, and 2 seconds more, before it goes on.

```
Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on
=== Comprehensive Cassette Example ===
Advanced cassette control, sound generation, and analysis
The Model I's RAM is not refreshed while this runs: reset the Model I afterwards.

--- Advanced Character Mode Analysis ---
Analyzing character mode switching:
64-char mode switch time: N us
32-char mode switch time: N us
Return to 64-char time: N us
Rapid mode switching test (10 cycles):
10 mode switch cycles completed in N ms
Final mode: 64 characters
--- Advanced Sound Generation ---
Testing frequency response:
Playing 100 Hz
  Actual play time: N ms
Playing 200 Hz
  Actual play time: N ms
Playing 440 Hz (A4)
  Actual play time: N ms
...
Playing 4000 Hz
  Actual play time: N ms
Chord simulation (rapid note sequence):
--- Melody Library Analysis ---
Available melodies:
Name               | Notes | Tempo | Est. Duration
-------------------|-------|-------|-------------
Pac-Man Theme      | 31    | 120   | 3.7 s
Playing melody selection:
Playing: Pac-Man Theme
  Range: 494 Hz - 1568 Hz (3.17 ratio)
  Avg note duration: 0.06 whole notes
Actual play time: N ms
--- Advanced Remote Control ---
Remote control timing analysis:
Remote activate time: N us
Remote deactivate time: N us
Remote active: yes while on, no after deactivateRemote()
Cassette input: N of N reads set in 100 ms
--- Cassette System Diagnostics ---
System state verification:
Character mode: 64-char
Mode switching reliability test:
Successful mode switches: 50/50 (100.0%)
Mode switching: RELIABLE
Session Performance Summary:
Total songs played: 1
Total notes played: 31
Total play time: N ms
Average note time: N.NN ms
Frequency range: 494 Hz - 1568 Hz
--- Custom Melody Generation ---
Generating algorithmic melodies:
1. Pentatonic scale pattern
2. Major arpeggio pattern
3. Pseudo-random melody
Custom melody generation complete
```

## See Also

- [SimpleCassette](../SimpleCassette/README.md): the same calls without the timings
- [Cassette](../../../../docs/Cassette.md): reference of the class, with the `NOTE_*` constants
- [Model1](../../../../docs/Model1.md): DRAM refresh while the TEST signal is active
- [Cassette examples](../README.md)
