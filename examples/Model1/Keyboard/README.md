# Keyboard Examples

Two sketches that read the keyboard of the Model I with the `Keyboard` class and report the keys on Serial.

## What You'll Learn

- How `changes()` reports every key that went down or up since the last scan, and how `getFirstJustPressedKey()` reports one
- What value a key is reported with: its character, uppercase while SHIFT is down, or a `KEY_*` value for keys without a character
- How to track the keys that are held
- How to read the matrix as it is now, beside the changes

## What It Does

| Sketch                                                   | What it does                                                                                                                             |
| -------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------- |
| [SimpleKeyboard](SimpleKeyboard/README.md)               | Prints every key press twice, once from each of the two ways to read the keyboard, with the kind of key.                                 |
| [ComprehensiveKeyboard](ComprehensiveKeyboard/README.md) | Prints presses and releases with timing and held keys, and every few seconds key rates, counts by kind and a status with the key matrix. |

The keyboard is a matrix of 8 rows by 8 columns in the Model I's memory map from 0x3800. SHIFT is its only modifier key.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- A TRS-80 Model I that is switched on, connected to the Mega through the M1Shield or wired as in the [Pin Mapping](../../../docs/PinMapping.md).
- Serial Monitor at 115200 baud.

Both sketches keep the TEST signal active for as long as they run, which holds the Model I's CPU off the bus: the Model I itself does not react to the keys in that time. They call `Model1.begin(2)` and define `ISR(TIMER2_COMPA_vect)`, so the Model I's dynamic RAM is refreshed.

## See Also

- [Keyboard](../../../docs/Keyboard.md) and [KeyboardChangeIterator](../../../docs/KeyboardChangeIterator.md): reference of the two classes
- [Video examples](../Video/README.md): output on the Model I screen
- [Model1 interface examples](../README.md)
