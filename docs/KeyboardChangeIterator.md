# KeyboardChangeIterator

Walks the differences between two snapshots of the TRS-80 keyboard matrix, one
changed key at a time. `Keyboard::changes()` hands you one; you rarely
construct it yourself. The matrix is 8 rows of 8 columns, held as eight bytes.
Comparing two snapshots byte by byte would mean 64 tests and a lot of
bookkeeping in the caller; this does that walk once and reports only the keys
that actually moved.

## Table of Contents

- [Constructor](#constructor)
- [Iterating](#iterating)
- [Identifying the Key](#identifying-the-key)
- [Special Keys](#special-keys)
- [Key Map](#key-map)
- [What Changed](#what-changed)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
KeyboardChangeIterator(const uint8_t *previous, const uint8_t *current);
```

Takes two keyboard states of `KeyboardChangeIterator::ROWS` (8) bytes each: one byte for each row of the matrix, bit `n` of it set while the key in column `n` is down. Both are copied, and the iterator is put on the first key that differs. With a null pointer for either state the iterator has no changes.

`Keyboard::changes()` constructs the iterator from the state it saved and the state it has just read. Construct one yourself to compare two states of your own, such as two read with `Keyboard::readState()`.

## Iterating

```cpp
bool hasNext() const; // The iterator is on a change
void next();          // Advance to the next change
```

The changes come in the order of the matrix: row 0 to 7, and column 0 to 7
within a row. The iterator starts on the first change, so the accessors are
read first and `next()` is called last. `keyboard` is an instance of
`Keyboard`:

```cpp
KeyboardChangeIterator it = keyboard.changes();
while (it.hasNext()) {
    // ... read the accessors here
    it.next();
}
```

Calling `next()` before reading skips the first change.

## Identifying the Key

```cpp
uint8_t keyIndex() const; // Linear index, 0-63
uint8_t row() const;      // Matrix row, 0-7
uint8_t column() const;   // Matrix column, 0-7
uint8_t keyValue() const; // Character of the key, or one of the KEY_* values
String keyName() const;   // Human-readable name, e.g. "ENTER", "BREAK"
```

`keyIndex()` is `row() * 8 + column()`. Row `n` of the matrix is the byte the
Model I has at address `0x3800 + (1 << n)`, and the column is the bit in it.

`keyValue()` returns the character of the key from the lookup table of
this library, lower case without shift and upper case or the shifted symbol
with it, or one of the values under [Special Keys](#special-keys). It is not a
code the Model I itself uses. The [Key Map](#key-map) has every value.

`keyName()` returns a name for the key as an Arduino `String`, which is what
you want for logging: `ENTER`, `CLEAR`, `BREAK`, `UP`, `DOWN`, `LEFT`, `RIGHT`,
`SPACE` or `SHIFT` for the keys without a character, the character itself for
every other key (`a`, `A`, `!`), and the value in lower-case hex (`0xc2`) for a
position of the matrix that has no key. A `String` takes its text from the
heap, so do not ask for names in a loop that has to be fast.

A key that was just pressed is looked up with the shift state of the current
snapshot. A key that was released is looked up with the shift state of the
previous snapshot, in which it was still held, so that a key released in the
same scan as shift reports what it reported when it was pressed. Two snapshots
cannot tell what shift was at the time of the press: when shift changes in a
scan of its own while the key is held, press and release report different
values. `keyIndex()` does not depend on shift and identifies the key in both.

## Special Keys

The keys that have no character report one of these class constants:

| Constant                            | Value | Decimal | Key         |
| ----------------------------------- | ----- | ------- | ----------- |
| `KeyboardChangeIterator::KEY_SPACE` | 0x20  | 32      | Space bar   |
| `KeyboardChangeIterator::KEY_SHIFT` | 0x81  | 129     | Shift       |
| `KeyboardChangeIterator::KEY_ENTER` | 0xB0  | 176     | Enter       |
| `KeyboardChangeIterator::KEY_BREAK` | 0xB1  | 177     | Break       |
| `KeyboardChangeIterator::KEY_CLEAR` | 0xB2  | 178     | Clear       |
| `KeyboardChangeIterator::KEY_RIGHT` | 0xD7  | 215     | Right arrow |
| `KeyboardChangeIterator::KEY_LEFT`  | 0xD8  | 216     | Left arrow  |
| `KeyboardChangeIterator::KEY_DOWN`  | 0xD9  | 217     | Down arrow  |
| `KeyboardChangeIterator::KEY_UP`    | 0xDA  | 218     | Up arrow    |

None of these are the ASCII control codes: ENTER is 0xB0, not 0x0D, and BREAK is 0xB1, not 0x1B.

```cpp
KeyboardChangeIterator it = keyboard.changes();
while (it.hasNext()) {
    if (it.wasJustPressed() && it.keyValue() == KeyboardChangeIterator::KEY_ENTER) {
        Serial.println(F("ENTER"));
    }
    it.next();
}
```

They are constant expressions and can be used as `case` labels.

```cpp
static const __FlashStringHelper *specialKeyName(uint8_t keyValue);
```

`specialKeyName()` gives the name `keyName()` gives one of these keys, `ENTER`, `CLEAR`, `BREAK`, `UP`, `DOWN`, `LEFT`, `RIGHT`, `SPACE` or `SHIFT`, held in flash and for a value alone: it needs no iterator, so it names a value a sketch has stored. For any other value it returns `nullptr`. `Serial.print()` takes the name as it is, and no `String` is made:

```cpp
const __FlashStringHelper *name = KeyboardChangeIterator::specialKeyName(value);
Serial.print(name != nullptr ? name : F("UNKNOWN"));
```

## Key Map

What `keyValue()` returns for each position of the matrix, without shift:

| Row | Address | Column 0 | 1     | 2     | 3    | 4    | 5    | 6     | 7     |
| --- | ------- | -------- | ----- | ----- | ---- | ---- | ---- | ----- | ----- |
| 0   | 0x3801  | `@`      | `a`   | `b`   | `c`  | `d`  | `e`  | `f`   | `g`   |
| 1   | 0x3802  | `h`      | `i`   | `j`   | `k`  | `l`  | `m`  | `n`   | `o`   |
| 2   | 0x3804  | `p`      | `q`   | `r`   | `s`  | `t`  | `u`  | `v`   | `w`   |
| 3   | 0x3808  | `x`      | `y`   | `z`   | 0xC2 | 0xC3 | 0xC4 | 0xC5  | 0xC6  |
| 4   | 0x3810  | `0`      | `1`   | `2`   | `3`  | `4`  | `5`  | `6`   | `7`   |
| 5   | 0x3820  | `8`      | `9`   | `:`   | `;`  | `,`  | `-`  | `.`   | `/`   |
| 6   | 0x3840  | ENTER    | CLEAR | BREAK | UP   | DOWN | LEFT | RIGHT | SPACE |
| 7   | 0x3880  | SHIFT    | 0xC7  | 0xC8  | 0xC9 | 0xCA | 0xCB | 0xCC  | 0xCD  |

With shift, the letters are upper case (`A` to `Z`), rows 4 and 5 give the characters below, and every other position gives what it gives without shift:

| Row | Column 0 | 1   | 2   | 3   | 4   | 5   | 6   | 7   |
| --- | -------- | --- | --- | --- | --- | --- | --- | --- |
| 4   | `0`      | `!` | `"` | `#` | `$` | `%` | `&` | `'` |
| 5   | `(`      | `)` | `*` | `+` | `<` | `=` | `>` | `?` |

The values 0xC2 to 0xCD stand for the twelve positions of the matrix that have no key. They are different from each other, so that a position that reads as pressed all the same can be told from the others.

## What Changed

```cpp
bool wasPressed() const;     // Down in the previous snapshot
bool isPressed() const;      // Down in the current snapshot
bool wasJustPressed() const; // Released -> pressed
bool wasReleased() const;    // Pressed -> released
bool isShiftPressed() const; // Shift is down in the current snapshot
```

`wasJustPressed()` and `wasReleased()` are the two you normally want; the other
two are the raw states they are derived from.

`isShiftPressed()` reports the state of shift in the current snapshot
regardless of which key the iterator is sitting on, and past the last change
as well, so a shifted keypress can be recognised without tracking shift
separately.

## Notes

- **Read only while `hasNext()` is true.** Past the last change there is no
  key: `keyIndex()`, `row()`, `column()` and `keyValue()` return 0, the four
  state queries return false, `keyName()` is empty, and `next()` does nothing.
- The snapshots are copied into the iterator on construction, so the caller's
  buffers may be reused immediately.
- Both snapshots are `KeyboardChangeIterator::ROWS` bytes, 8, one for each row
  of the matrix. The shift key is in row `SHIFT_ROW`, 7, at the bit
  `SHIFT_MASK`, 0x01; with its position an iterator takes
  19 bytes, as the compiler counts them, on the stack of the function that
  holds it.
- The iterator reads no hardware and logs nothing. It needs neither the bus
  nor a `Keyboard`.

## Example

```cpp
// Model1.h comes before Keyboard.h: Arduino's own Keyboard library has a
// Keyboard.h too, and a sketch that includes Keyboard.h first gets that one
#include <Model1.h>
#include <Keyboard.h>

Keyboard keyboard;

// Refreshes the Model I's RAM while the TEST* signal is active (Timer 2)
ISR(TIMER2_COMPA_vect)
{
    Model1.nextUpdate();
}

void setup()
{
    Serial.begin(115200);

    // Runs at reset: switch the Arduino on, then the Model I, and press reset once the Model I runs (PinMapping.md#power-order)
    // Timer 2 refresh: this sketch holds the bus for as long as it runs
    Model1.begin(2);
    if (!Model1.activateTestSignal())
    {
        Serial.println(F("The bus was not taken; attach a logger to see why"));
        while (true)
        {
        }
    }

    keyboard.update(); // The keys that are down now are the starting point
}

void loop()
{
    KeyboardChangeIterator it = keyboard.changes();
    while (it.hasNext())
    {
        switch (it.keyValue())
        {
        case KeyboardChangeIterator::KEY_SHIFT:
            break; // Shift by itself is not reported
        case KeyboardChangeIterator::KEY_ENTER:
            if (it.wasJustPressed())
            {
                Serial.println();
            }
            break;
        default:
            if (it.wasJustPressed())
            {
                Serial.print(it.keyName());
                Serial.print(' ');
            }
            break;
        }
        it.next();
    }

    delay(50);
}
```

## See Also

- [Keyboard](Keyboard.md) - produces the snapshots and hands out the iterator
- [Model1](Model1.md) - the bus access underneath
- [Keyboard examples](../examples/Model1/Keyboard) - sketches that use the iterator
- [Troubleshooting](Troubleshooting.md) - what to check when the Model I does not answer, and what each log line means
