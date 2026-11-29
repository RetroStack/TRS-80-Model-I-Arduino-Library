/*
 * FlashBuffer.h - Copy of a flash string in RAM for the duration of a scope
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef FLASH_BUFFER_H
#define FLASH_BUFFER_H

#include <Arduino.h>

// Copies a flash string into RAM for the duration of a scope, then frees it
class FlashBuffer
{
private:
    char *_buffer; // The copy in RAM; nullptr when there is none

public:
    // Copying would double-free; the buffer is owned by exactly one scope.
    FlashBuffer(const FlashBuffer &) = delete;
    FlashBuffer &operator=(const FlashBuffer &) = delete;

    explicit FlashBuffer(const __FlashStringHelper *text); // Copy a flash string into RAM; there is no copy for nullptr or when memory is out
    ~FlashBuffer();                                        // Free the copy

    const char *c_str() const { return _buffer; }     // Get the copy; nullptr if there is none
    bool valid() const { return _buffer != nullptr; } // Check if there is a copy
};

#endif /* FLASH_BUFFER_H */
