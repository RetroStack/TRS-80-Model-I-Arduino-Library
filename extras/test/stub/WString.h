/*
 * WString.h - Stand-in for the Arduino String in native (host) tests
 *
 * The one String of the tests: text the loggers take and
 * KeyboardChangeIterator::keyName() builds, made and added to in the few ways
 * those sources use, and handed out again through c_str().
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_STUB_WSTRING_H
#define TEST_STUB_WSTRING_H

#include <Arduino.h>
#include <cstdio>
#include <string>

class String
{
    std::string _text;

public:
    String(const char *text = "") : _text(text) {}
    String(const __FlashStringHelper *text) : _text(reinterpret_cast<const char *>(text)) {}
    explicit String(char character) : _text(1, character) {}
    String(unsigned char value, unsigned char base)
    {
        char digits[9];
        snprintf(digits, sizeof(digits), base == HEX ? "%x" : "%u", (unsigned)value);
        _text = digits;
    }

    String &operator+=(const char *text)
    {
        _text += text;
        return *this;
    }
    String &operator+=(const String &other)
    {
        _text += other._text;
        return *this;
    }

    const char *c_str() const { return _text.c_str(); }
};

#endif /* TEST_STUB_WSTRING_H */
