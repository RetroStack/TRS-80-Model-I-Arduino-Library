# Keyboard

The `Keyboard` class provides high-level access to the TRS-80 Model I keyboard. It abstracts the 8x8 keyboard matrix mapped into memory and provides methods to check which keys are pressed, track changes, and retrieve key codes. It uses the `Model1` object to read memory addresses corresponding to each keyboard row. The associated [`KeyboardChangeIterator`](KeyboardChangeIterator.md) helps enumerate which keys have changed since the last scan.

## Table of Contents

- [Constructor](#constructor)
- [Configuration Methods](#configuration-methods)
  - [setLogger](#void-setloggerilogger-logger)
  - [getLogger](#ilogger-getlogger-const)
- [Keyboard State Methods](#keyboard-state-methods)
  - [isKeyPressed](#bool-iskeypressed-const)
  - [update](#bool-update)
  - [getFirstJustPressedKey](#uint8_t-getfirstjustpressedkey)
  - [changes](#keyboardchangeiterator-changes)
- [Live Queries](#live-queries)
  - [isKeyPressed (row, column)](#bool-iskeypresseduint8_t-row-uint8_t-column-const)
  - [readRow](#uint8_t-readrowuint8_t-row-const)
  - [readState](#bool-readstateuint8_t-statekeyboardchangeiteratorrows-const)
  - [isShiftPressed](#bool-isshiftpressed-const)
- [KeyboardChangeIterator](#keyboardchangeiterator)
- [Special Key Codes](#special-key-codes)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
Keyboard();
```

Creates a new Keyboard instance with a saved state in which no key is down. The constructor touches no hardware, so a `Keyboard` can be a global object: `Keyboard keyboard;`, which is the object the samples on this page use. An object takes 10 bytes of SRAM, as the compiler counts them.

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

When the bus is not mutable, the keyboard cannot be read. Each of the four methods then checks once, logs one error through the logger in use, reads nothing and reports nothing: `isKeyPressed()` returns false, `changes()` has no changes, `getFirstJustPressedKey()` returns 0, and the saved state stays as it was. The error names the method that made the check, as in `Keyboard: changes(): bus is not mutable; call Model1.activateTestSignal() first`; that is `changes()` for `getFirstJustPressedKey()` as well.

### `bool isKeyPressed() const`

Returns `true` if any key on the keyboard is currently pressed. It reads all eight rows with one memory read and leaves the saved state alone, so it does not take a change away from the three methods below.

**Returns:** true if any key is currently pressed, false otherwise

### `bool update()`

Scans the keyboard and saves the current state internally for change detection. It reports nothing: whatever changed since the scan before is forgotten.

**Returns:** true when the keyboard was scanned, false when the bus is not mutable and the saved state stayed as it was

_Call this function once before starting to read state to make sure the last state is up to date._

### `uint8_t getFirstJustPressedKey()`

Scans the keyboard and returns the first key that went down since the scan before. The scan becomes the saved state, so every other change in it is gone: a second key that went down, and every release.

**Returns:** The value of that key, as [`keyValue()`](KeyboardChangeIterator.md#identifying-the-key) of the iterator gives it: its character or one of the [key codes](KeyboardChangeIterator.md#special-keys). 0 if no key was just pressed

_"First" is the first in the order of the matrix, row 0 to 7 and column 0 to 7 in a row, not the first in time. If you want to get a full picture, use the `changes()` function._

### `KeyboardChangeIterator changes()`

Scans the keyboard and returns an iterator over the keys whose state differs from the saved state: every key that changed since the last call to `update()`, `changes()`, or `getFirstJustPressedKey()`. The scan becomes the saved state.

**Returns:** Iterator for enumerating key state changes; it holds copies of both states and stays valid whatever is called next

Use this to detect both presses and releases of all keys that have changed.

## Live Queries

These four read the matrix as it is at the moment of the call. They do not touch the state that `update()`, `changes()` and `getFirstJustPressedKey()` compare with, so they can be called as often as needed, between those calls as well, and no change is lost to them. They also see what the change methods cannot: a key that was already down at the first `update()` never shows up in `changes()`, and is reported here.

`isKeyPressed(row, column)`, `readRow()` and `isShiftPressed()` each check the bus once and read one row. When the bus is not mutable each logs one error, under the name of `readRow()` for all three, and reports the key as not pressed. A row or column above 7 is logged as one error and reported as not pressed, without a bus access. `readState()` checks the bus once and reads all eight rows; when the bus is not mutable it logs one error under its own name, returns `false` and leaves the array as it was.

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

### `bool readState(uint8_t (&state)[KeyboardChangeIterator::ROWS]) const`

Reads all eight rows as they are now into a keyboard state: byte `n` of the array is row `n`, as `readRow(n)` gives it. A refusal is one error in the log and a `false`, where eight `readRow()` calls would log eight errors and return rows of zeros, which look like a keyboard with no key down. Two states read this way can be compared with a [KeyboardChangeIterator](KeyboardChangeIterator.md#constructor) of your own.

**Parameters:**

- `state`: Array of `KeyboardChangeIterator::ROWS` (8) bytes that receives the rows

**Returns:** true when the rows were read, false when the bus is not mutable and `state` stayed as it was

```cpp
uint8_t before[KeyboardChangeIterator::ROWS];
uint8_t after[KeyboardChangeIterator::ROWS];

if (keyboard.readState(before))
{
    delay(500);
    if (keyboard.readState(after))
    {
        KeyboardChangeIterator it(before, after);
        // Walk what changed in the half second
    }
}
```

### `bool isShiftPressed() const`

Returns `true` if the SHIFT key is down now. It is the key at row 7, column 0.

```cpp
keyboard.update(); // SHIFT may be down already; changes() will not report it

if (keyboard.isShiftPressed())
{
    // Held right now
}
```

## KeyboardChangeIterator

`changes()` returns a [KeyboardChangeIterator](KeyboardChangeIterator.md), which inspects the differences between two keyboard states and allows iteration through all changed keys. Its page describes its methods: how to iterate, which key the iterator is on, what changed, and the value and the name of the key.

```cpp
KeyboardChangeIterator it = keyboard.changes();
while (it.hasNext()) {
    String name = it.keyName();  // e.g., "ENTER", "a", "SPACE"
    Serial.print(F("Key: "));
    Serial.println(name);
    it.next();
}
```

## Special Key Codes

In addition to standard ASCII characters, some keys have unique codes. They are constants of the `KeyboardChangeIterator` class, for the values of `keyValue()` and of `getFirstJustPressedKey()`. [Special Keys](KeyboardChangeIterator.md#special-keys) lists them, and the [key map](KeyboardChangeIterator.md#key-map) has the value of every position of the matrix, with and without Shift.

```cpp
uint8_t key = keyboard.getFirstJustPressedKey();
if (key == KeyboardChangeIterator::KEY_ENTER) {
  Serial.println(F("ENTER"));
}
```

## Notes

- Always call `Model1.activateTestSignal()` before reading keyboard state.
- One lookup table maps each matrix position to a character or code; Shift gives the upper-case letters and the symbols of rows 4 and 5. The [key map](KeyboardChangeIterator.md#key-map) has every value.
- Nothing is debounced: a scan reports the matrix as it reads at that moment. A pause between two scans, as in the example, is the usual way to keep a bouncing contact from showing up as several presses.
- A full scan, in `update()`, `changes()` and `getFirstJustPressedKey()`, is eight memory reads, one for each row.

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

    // Take the keys that are down now as the starting point
    keyboard.update();
}

void loop()
{
    // Iterate through all changed keys. This is the one call per pass that
    // takes the changes: update() or getFirstJustPressedKey() here as well
    // would leave it nothing to report.
    KeyboardChangeIterator it = keyboard.changes();
    while (it.hasNext())
    {
        if (it.wasJustPressed())
        {
            Serial.print(F("Key pressed: "));
            Serial.print(it.keyName()); // Human-readable name
            Serial.print(F(" (0x"));
            Serial.print(it.keyValue(), HEX);
            Serial.print(F(") at row "));
            Serial.print(it.row());
            Serial.print(F(", col "));
            Serial.print(it.column());

            if (it.isShiftPressed())
            {
                Serial.print(F(" (with Shift)"));
            }
            Serial.println();
        }

        if (it.wasReleased())
        {
            Serial.print(F("Key released: "));
            Serial.print(it.keyName()); // Human-readable name
            Serial.print(F(" (0x"));
            Serial.print(it.keyValue(), HEX);
            Serial.println(F(")"));
        }

        it.next();
    }

    delay(50); // Small delay for debouncing
}
```

## See Also

- [KeyboardChangeIterator](KeyboardChangeIterator.md) - the iterator that `changes()` returns, the key codes and the key map
- [Model1](Model1.md) - takes the bus that every scan needs
- [ILogger](ILogger.md) - the loggers that `setLogger()` takes
- [Keyboard examples](../examples/Model1/Keyboard) - sketches that read the keyboard
- [Troubleshooting](Troubleshooting.md) - what to check when the Model I does not answer, and what each log line means
