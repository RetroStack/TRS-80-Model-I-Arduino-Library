/*
 * FlashBuffer.h - Copy of a flash string in RAM for the duration of a scope
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef FLASH_BUFFER_H
#define FLASH_BUFFER_H

#include <Arduino.h>

// Copies a flash string into RAM for the duration of a scope, then frees it.
// The copy-out-of-flash-and-delegate idiom was hand-written at a dozen sites,
// which had already drifted three ways: some used a heap buffer, one used a
// runtime-sized stack array, and only some logged an allocation failure.
class FlashBuffer
{
private:
    char *_buffer;

    // Copying would double-free; the buffer is owned by exactly one scope.
    FlashBuffer(const FlashBuffer &);
    FlashBuffer &operator=(const FlashBuffer &);

public:
    explicit FlashBuffer(const __FlashStringHelper *text); // Copy a flash string into RAM; there is no copy for nullptr or when memory is out
    ~FlashBuffer();                                        // Free the copy

    const char *c_str() const { return _buffer; }     // nullptr if the copy failed
    bool valid() const { return _buffer != nullptr; } // Check if there is a copy
};

#endif /* FLASH_BUFFER_H */
