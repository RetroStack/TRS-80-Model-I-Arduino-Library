# KeyboardChangeIterator

Walks the differences between two snapshots of the TRS-80 keyboard matrix, one
changed key at a time. `Keyboard::changes()` hands you one; you rarely
construct it yourself.

The matrix is 8 rows of 8 columns, held as eight bytes. Comparing two snapshots
byte by byte would mean 64 tests and a lot of bookkeeping in the caller; this
does that walk once and reports only the keys that actually moved.

## Table of Contents

- [Iterating](#iterating)
- [Identifying the Key](#identifying-the-key)
- [Special Keys](#special-keys)
- [What Changed](#what-changed)
- [Notes](#notes)
- [See Also](#see-also)

## Iterating

```cpp
bool hasNext() const; // The iterator is on a change
void next();          // Advance to the next change
```

The iterator starts on the first change, so the accessors are read first and
`next()` is called last. `keyboard` is an instance of `Keyboard`:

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

`keyName()` returns the name printed on the key, which is what you want for
logging. `keyValue()` returns the character of the key from the lookup tables of
this library, lower case without shift and upper case or the shifted symbol
with it, or one of the values under [Special Keys](#special-keys). It is not a
code the Model 1 itself uses.

A key that was just pressed is looked up with the shift state of the current
snapshot. A key that was released is looked up with the shift state of the
previous snapshot, in which it was still held, so that a key released in the
same scan as shift reports what it reported when it was pressed. Two snapshots
cannot tell what shift was at the time of the press: when shift changes in a
scan of its own while the key is held, press and release report different
values. `keyIndex()` does not depend on shift and identifies the key in both.

## Special Keys

The keys that have no character report one of these class constants:

```cpp
KeyboardChangeIterator::KEY_SPACE // 0x20
KeyboardChangeIterator::KEY_SHIFT // 0x81
KeyboardChangeIterator::KEY_ENTER // 0xB0
KeyboardChangeIterator::KEY_BREAK // 0xB1
KeyboardChangeIterator::KEY_CLEAR // 0xB2
KeyboardChangeIterator::KEY_RIGHT // 0xD7
KeyboardChangeIterator::KEY_LEFT  // 0xD8
KeyboardChangeIterator::KEY_DOWN  // 0xD9
KeyboardChangeIterator::KEY_UP    // 0xDA
```

```cpp
if (it.wasJustPressed() && it.keyValue() == KeyboardChangeIterator::KEY_ENTER) {
    // ...
}
```

They are constant expressions and can be used as `case` labels.

## What Changed

```cpp
bool wasPressed() const;     // Down in the previous snapshot
bool isPressed() const;      // Down in the current snapshot
bool wasJustPressed() const; // Released -> pressed
bool wasReleased() const;    // Pressed -> released
bool isShiftPressed() const; // Shift is down right now
```

`wasJustPressed()` and `wasReleased()` are the two you normally want; the other
two are the raw states they are derived from.

`isShiftPressed()` reports the current state of shift regardless of which key
the iterator is sitting on, so a shifted keypress can be recognised without
tracking shift separately.

## Notes

- **Read only while `hasNext()` is true.** Past the last change there is no
  key: `keyIndex()`, `row()`, `column()` and `keyValue()` return 0, the four
  state queries return false, `keyName()` is empty, and `next()` does nothing.
- The snapshots are copied into the iterator on construction, so the caller's
  buffers may be reused immediately.
- Both snapshots are `KeyboardChangeIterator::ROWS` bytes, 8, one for each row
  of the matrix; the iterator adds a few bytes of position state.

## See Also

- [Keyboard](Keyboard.md) - produces the snapshots and hands out the iterator
- [Model1](Model1.md) - the bus access underneath
