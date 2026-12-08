# ComprehensiveKeyboard Example

Reports every press and release on the Model I keyboard with its timing, lists the keys that are held together and prints key rates, counts by kind and a status with the key matrix at intervals.

## What You'll Learn

- How to handle presses and releases from one `changes()` iterator
- How to track held keys by their index in the matrix, since the value of a key depends on SHIFT
- How to count keys by kind and work out a rate
- How to read the matrix as it is now with `readState()`, `readRow()` and `isShiftPressed()`, without touching what `changes()` compares with

## What It Does

`loop()` scans the keyboard about every 10 ms with `keyboard.changes()`:

- **Press**: prints the running number of the press, the key, the time since the press before it, the number of keys held if there is more than one, and `+SHIFT` if SHIFT is down in that scan, also when it went down in the same scan as the key. The first press has no press before it and shows no time.
- **Release**: prints the key with the value it was pressed with.
- **Combination**: while more than one key is held, lists the held keys every 100 ms.
- **Typing analysis**: when keys were pressed since the last one, at most every 5 seconds: keys per minute and per second over the whole session and the share of each kind of key.
- **Diagnostics**: every 10 seconds: whether a key was pressed in the last 5 seconds, or how long the keyboard has been idle, counted from the start until the first press, the time between two scans and the number of keys held. Then the matrix as it is at that moment: the eight rows in hex from `readState()`, row 7 from `readRow()`, where SHIFT is bit 0, and whether `isShiftPressed()` finds SHIFT down. These read the keyboard directly and leave the state that `changes()` compares with alone, so no press or release is lost to them.
- **Session statistics**: every 30 seconds, once a key was pressed: the counts by kind.

The kinds are letters (`Alpha`), digits (`Numeric`), keys without a character such as ENTER, BREAK, CLEAR, the arrows and SHIFT (`Control`), and the other characters, the space among them (`Special`).

```cpp
    // Add to the held keys. A key is tracked by its index in the matrix (0-63):
    // its value depends on SHIFT, which can change before the key is released.
    if (keyState.currentKeys[keyIndex] == 0)
    {
        keyState.currentKeys[keyIndex] = keyValue;
        keyState.keyCount++;
    }
```

Each scan reads SHIFT before it reports a key, so that a key that goes down in the same scan as SHIFT is marked `+SHIFT` as well:

```cpp
    // SHIFT as it is in this scan, for every key reported in it: the
    // iterator reaches SHIFT, the last key of the matrix, after the others
    keyState.shiftPressed = it.isShiftPressed();
```

When `Model1.activateTestSignal()` refuses the bus, the sketch prints `The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)` and stops: it attaches no logger to `Model1`, which would log the reason, and without the bus every read returns 0.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch prints `Pin 17 still reads LOW: the Model I appears to be off, ...` and takes the bus all the same: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs.

The sketch keeps the TEST signal active for as long as it runs, which holds the Model I's CPU off the bus: the Model I itself does not react to the keys in that time. It calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the library refreshes the Model I's dynamic RAM.

## Sample Output

After pressing A, then holding SHIFT and pressing B. `N` stands for a value that varies. The line about pin 17 at the top is that of a start in the Power Order, with the Model I still off: the sketch waits until pin 17 reads HIGH, and 2 seconds more, before it goes on.

```
Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on
=== Comprehensive Keyboard Example ===
Advanced keyboard analysis and diagnostics
Press keys on the TRS-80 keyboard for detailed analysis...

Key press #1: 'a' (0x61)
Key released: 'a' (0x61)
Key press #2: [SHIFT] (0x81) | Time: +N ms
Key press #3: 'B' (0x42) | Time: +N ms | Chord: 2 keys | +SHIFT
Key combination detected: 'B' (0x42) + [SHIFT] (0x81)
Key released: 'B' (0x42)
Key released: [SHIFT] (0x81)
--- Typing Analysis ---
Keys per minute: N.N
Keys per second: N.NN
Key distribution - Alpha: N.N%, Numeric: N.N%, Special: N.N%, Control: N.N%

--- Keyboard Diagnostics ---
Keyboard active
Scan interval: N ms
Currently pressed keys: N
Key matrix, rows 0-7: 00 00 00 00 00 00 00 00
Row 7, SHIFT in bit 0: 0x00
SHIFT down now: no

=== Session Statistics ===
Session time: N seconds
Total key presses: N
Alpha keys: N
Numeric keys: N
Special keys: N
Control keys: N
========================
```

When SHIFT and B go down within the same scan, B comes first, as the iterator reaches SHIFT last, and is marked all the same: `Key press #2: 'B' (0x42) | Time: +N ms | +SHIFT`, then `Key press #3: [SHIFT] (0x81) | Time: +N ms | Chord: 2 keys`.

The `Key combination detected` line repeats for as long as the keys are held. Without a recent key the diagnostics print `Keyboard idle for N seconds` or `Keyboard idle for >30 seconds`. The matrix lines above are those of a keyboard with no key down; with SHIFT held they read `Row 7, SHIFT in bit 0: 0x01` and `SHIFT down now: yes`, and the last row of the matrix reads `01`.

## See Also

- [SimpleKeyboard](../SimpleKeyboard/README.md): key presses only, read in two ways
- [Keyboard](../../../../docs/Keyboard.md) and [KeyboardChangeIterator](../../../../docs/KeyboardChangeIterator.md): reference of the two classes
- [Keyboard examples](../README.md)
