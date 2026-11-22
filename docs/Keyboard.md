# Keyboard Class

The `Keyboard` class provides high-level access to the TRS-80 Model I keyboard. It abstracts the 8x8 keyboard matrix mapped into memory and provides methods to check which keys are pressed, track changes, and retrieve key codes. It uses the `Model1` object to read memory addresses corresponding to each keyboard row.

## Table of Contents

- [Overview](#overview)
- [Constructor](#constructor)
- [Configuration Methods](#configuration-methods)
  - [setLogger](#void-setloggerilogger-logger)
  - [getLogger](#ilogger-getlogger-const)
- [Keyboard State Methods](#keyboard-state-methods)
  - [isKeyPressed](#bool-iskeypressed-const)
  - [update](#void-update)
  - [getFirstJustPressedKey](#uint8_t-getfirstjustpressedkey)
  - [changes](#keyboardchangeiterator-changes)
- [Live Queries](#live-queries)
  - [isKeyPressed (row, column)](#bool-iskeypresseduint8_t-row-uint8_t-column-const)
  - [readRow](#uint8_t-readrowuint8_t-row-const)
  - [isShiftPressed](#bool-isshiftpressed-const)
- [KeyboardChangeIterator Class](#keyboardchangeiterator-class)
  - [Constructor](#keyboardchangeiterator-constructor)
  - [Navigation Methods](#navigation-methods)
  - [State Query Methods](#state-query-methods)
  - [Key Information Methods](#key-information-methods)
- [Special Key Codes](#special-key-codes)
- [Notes](#notes)
- [Example](#example)

## Overview

The `Keyboard` class provides high-level access to the TRS-80 Model I keyboard. It abstracts the 8x8 keyboard matrix mapped into memory and provides methods to check which keys are pressed, track changes, and retrieve key codes. The associated `KeyboardChangeIterator` helps enumerate which keys have changed since the last scan.

## Constructor

```cpp
Keyboard();
```

Creates a new Keyboard instance with a saved state in which no key is down. The constructor touches no hardware, so a `Keyboard` can be a global object: `Keyboard keyboard;`, which is the object the samples on this page use. An object takes 10 bytes of SRAM.

Reading the keyboard needs the bus: call `Model1.begin()` and `Model1.activateTestSignal()` first. The keyboard is read through memory: row `n` of the matrix at address `0x3800 + (1 << n)`, and all rows at once at 0x38FF.

## Configuration Methods

### `void setLogger(ILogger &logger)`

Sets the logger used for errors and warnings.

**Parameters:**

- `logger`: Reference to an ILogger implementation

_This is often useful for debugging as it tells what went wrong._

Without a logger of its own, a Keyboard logs to the logger of `Model1`, so `Model1.setLogger()` alone is enough to see its errors.

### `ILogger *getLogger() const`

Returns the logger in use: the one set with `setLogger()`, else the one of `Model1`.

**Returns:** The logger, or `nullptr` when neither has one

## Keyboard State Methods

`update()`, `changes()` and `getFirstJustPressedKey()` each scan the keyboard and keep that scan as the state the next call compares with. A change is therefore reported once, to whichever of them is called first: call `update()` once in `setup()`, and one of the other two per pass of `loop()`. Calling `update()` in every pass leaves the call after it nothing to report, and `getFirstJustPressedKey()` followed by `changes()` leaves the iterator empty.

When the bus is not mutable, the keyboard cannot be read. Each of the four methods then checks once, logs one error through the logger in use, reads nothing and reports nothing: `isKeyPressed()` returns false, `changes()` has no changes, `getFirstJustPressedKey()` returns 0, and the saved state stays as it was.

### `bool isKeyPressed() const`

Returns `true` if any key on the keyboard is currently pressed. It reads all eight rows with one memory read and leaves the saved state alone, so it does not take a change away from the three methods below.

**Returns:** true if any key is currently pressed, false otherwise

### `void update()`

Scans the keyboard and saves the current state internally for change detection. It reports nothing: whatever changed since the scan before is forgotten.

_Call this function once before starting to read state to make sure the last state is up to date._

### `uint8_t getFirstJustPressedKey()`

Scans the keyboard and returns the first key that went down since the scan before. The scan becomes the saved state, so every other change in it is gone: a second key that went down, and every release.

**Returns:** The value of that key, as [`keyValue()`](KeyboardChangeIterator.md#identifying-the-key) of the iterator gives it: its character or one of the [key codes](#special-key-codes). 0 if no key was just pressed

_"First" is the first in the order of the matrix, row 0 to 7 and column 0 to 7 in a row, not the first in time. If you want to get a full picture, use the `changes()` function._

### `KeyboardChangeIterator changes()`

Scans the keyboard and returns an iterator over the keys whose state differs from the saved state: every key that changed since the last call to `update()`, `changes()`, or `getFirstJustPressedKey()`. The scan becomes the saved state.

**Returns:** Iterator for enumerating key state changes; it holds copies of both states and stays valid whatever is called next

Use this to detect both presses and releases of all keys that have changed.

## Live Queries

These three read the matrix as it is at the moment of the call. They do not touch the state that `update()`, `changes()` and `getFirstJustPressedKey()` compare with, so they can be called as often as needed, between those calls as well, and no change is lost to them. They also see what the change methods cannot: a key that was already down at the first `update()` never shows up in `changes()`, and is reported here.

Each call checks the bus once and reads one row. When the bus is not mutable it logs one error and reports the key as not pressed. A row or column above 7 is logged as one error and reported as not pressed, without a bus access.

### `bool isKeyPressed(uint8_t row, uint8_t column) const`

Returns `true` if the key at a position of the matrix is down now.

**Parameters:**

- `row`: Row of the matrix (0-7); row `n` is read at address `0x3800 + (1 << n)`
- `column`: Column of the matrix (0-7), which is the bit of the row

**Returns:** true if that key is down, false otherwise, when refused or out of range

`row()` and `column()` of a `KeyboardChangeIterator` give the position of a key in the same terms.

### `uint8_t readRow(uint8_t row) const`

Returns the eight keys of a row as they are now.

**Parameters:**

- `row`: Row of the matrix (0-7)

**Returns:** One bit per column, bit 0 for column 0, set while the key is down; 0 when refused or out of range

### `bool isShiftPressed() const`

Returns `true` if the SHIFT key is down now. It is the key at row 7, column 0.

```cpp
keyboard.update(); // SHIFT may be down already; changes() will not report it

if (keyboard.isShiftPressed())
{
    // Held right now
}
```

## KeyboardChangeIterator Class

The `KeyboardChangeIterator` inspects the differences between two keyboard states and allows iteration through all changed keys.

### KeyboardChangeIterator Constructor

```cpp
KeyboardChangeIterator(const uint8_t *previous, const uint8_t *current);
```

**Parameters:**

- `previous`: Previous keyboard state array (8 bytes)
- `current`: Current keyboard state array (8 bytes)

_Typically created via `Keyboard::changes()` rather than directly._

### Navigation Methods

#### `bool hasNext() const`

Returns true while the iterator is on a changed key. The iterator starts on the first change, so read the key first and call `next()` after.

**Returns:** true if the iterator is on a change

#### `void next()`

Moves the iterator to the next changed key. Past the last change it does nothing.

### State Query Methods

#### `bool wasJustPressed() const`

Returns true if the current key was previously released and is now pressed.

**Returns:** true if key was just pressed

#### `bool wasReleased() const`

Returns true if the current key was previously pressed and is now released.

**Returns:** true if key was just released

#### `bool wasPressed() const`

Returns true if the key was pressed in the previous state.

**Returns:** true if previously pressed

#### `bool isPressed() const`

Returns true if the key is pressed in the current state.

**Returns:** true if currently pressed

### Key Information Methods

#### `uint8_t keyValue() const`

Returns the key code from the lookup tables (ASCII or special code).

**Returns:** ASCII character or special key code; 0 when the iterator is past its last change

The code depends on Shift. A key that was just pressed is looked up with the Shift state of the current scan, a key that was released with the Shift state of the previous scan, the one it was still held in. So 1 pressed with Shift and released together with Shift is `!` both times. When Shift changes in a scan of its own between the press and the release of a key, the two codes still differ, because two scans are all the iterator has. Use `keyIndex()`, which does not depend on Shift, to pair a release with its press.

#### `String keyName() const`

Returns a human-readable name for the key, as an Arduino `String`.

**Returns:** String representation of the key name

- Special keys return descriptive names: "ENTER", "CLEAR", "BREAK", "UP", "DOWN", "LEFT", "RIGHT", "SPACE" and "SHIFT".
- Keys with a character return it as a single-character string: "a", "A", "1", "!", etc.
- The positions of the matrix that have no key return their value in hex notation, lower case: "0xc2" to "0xcd".

**Example:**
```cpp
KeyboardChangeIterator it = keyboard.changes();
while (it.hasNext()) {
    String name = it.keyName();  // e.g., "ENTER", "a", "SPACE"
    Serial.print(F("Key: "));
    Serial.println(name);
    it.next();
}
```

#### `uint8_t keyIndex() const`

Returns the linear key index (0-63) in the 8x8 matrix: `row() * 8 + column()`.

**Returns:** Key index (0-63)

#### `uint8_t row() const`

Returns the keyboard matrix row (0-7).

**Returns:** Row number (0-7)

#### `uint8_t column() const`

Returns the keyboard matrix column (0-7).

**Returns:** Column number (0-7)

#### `bool isShiftPressed() const`

Returns true if Shift is down in the current scan, whichever key the iterator is on.

**Returns:** true if Shift key is pressed

_This affects character case for letter keys._

## Special Key Codes

In addition to standard ASCII characters, some keys have unique codes. They are constants of the `KeyboardChangeIterator` class, for the values of `keyValue()` and of `getFirstJustPressedKey()`:

| Key                                 | Code | Hex Value | Description     |
| ----------------------------------- | ---- | --------- | --------------- |
| `KeyboardChangeIterator::KEY_SPACE` | 32   | 0x20      | Space character |
| `KeyboardChangeIterator::KEY_SHIFT` | 129  | 0x81      | Shift key       |
| `KeyboardChangeIterator::KEY_ENTER` | 176  | 0xB0      | Enter key       |
| `KeyboardChangeIterator::KEY_BREAK` | 177  | 0xB1      | Break key       |
| `KeyboardChangeIterator::KEY_CLEAR` | 178  | 0xB2      | Clear key       |
| `KeyboardChangeIterator::KEY_RIGHT` | 215  | 0xD7      | Right arrow     |
| `KeyboardChangeIterator::KEY_LEFT`  | 216  | 0xD8      | Left arrow      |
| `KeyboardChangeIterator::KEY_DOWN`  | 217  | 0xD9      | Down arrow      |
| `KeyboardChangeIterator::KEY_UP`    | 218  | 0xDA      | Up arrow        |

```cpp
uint8_t key = keyboard.getFirstJustPressedKey();
if (key == KeyboardChangeIterator::KEY_ENTER) {
  Serial.println(F("ENTER"));
}
```

None of these are the ASCII control codes: ENTER is 0xB0, not 0x0D, and BREAK is 0xB1, not 0x1B.

**Character Encoding:**

- A letter key gives the lower-case letter (`a` to `z`) without Shift and the upper-case letter (`A` to `Z`) with it
- A digit or symbol key gives its ASCII character without Shift and another symbol with Shift: `1` and `!`, `;` and `+`
- `@` and `0` give the same value with and without Shift
- The keys without a character use the codes above
- The twelve positions of the matrix that have no key give 0xC2 to 0xCD

The [key map](KeyboardChangeIterator.md#key-map) has every position of the matrix.

## Notes

- Always call `Model1.activateTestSignal()` before reading keyboard state.
- The lookup tables map matrix positions to characters or codes.
- Upper/lower case is determined by whether Shift is pressed.
- Nothing is debounced: a scan reports the matrix as it reads at that moment. A pause between two scans, as in the example, is the usual way to keep a bouncing contact from showing up as several presses.
- A full scan, in `update()`, `changes()` and `getFirstJustPressedKey()`, is eight memory reads, one for each row.

## Example

```cpp
#include <Model1.h>
#include <Keyboard.h>

Keyboard keyboard;

// Refreshes the Model I's RAM while the TEST* signal is active (Timer 2)
ISR(TIMER2_COMPA_vect) {
  Model1.nextUpdate();
}

void setup() {
  Serial.begin(115200);

  // Timer 2 refresh: this sketch holds the bus for as long as it runs
  Model1.begin(2);
  Model1.activateTestSignal();

  // Take the keys that are down now as the starting point
  keyboard.update();
}

void loop() {
  // Iterate through all changed keys. This is the one call per pass that
  // takes the changes: update() or getFirstJustPressedKey() here as well
  // would leave it nothing to report.
  KeyboardChangeIterator it = keyboard.changes();
  while (it.hasNext()) {
    if (it.wasJustPressed()) {
      Serial.print(F("Key pressed: "));
      Serial.print(it.keyName());        // Human-readable name
      Serial.print(F(" (0x"));
      Serial.print(it.keyValue(), HEX);
      Serial.print(F(") at row "));
      Serial.print(it.row());
      Serial.print(F(", col "));
      Serial.print(it.column());

      if (it.isShiftPressed()) {
        Serial.print(F(" (with Shift)"));
      }
      Serial.println();
    }

    if (it.wasReleased()) {
      Serial.print(F("Key released: "));
      Serial.print(it.keyName());        // Human-readable name
      Serial.print(F(" (0x"));
      Serial.print(it.keyValue(), HEX);
      Serial.println(F(")"));
    }

    it.next();
  }

  delay(50);  // Small delay for debouncing
}
```
