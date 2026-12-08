/*
 * Keyboard.h - Class for accessing the TRS-80 Model 1 Keyboard
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <Arduino.h>
#include "ILogger.h"
#include "Model1.h"
#include "KeyboardChangeIterator.h"

class Keyboard
{
private:
    ILogger *_logger;                                     // Logger instance for debugging output
    uint8_t _previousState[KeyboardChangeIterator::ROWS]; // Previous keyboard state for change detection

    bool _checkMutability(const __FlashStringHelper *function) const; // Check that the bus can be driven, logging once for the function named in flash when it cannot

    void _readMatrix(uint8_t (&state)[KeyboardChangeIterator::ROWS]) const; // Read the rows of the matrix as they are now into a keyboard state; the bus has to be checked before

public:
    Keyboard(); // Constructor

    void setLogger(ILogger &logger); // Set logger for debugging output
    ILogger *getLogger() const;      // Get the logger in use: the one set here, else the one of Model1; nullptr when there is neither

    bool update(); // Update keyboard state by reading current values, reporting no change; false if refused, and the state stays as it is

    bool isKeyPressed() const;                                            // Check if any key is currently pressed; false if refused
    bool isKeyPressed(uint8_t row, uint8_t column) const;                 // Check if the key at a row and column (0-7 each) is pressed now, leaving changes() as it is; false if refused or out of range
    uint8_t readRow(uint8_t row) const;                                   // Read the keys of a row (0-7) as they are now, bit 0 for column 0, leaving changes() as it is; 0 if refused or out of range
    bool readState(uint8_t (&state)[KeyboardChangeIterator::ROWS]) const; // Read all eight rows as they are now, one byte each as readRow() gives it, leaving changes() as it is; false if refused, with state left as it was
    bool isShiftPressed() const;                                          // Check if the shift key is pressed now, leaving changes() as it is; false if refused
    KeyboardChangeIterator changes();                                     // Get iterator for keyboard state changes since last update; no changes if refused
    uint8_t getFirstJustPressedKey();                                     // Get first key that was just pressed (0 if none or refused)
};

#endif /* KEYBOARD_H */
