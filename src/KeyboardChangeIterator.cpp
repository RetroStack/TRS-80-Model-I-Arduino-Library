/*
 * KeyboardChangeIterator.cpp - Iterator for keyboard state changes
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "KeyboardChangeIterator.h"
#include <string.h>

// Unused keys, but make them distinguishable in lookup table
constexpr uint8_t KEY_UNUSED_1 = 0xC2;
constexpr uint8_t KEY_UNUSED_2 = 0xC3;
constexpr uint8_t KEY_UNUSED_3 = 0xC4;
constexpr uint8_t KEY_UNUSED_4 = 0xC5;
constexpr uint8_t KEY_UNUSED_5 = 0xC6;
constexpr uint8_t KEY_UNUSED_6 = 0xC7;
constexpr uint8_t KEY_UNUSED_7 = 0xC8;
constexpr uint8_t KEY_UNUSED_8 = 0xC9;
constexpr uint8_t KEY_UNUSED_9 = 0xCA;
constexpr uint8_t KEY_UNUSED_10 = 0xCB;
constexpr uint8_t KEY_UNUSED_11 = 0xCC;
constexpr uint8_t KEY_UNUSED_12 = 0xCD;

// Key values by row and column without shift: lowercase letters
const uint8_t KeyboardChangeIterator::_lookupTable[8][8] PROGMEM = {
    {'@', 'a', 'b', 'c', 'd', 'e', 'f', 'g'},                                                                         // 3801
    {'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o'},                                                                         // 3802
    {'p', 'q', 'r', 's', 't', 'u', 'v', 'w'},                                                                         // 3804
    {'x', 'y', 'z', KEY_UNUSED_1, KEY_UNUSED_2, KEY_UNUSED_3, KEY_UNUSED_4, KEY_UNUSED_5},                            // 3808
    {'0', '1', '2', '3', '4', '5', '6', '7'},                                                                         // 3810
    {'8', '9', ':', ';', ',', '-', '.', '/'},                                                                         // 3820
    {KEY_ENTER, KEY_CLEAR, KEY_BREAK, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_SPACE},                              // 3840
    {KEY_SHIFT, KEY_UNUSED_6, KEY_UNUSED_7, KEY_UNUSED_8, KEY_UNUSED_9, KEY_UNUSED_10, KEY_UNUSED_11, KEY_UNUSED_12}, // 3880
};

// Key values by row and column while shift is down: uppercase letters
const uint8_t KeyboardChangeIterator::_lookupTableShift[8][8] PROGMEM = {
    {'@', 'A', 'B', 'C', 'D', 'E', 'F', 'G'},                                                                         // 3801
    {'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O'},                                                                         // 3802
    {'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W'},                                                                         // 3804
    {'X', 'Y', 'Z', KEY_UNUSED_1, KEY_UNUSED_2, KEY_UNUSED_3, KEY_UNUSED_4, KEY_UNUSED_5},                            // 3808
    {'0', '!', '"', '#', '$', '%', '&', '\''},                                                                        // 3810
    {'(', ')', '*', '+', '<', '=', '>', '?'},                                                                         // 3820
    {KEY_ENTER, KEY_CLEAR, KEY_BREAK, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_SPACE},                              // 3840
    {KEY_SHIFT, KEY_UNUSED_6, KEY_UNUSED_7, KEY_UNUSED_8, KEY_UNUSED_9, KEY_UNUSED_10, KEY_UNUSED_11, KEY_UNUSED_12}, // 3880
};

// Constructor with previous and current keyboard states
KeyboardChangeIterator::KeyboardChangeIterator(const uint8_t *previous, const uint8_t *current)
    : _byteIndex(0), _bitMask(1), _found(false)
{
    if (!previous || !current)
    {
        // Initialize with safe defaults if null pointers provided
        memset(_previous, 0, ROWS);
        memset(_current, 0, ROWS);
        return; // _found is already false, no changes to iterate
    }
    
    memcpy(_previous, previous, ROWS);
    memcpy(_current, current, ROWS);

    _advanceToNextChange();
}

// Check if the iterator is on a change
bool KeyboardChangeIterator::hasNext() const
{
    return _found;
}

// Advance to next change
void KeyboardChangeIterator::next()
{
    // The end is final: the position does not move on from it
    if (!_found)
        return;

    _bitMask <<= 1;

    if (_bitMask == 0)
    {
        _bitMask = 0x01;
        _byteIndex++;
    }

    _advanceToNextChange();
}

// Get linear key index (0-63)
uint8_t KeyboardChangeIterator::keyIndex() const
{
    return row() * 8 + column();
}

// Get keyboard row (0-7)
uint8_t KeyboardChangeIterator::row() const
{
    return _found ? _byteIndex : 0;
}

// Get keyboard column (0-7)
uint8_t KeyboardChangeIterator::column() const
{
    return _found ? _bitIndex() : 0;
}

// Check if key was pressed in previous state
bool KeyboardChangeIterator::wasPressed() const
{
    return _found && (_previous[_byteIndex] & _bitMask) != 0;
}

// Check if key is pressed in current state
bool KeyboardChangeIterator::isPressed() const
{
    return _found && (_current[_byteIndex] & _bitMask) != 0;
}

// Check if key was just pressed (transition from released to pressed)
bool KeyboardChangeIterator::wasJustPressed() const
{
    return !wasPressed() && isPressed();
}

// Check if key was just released (transition from pressed to released)
bool KeyboardChangeIterator::wasReleased() const
{
    return wasPressed() && !isPressed();
}

// Get the character of the key or its KEY_* value
uint8_t KeyboardChangeIterator::keyValue() const
{
    if (!_found)
        return 0;

    uint8_t r = row();
    uint8_t c = column();

    // A key that went up is named as it was held, by the shift state of the
    // previous snapshot: shift may have gone up or down in the same scan
    bool shift = wasReleased() ? (_previous[7] & 0x01) > 0 : isShiftPressed();
    if (shift)
    {
        return pgm_read_byte(&(_lookupTableShift[r][c]));
    }
    else
    {
        return pgm_read_byte(&(_lookupTable[r][c]));
    }
}

// Get human-readable key name
String KeyboardChangeIterator::keyName() const
{
    if (!_found)
        return String();

    uint8_t keyVal = keyValue();

    // Handle special keys
    const __FlashStringHelper *special = specialKeyName(keyVal);
    if (special != nullptr)
    {
        return String(special);
    }

    // For regular ASCII characters
    if (keyVal >= 32 && keyVal <= 126)
    {
        return String((char)keyVal);
    }

    // For unknown/special keys, show hex value
    String hex = F("0x");
    hex += String(keyVal, HEX);
    return hex;
}

// Get the name of a key that has no character of its own
const __FlashStringHelper *KeyboardChangeIterator::specialKeyName(uint8_t keyValue)
{
    switch (keyValue)
    {
    case KEY_ENTER:
        return F("ENTER");
    case KEY_CLEAR:
        return F("CLEAR");
    case KEY_BREAK:
        return F("BREAK");
    case KEY_UP:
        return F("UP");
    case KEY_DOWN:
        return F("DOWN");
    case KEY_LEFT:
        return F("LEFT");
    case KEY_RIGHT:
        return F("RIGHT");
    case KEY_SPACE:
        return F("SPACE");
    case KEY_SHIFT:
        return F("SHIFT");
    default:
        return nullptr;
    }
}

// Check if shift key is currently pressed
bool KeyboardChangeIterator::isShiftPressed() const
{
    return (_current[7] & 0x01) > 0;
}

// Find and position at the next keyboard state change
void KeyboardChangeIterator::_advanceToNextChange()
{
    _found = false;
    while (_byteIndex < ROWS)
    {
        uint8_t prev = _previous[_byteIndex];
        uint8_t curr = _current[_byteIndex];

        uint8_t changedBits = prev ^ curr;

        while (_bitMask != 0)
        {
            if (changedBits & _bitMask)
            {
                _found = true;
                return;
            }
            _bitMask <<= 1;
        }
        _byteIndex++;
        _bitMask = 0x01;
    }
}

// Get the bit position within the current byte
uint8_t KeyboardChangeIterator::_bitIndex() const
{
    uint8_t bit = 0;
    uint8_t mask = 0x01;
    while (mask != 0)
    {
        if (_bitMask == mask)
            return bit;
        bit++;
        mask <<= 1;
    }
    return 0;
}
