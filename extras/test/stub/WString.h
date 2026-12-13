/*
 * WString.h - Stand-in for the Arduino String in native (host) tests
 *
 * The one String of the tests: text the loggers take,
 * KeyboardChangeIterator::keyName() builds and FileBrowser keeps its paths
 * in, made, compared, searched and cut in the ways those sources use, and
 * handed out again through c_str(). Made from a null pointer, or left by a
 * copy that failed, it has no buffer, as on the board: its c_str() is null
 * and its length 0, until text is put in it or added to it. An addition
 * that fails leaves the text as it was, as on the board.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_STUB_WSTRING_H
#define TEST_STUB_WSTRING_H

#include <Arduino.h>
#include <cctype>
#include <cstdio>
#include <string>
#include <utility>

class String
{
    std::string _text;
    bool _invalid = false; // Made from a null pointer, or a copy or a concatenation failed: the board then has no buffer, and c_str() is nullptr

    // An index into the text as the board answers it: -1 for no place
    static int _indexOf(size_t found) { return (found == std::string::npos) ? -1 : (int)found; }

    // A number in decimal or, for the base HEX, in lower-case hexadecimal digits
    static std::string _number(unsigned long value, unsigned char base)
    {
        char digits[24];
        snprintf(digits, sizeof(digits), base == HEX ? "%lx" : "%lu", value);
        return digits;
    }

    // Whether the buffer this copy or addition asks for is one the test
    // makes fail: after copiesBeforeFailing() more, the next failingCopies()
    bool _allocationFails()
    {
        if (failingCopies() == 0)
        {
            return false;
        }
        if (copiesBeforeFailing() > 0)
        {
            copiesBeforeFailing()--;
            return false;
        }
        failingCopies()--;
        return true;
    }

    // A copy that the test makes fail is left without a buffer, as the
    // board's copy is when reserve() finds no memory. A copy of a String
    // without a buffer allocates nothing there, and cannot fail.
    void _copied()
    {
        if (!_invalid && _allocationFails())
        {
            _text.clear();
            _invalid = true;
        }
    }

public:
    // Copies into a String, of another String, of a C string or of a text in
    // flash by =, and by substring(), and additions to one, that are to
    // fail: the next ones made. A move takes the buffer of its source and
    // allocates nothing.
    static unsigned &failingCopies()
    {
        static unsigned count = 0;
        return count;
    }

    // Of those copies and additions, how many succeed before the ones that
    // failingCopies() makes fail
    static unsigned &copiesBeforeFailing()
    {
        static unsigned count = 0;
        return count;
    }

    String(const char *text = "") : _text(text != nullptr ? text : ""), _invalid(text == nullptr) {}
    String(const String &other) : _text(other._text), _invalid(other._invalid) { _copied(); }
    String(String &&other) = default;
    String &operator=(const String &other)
    {
        if (this != &other)
        {
            _text = other._text;
            _invalid = other._invalid;
            _copied();
        }
        return *this;
    }
    String &operator=(String &&other) = default;
    String &operator=(const char *text)
    {
        _text = (text != nullptr) ? text : "";
        _invalid = (text == nullptr);
        _copied();
        return *this;
    }
    String(const __FlashStringHelper *text) : _text(text != nullptr ? reinterpret_cast<const char *>(text) : ""), _invalid(text == nullptr) {}
    String &operator=(const __FlashStringHelper *text) { return *this = reinterpret_cast<const char *>(text); }
    explicit String(char character) : _text(1, character) {}
    explicit String(unsigned char value, unsigned char base = 10) : _text(_number(value, base)) {}
    explicit String(unsigned int value, unsigned char base = 10) : _text(_number(value, base)) {}

    // Text that is added gets a buffer, as the board's reserve() allocates
    // one; nothing added leaves a String without a buffer as it is. False
    // when the addition failed, and for a String without text to add.
    bool concat(const String &other)
    {
        if (other._invalid)
        {
            return false;
        }
        if (other.length() == 0)
        {
            return true;
        }
        if (_allocationFails())
        {
            return false;
        }
        _text += other._text;
        _invalid = false;
        return true;
    }

    bool concat(char character)
    {
        if (_allocationFails())
        {
            return false;
        }
        _text += character;
        _invalid = false;
        return true;
    }

    String &operator+=(const String &other)
    {
        concat(other);
        return *this;
    }

    String &operator+=(char character)
    {
        concat(character);
        return *this;
    }

    bool operator==(const String &other) const { return _text == other._text; }
    bool operator!=(const String &other) const { return _text != other._text; }

    // A String whose buffer could not be allocated, as the board leaves one
    // after a copy or a concatenation that failed for want of memory
    static String invalid()
    {
        String text;
        text._invalid = true;
        return text;
    }

    unsigned int length() const { return (unsigned int)_text.size(); }
    const char *c_str() const { return _invalid ? nullptr : _text.c_str(); }

    bool endsWith(const String &suffix) const
    {
        return _text.size() >= suffix._text.size() && _text.compare(_text.size() - suffix._text.size(), suffix._text.size(), suffix._text) == 0;
    }

    int lastIndexOf(char character) const { return _indexOf(_text.rfind(character)); }

    // The characters from an index up to, and without, another, whichever of
    // the two is the smaller: the rest of the text without a second one, and
    // nothing from an index past the end
    String substring(unsigned int from) const { return substring(from, length()); }
    String substring(unsigned int from, unsigned int to) const
    {
        String part;
        if (from > to)
        {
            std::swap(from, to);
        }
        if (from < _text.size())
        {
            part._text = _text.substr(from, to - from);
            part._copied();
        }
        return part;
    }

    // Cut the text off at an index
    void remove(unsigned int index)
    {
        if (index < _text.size())
        {
            _text.erase(index);
        }
    }

    // Take a number of characters out from an index
    void remove(unsigned int index, unsigned int count)
    {
        if (index < _text.size())
        {
            _text.erase(index, count);
        }
    }

    void toLowerCase()
    {
        for (char &character : _text)
        {
            character = (char)tolower((unsigned char)character);
        }
    }
};

#endif /* TEST_STUB_WSTRING_H */
