/*
 * Arduino.h - Minimal stub for native (host) tests
 *
 * Just enough of the Arduino environment to compile the parts of this library
 * that do not touch hardware: the fixed-width integer types, flash strings and
 * flash data as the ordinary pointers they are on a host, the number base HEX,
 * and malloc() and free() by their plain names.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_STUB_ARDUINO_H
#define TEST_STUB_ARDUINO_H

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdlib>

// Flash strings and flash data. On AVR these live in program memory and need
// the _P family and pgm_read_byte() to read; on the host there is one address
// space, so they are ordinary pointers and the readers are their plain
// equivalents.
class __FlashStringHelper;
#define PROGMEM
#define F(string_literal) (reinterpret_cast<const __FlashStringHelper *>(string_literal))

using std::free;
using std::malloc;

inline size_t strlen_P(const char *s) { return std::strlen(s); }
inline char *strcpy_P(char *dest, const char *src) { return std::strcpy(dest, src); }
inline void *memcpy_P(void *destination, const void *source, size_t length) { return std::memcpy(destination, source, length); }
#define pgm_read_byte(address) (*(const uint8_t *)(address))

// The base a number is written in as hexadecimal digits
#define HEX 16

#endif /* TEST_STUB_ARDUINO_H */
