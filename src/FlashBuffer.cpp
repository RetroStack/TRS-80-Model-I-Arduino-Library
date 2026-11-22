/*
 * FlashBuffer.cpp - Copy of a flash string in RAM for the duration of a scope
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "FlashBuffer.h"

// Copy a flash string into RAM
FlashBuffer::FlashBuffer(const __FlashStringHelper *text) : _buffer(nullptr)
{
    if (text == nullptr)
    {
        return;
    }

    size_t length = strlen_P((const char *)text);
    _buffer = (char *)malloc(length + 1);
    if (_buffer != nullptr)
    {
        strcpy_P(_buffer, (const char *)text);
    }
}

// Free the copy
FlashBuffer::~FlashBuffer()
{
    if (_buffer != nullptr)
    {
        free(_buffer);
    }
}
