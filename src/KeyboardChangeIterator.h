/*
 * KeyboardChangeIterator.h - Iterator for keyboard state changes
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef KEYBOARD_CHANGE_ITERATOR_H
#define KEYBOARD_CHANGE_ITERATOR_H

#include <Arduino.h>

class KeyboardChangeIterator
{
public:
    // Values of keyValue() for the keys that have no character of their own
    enum
    {
        KEY_SPACE = 0x20, // Space bar
        KEY_SHIFT = 0x81, // Shift key
        KEY_ENTER = 0xB0, // Enter key
        KEY_BREAK = 0xB1, // Break key
        KEY_CLEAR = 0xB2, // Clear key
        KEY_RIGHT = 0xD7, // Right arrow
        KEY_LEFT = 0xD8,  // Left arrow
        KEY_DOWN = 0xD9,  // Down arrow
        KEY_UP = 0xDA     // Up arrow
    };

    static const uint8_t ROWS = 8;          // Rows of the keyboard matrix; a keyboard state is one byte for each of them
    static const uint8_t SHIFT_ROW = 7;     // Row of the shift key in the matrix, the one at 0x3880
    static const uint8_t SHIFT_MASK = 0x01; // Bit of the shift key in its row, column 0

private:
    uint8_t _previous[ROWS]; // Previous keyboard state for comparison
    uint8_t _current[ROWS];  // Current keyboard state for comparison
    uint8_t _byteIndex;      // Current byte being examined (0-7)
    uint8_t _bitMask;        // Current bit mask for change detection
    bool _found;             // True if a change has been found at current position

    static const uint8_t _lookupTable[8][8] PROGMEM; // Key values by row and column without shift

    void _advanceToNextChange(); // Move iterator to next keyboard state change
    uint8_t _bitIndex() const;   // Get bit index within current byte

public:
    KeyboardChangeIterator(const uint8_t *previous, const uint8_t *current); // Constructor with previous and current keyboard states

    // The iterator starts on the first change. Once hasNext() is false there
    // is no key: the accessors answer 0, false and an empty name, except
    // isShiftPressed(), which reads the shift key of the current state at any
    // position.

    bool hasNext() const; // Check if the iterator is on a change
    void next();          // Advance to next change

    uint8_t keyIndex() const; // Get linear key index (0-63)
    uint8_t row() const;      // Get keyboard row (0-7)
    uint8_t column() const;   // Get keyboard column (0-7)

    bool wasPressed() const;     // Check if key was pressed in previous state
    bool isPressed() const;      // Check if key is pressed in current state
    bool wasJustPressed() const; // Check if key was just pressed (transition from released to pressed)
    bool wasReleased() const;    // Check if key was just released (transition from pressed to released)

    uint8_t keyValue() const; // Get the character of the key or its KEY_* value, with the shift state of the snapshot it is down in
    String keyName() const;   // Get human-readable key name

    static const __FlashStringHelper *specialKeyName(uint8_t keyValue); // Get the name of a key without a character of its own, held in flash: ENTER, CLEAR, BREAK, UP, DOWN, LEFT, RIGHT, SPACE or SHIFT; nullptr for any other value

    bool isShiftPressed() const; // Check if the shift key is down in the current snapshot, at any position
};

#endif /* KEYBOARD_CHANGE_ITERATOR_H */
