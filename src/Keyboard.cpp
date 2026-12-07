/*
 * Keyboard.cpp - Class for accessing the keyboard matrix
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "Keyboard.h"
#include "Model1.h"
#include "utils.h"

// Constructor - initialize keyboard interface
Keyboard::Keyboard() : _logger(nullptr)
{
    memset(_previousState, 0, sizeof(_previousState));
}

// Set logger for debugging output
void Keyboard::setLogger(ILogger &logger)
{
    _logger = &logger;
}

// Get the logger in use
ILogger *Keyboard::getLogger() const
{
    return loggerInUse(_logger, Model1.getLogger());
}

// Check that the bus can be driven. `function` is the name, held in flash, of
// the function that is refused when it cannot.
bool Keyboard::_checkMutability(const __FlashStringHelper *function) const
{
    if (Model1.isMutable())
        return true;

    Model1Class::_logBusRefusal(getLogger(), F("Keyboard"), function);
    return false;
}

// Address that reads one row of the matrix
static inline uint16_t rowAddress(uint8_t row)
{
    return M1_KEYBOARD_START + (1 << row);
}

// Read the rows of the matrix as they are now, one byte for each row. Inlined
// into update(), changes() and readState(), where the rows are read one right
// after the other, without a call and a return around the scan.
__attribute__((always_inline)) inline void Keyboard::_readMatrix(uint8_t (&state)[KeyboardChangeIterator::ROWS]) const
{
    for (int i = 0; i < KeyboardChangeIterator::ROWS; i++)
    {
        state[i] = Model1.readMemory(rowAddress(i));
    }
}

// Check if any key is currently pressed
bool Keyboard::isKeyPressed() const
{
    // Verification of access
    if (!_checkMutability(F("isKeyPressed")))
        return false;

    return Model1.readMemory(M1_KEYBOARD_ALL_ROWS) > 0;
}

// Read the keys of one row of the matrix as they are now
uint8_t Keyboard::readRow(uint8_t row) const
{
    if (row >= KeyboardChangeIterator::ROWS)
    {
        ILogger::logErrF(getLogger(), F("Keyboard: readRow(): row %u is not 0 to 7"), row);
        return 0;
    }

    // Verification of access
    if (!_checkMutability(F("readRow")))
        return 0;

    return Model1.readMemory(rowAddress(row));
}

// Read all rows of the matrix as they are now, leaving the saved state alone
bool Keyboard::readState(uint8_t (&state)[KeyboardChangeIterator::ROWS]) const
{
    // Verification of access, once for the whole matrix. A refused state is
    // left as it was, where zeros would read as a keyboard with every key up.
    if (!_checkMutability(F("readState")))
        return false;

    _readMatrix(state);
    return true;
}

// Check if the key at a row and column of the matrix is pressed now
bool Keyboard::isKeyPressed(uint8_t row, uint8_t column) const
{
    if (row >= KeyboardChangeIterator::ROWS || column > 7)
    {
        ILogger::logErrF(getLogger(), F("Keyboard: isKeyPressed(): row %u and column %u are not both 0 to 7"), row, column);
        return false;
    }

    return (readRow(row) & (1 << column)) > 0;
}

// Check if the shift key is pressed now
bool Keyboard::isShiftPressed() const
{
    return (readRow(KeyboardChangeIterator::SHIFT_ROW) & KeyboardChangeIterator::SHIFT_MASK) > 0;
}

// Update keyboard state by reading current values
bool Keyboard::update()
{
    // Verification of access, once for the whole matrix. A refused read would
    // come back as zeros and be taken for a keyboard with every key up.
    if (!_checkMutability(F("update")))
        return false;

    _readMatrix(_previousState);
    return true;
}

// Get iterator for keyboard state changes since last update
KeyboardChangeIterator Keyboard::changes()
{
    // Verification of access, once for the whole matrix. A keyboard that cannot
    // be read has not changed.
    if (!_checkMutability(F("changes")))
        return KeyboardChangeIterator(_previousState, _previousState);

    uint8_t keyboardState[KeyboardChangeIterator::ROWS];
    _readMatrix(keyboardState);

    KeyboardChangeIterator it(_previousState, keyboardState);

    memcpy(_previousState, keyboardState, sizeof(keyboardState));

    return it;
}

// Get the first key that was just pressed
uint8_t Keyboard::getFirstJustPressedKey()
{
    KeyboardChangeIterator it = changes();
    while (it.hasNext())
    {
        if (it.wasJustPressed())
        {
            return it.keyValue();
        }
        it.next();
    }

    return 0;
}
