/*
 * Print.h - Stand-in for the Arduino Print class in native (host) tests
 *
 * What the loggers use of Print, with the String and the flash formatting the
 * board has beside it. Text goes out as the AVR core sends it: a flash string
 * one character per write(), a C-string in one write(), a line end as "\r\n".
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_STUB_PRINT_H
#define TEST_STUB_PRINT_H

#include <Arduino.h>
#include <cstdarg>
#include <cstdio>
#include <string>

// Messages formatted from a format string in flash so far. A function-local
// static, so every translation unit of a test binary counts into the same
// total.
inline unsigned &flashFormatCount()
{
    static unsigned count = 0;
    return count;
}

// On the host a format string in flash is an ordinary one
inline int vsnprintf_P(char *buffer, size_t size, const char *fmt, va_list args)
{
    flashFormatCount()++;
    return vsnprintf(buffer, size, fmt, args);
}

// A String that holds text and hands it out again
struct String
{
    std::string text;

    String(const char *text = "") : text(text) {}
    const char *c_str() const { return text.c_str(); }
};

class Print
{
public:
    virtual size_t write(uint8_t c) = 0;
    virtual size_t write(const uint8_t *buffer, size_t size)
    {
        size_t written = 0;
        while (written < size && write(buffer[written]) > 0)
        {
            written++;
        }
        return written;
    }
    virtual void flush() {}

    size_t write(const char *text) { return write(reinterpret_cast<const uint8_t *>(text), strlen(text)); }
    size_t print(const char *text) { return write(text); }
    size_t print(const __FlashStringHelper *text)
    {
        const char *characters = reinterpret_cast<const char *>(text);
        size_t written = 0;
        while (characters[written] != '\0' && write(static_cast<uint8_t>(characters[written])) > 0)
        {
            written++;
        }
        return written;
    }
    size_t println() { return write("\r\n"); }

    template <typename Text>
    size_t println(Text text) { return print(text) + println(); }
};

#endif /* TEST_STUB_PRINT_H */
