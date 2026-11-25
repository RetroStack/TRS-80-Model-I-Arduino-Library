/*
 * FakeRenderTarget.h - A render target without a display, for native (host) tests
 *
 * A RenderTarget with a name and a size that can be enabled and disabled. Its
 * display() notes that it was called and answers as the test said it should.
 * The parts of the interface a target may leave alone, it leaves alone.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_STUB_FAKE_RENDER_TARGET_H
#define TEST_STUB_FAKE_RENDER_TARGET_H

#include "RenderTarget.h"
#include <string>
#include <vector>

// One entry per call of display(), "display:" and the name of the target, in
// the order of the calls. A function-local static, so every translation unit
// of a test binary sees the same list.
inline std::vector<std::string> &pushedTargets()
{
    static std::vector<std::string> pushed;
    return pushed;
}

class FakeRenderTarget : public RenderTarget
{
private:
    const char *_name;
    uint16_t _width;
    uint16_t _height;
    bool _enabled;
    bool _displays;
    Adafruit_GFX _gfx;

public:
    // A target of 320x240 whose display() succeeds
    FakeRenderTarget(const char *name, bool enabled = true)
        : _name(name), _width(320), _height(240), _enabled(enabled), _displays(true) {}

    // An enabled target of a given size whose display() answers `displays`
    FakeRenderTarget(const char *name, uint16_t width, uint16_t height, bool displays = true)
        : _name(name), _width(width), _height(height), _enabled(true), _displays(displays) {}

    const char *getName() const override { return _name; }
    bool isEnabled() const override { return _enabled; }
    void setEnabled(bool enabled) override { _enabled = enabled; }
    Adafruit_GFX &getGFX() override { return _gfx; }
    uint16_t getScreenWidth() const override { return _width; }
    uint16_t getScreenHeight() const override { return _height; }
    uint16_t convertColor(uint16_t color) override { return color; }

    bool display() override
    {
        pushedTargets().push_back(std::string("display:") + _name);
        return _displays;
    }
};

#endif /* TEST_STUB_FAKE_RENDER_TARGET_H */
