# SimpleKeyboard Example

Reports every key pressed on the Model I keyboard on Serial, read in two ways side by side.

## What You'll Learn

- How to get one pressed key with `getFirstJustPressedKey()`
- How to walk through all changes with `changes()` and a `KeyboardChangeIterator`
- Why each of the two ways needs a `Keyboard` object of its own
- How to recognize the keys without a character by their `KEY_*` values

## What It Does

`loop()` scans the keyboard about every 50 ms with two `Keyboard` objects. The first asks for one key, the first that went down since the last scan, or 0:

```cpp
    // Check for any key that was just pressed
    uint8_t pressedKey = simpleKeyboard.getFirstJustPressedKey();
```

The second asks for an iterator over every key that went down or up, and the sketch prints those that went down:

```cpp
    // Get all keyboard changes since the last scan
    KeyboardChangeIterator it = iteratorKeyboard.changes();
```

A `Keyboard` object remembers the keyboard as it last saw it, and reading the changes moves that memory on. Every key press is therefore reported once per object, which is why the sketch has two.

For each press the sketch prints the character, if the value is a printable one, the value in hex and a line that names the kind of key: `ENTER` (0xB0), `BREAK` (0xB1), `CLEAR` (0xB2), `SHIFT` (0x81), the four arrows (0xD7 to 0xDA), `SPACE`, number, uppercase or lowercase letter, or another printable character. A letter is lowercase unless SHIFT is down.

When `Model1.activateTestSignal()` refuses the bus, the sketch prints `The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)` and stops: it attaches no logger to `Model1`, which would log the reason, and without the bus every read returns 0.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

Switch the Arduino on first and the Model I right after it ([Power Order](../../../../docs/PinMapping.md#power-order)). When pin 17 reads LOW at the start, the sketch prints `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on` and waits up to 10 seconds for it to read HIGH, then 2 seconds more while the Model I starts up, before it takes the bus. When pin 17 still reads LOW after the 10 seconds, the sketch prints `Pin 17 still reads LOW: the Model I appears to be off, ...` and takes the bus all the same: a Model I without +5V on edge pin 39, or a pin 17 that is not wired to it, reads LOW as well. If the Model I was still off by then, press the reset button of the Arduino or of the shield once it runs.

The sketch keeps the TEST signal active for as long as it runs, which holds the Model I's CPU off the bus: the Model I itself does not react to the keys in that time. It calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the library refreshes the Model I's dynamic RAM.

## Sample Output

After pressing A, then ENTER. The line about pin 17 at the top is that of a start in the Power Order, with the Model I still off: the sketch waits until pin 17 reads HIGH, and 2 seconds more, before it goes on.

```
Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on
=== Simple Keyboard Example ===
Basic keyboard input demonstration
Press keys on the TRS-80 keyboard...

Key pressed (simple): 'a' (0x61)
  -> Letter (lowercase)
Key pressed (iterator): 'a' (0x61)
  -> Letter (lowercase)
Key pressed (simple): (0xB0)
  -> ENTER key
Key pressed (iterator): (0xB0)
  -> ENTER key
```

## See Also

- [ComprehensiveKeyboard](../ComprehensiveKeyboard/README.md): releases, held keys and statistics
- [Keyboard](../../../../docs/Keyboard.md) and [KeyboardChangeIterator](../../../../docs/KeyboardChangeIterator.md): reference of the two classes
- [Keyboard examples](../README.md)
