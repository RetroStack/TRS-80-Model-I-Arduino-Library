/*
 * Adafruit_GFX.h - Stand-in for Adafruit_GFX that records its calls, for native (host) tests
 *
 * Nothing is drawn. Each call the screens make is recorded as one line of
 * text: the name the surface was given, the call and its arguments as the
 * driver would receive them, coordinates as int16_t and colors in hex. Text
 * is recorded as one line for the characters that are written one after the
 * other. A surface without a name records nothing, which is all a test of
 * RenderManager needs of it.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_STUB_ADAFRUIT_GFX_H
#define TEST_STUB_ADAFRUIT_GFX_H

#include <Print.h>
#include <string>
#include <vector>

// The calls recorded so far, of every surface, in the order they were made. A
// function-local static, so every translation unit of a test binary sees the
// same list; it is never destroyed, because M1Shield may still draw when the
// statics of the test are gone.
inline std::vector<std::string> &gfxCalls()
{
    static std::vector<std::string> &calls = *new std::vector<std::string>;
    return calls;
}

class Adafruit_GFX : public Print
{
private:
    const char *_name; // Name the calls are recorded under; nullptr for a surface that records nothing
    int16_t _width;
    int16_t _height;

    // The surface whose text the last recorded line holds, so that the next
    // character it writes goes onto that line; nullptr after any other call
    static const Adafruit_GFX *&_textOwner()
    {
        static const Adafruit_GFX *owner = nullptr;
        return owner;
    }

public:
    Adafruit_GFX(int16_t width = 0, int16_t height = 0, const char *name = nullptr) : _name(name), _width(width), _height(height) {}
    virtual ~Adafruit_GFX()
    {
        if (_textOwner() == this)
        {
            _textOwner() = nullptr;
        }
    }

    // Record a line under the name of this surface. Whatever else a test
    // wants in the order of the calls, such as a push to the display, is
    // recorded through this as well. The attribute stands in front: a
    // definition takes none behind its declarator.
    __attribute__((format(printf, 2, 3))) void record(const char *format, ...)
    {
        _textOwner() = nullptr;
        if (_name == nullptr)
        {
            return;
        }

        char line[96];
        va_list args;
        va_start(args, format);
        vsnprintf(line, sizeof(line), format, args);
        va_end(args);
        gfxCalls().push_back(std::string(_name) + " " + line);
    }

    int16_t width() const { return _width; }
    int16_t height() const { return _height; }

    virtual void startWrite() { record("startWrite"); }
    virtual void endWrite() { record("endWrite"); }
    virtual void drawPixel(int16_t x, int16_t y, uint16_t color) { record("drawPixel %d %d %04X", x, y, (unsigned)color); }
    virtual void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) { record("drawFastVLine %d %d %d %04X", x, y, h, (unsigned)color); }
    virtual void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) { record("drawFastHLine %d %d %d %04X", x, y, w, (unsigned)color); }
    virtual void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) { record("drawLine %d %d %d %d %04X", x0, y0, x1, y1, (unsigned)color); }
    virtual void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) { record("drawRect %d %d %d %d %04X", x, y, w, h, (unsigned)color); }
    virtual void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) { record("fillRect %d %d %d %d %04X", x, y, w, h, (unsigned)color); }
    virtual void fillScreen(uint16_t color) { record("fillScreen %04X", (unsigned)color); }

    void setCursor(int16_t x, int16_t y) { record("setCursor %d %d", x, y); }
    void setTextColor(uint16_t color) { record("setTextColor %04X", (unsigned)color); }
    void setTextColor(uint16_t color, uint16_t background) { record("setTextColor %04X %04X", (unsigned)color, (unsigned)background); }
    void setTextSize(uint8_t size) { record("setTextSize %u", (unsigned)size); }
    void setTextWrap(bool wrap) { record("setTextWrap %d", wrap ? 1 : 0); }

    using Print::write;

    // A character of text: added to the line of the characters before it, in
    // quotes, with a quote, a backslash and what is not printable escaped
    size_t write(uint8_t c) override
    {
        if (_name == nullptr)
        {
            return 1;
        }

        // A test that emptied the list in between starts a line as well
        if (_textOwner() != this || gfxCalls().empty())
        {
            record("print \"\"");
            _textOwner() = this;
        }

        char escaped[5] = {(char)c, '\0'};
        if (c == '"' || c == '\\')
        {
            snprintf(escaped, sizeof(escaped), "\\%c", c);
        }
        else if (c < 0x20 || c > 0x7E)
        {
            snprintf(escaped, sizeof(escaped), "\\x%02X", (unsigned)c);
        }

        std::string &line = gfxCalls().back();
        line.insert(line.size() - 1, escaped);
        return 1;
    }
};

#endif /* TEST_STUB_ADAFRUIT_GFX_H */
