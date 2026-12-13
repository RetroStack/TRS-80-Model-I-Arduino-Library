/*
 * DisplayRenderTarget.cpp - Render target backed by a DisplayProvider
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

// Built only into a sketch that brings the Adafruit GFX Library in, by
// including M1Shield.h, a screen header other than Screen.h or a display
// provider. The test comes before every include: avr-gcc 7.3 skips an
// #include of a header that an earlier __has_include did not find (GCC bug
// 80753), and arduino-cli would then not add the library to the build.
// CONTRIBUTING.md has the rule.
#if __has_include(<Adafruit_GFX.h>)

#include "DisplayRenderTarget.h"
#include "UITheme.h"

// Constructor - the provider is required and is not owned by this target
DisplayRenderTarget::DisplayRenderTarget(DisplayProvider &provider)
    : _displayProvider(&provider), _enabled(true)
{
}

// Reset and create the panel this target draws to
bool DisplayRenderTarget::begin(int8_t cs, int8_t dc, int8_t rst)
{
    if (rst >= 0)
    {
        pinMode(rst, OUTPUT);
        digitalWrite(rst, LOW);
        delay(50);
        digitalWrite(rst, HIGH);
        delay(50);
    }

    if (!_displayProvider->create(cs, dc, rst))
    {
        return false;
    }

    // Adafruit_GFX wraps text at the edge of the panel unless told not to.
    // Every region of the UI cuts its own text off, so what is wider than the
    // panel would spill onto the row below.
    Adafruit_GFX &gfx = _displayProvider->getGFX();
    gfx.setTextWrap(false);

    // Until the first screen draws, a panel shows what its memory holds:
    // noise after power-up, or the picture of the run before a reset. It
    // starts in the background of the screens instead.
    gfx.fillScreen(_displayProvider->convertColor(UI_COLOR_SCREEN_BG));
    _displayProvider->display();

    return true;
}

// Swap the backing provider
void DisplayRenderTarget::setDisplayProvider(DisplayProvider &provider)
{
    _displayProvider = &provider;
}

// The provider, as RenderTarget's optional accessor
DisplayProvider *DisplayRenderTarget::getProvider() const
{
    return _displayProvider;
}

// Get the backing provider
DisplayProvider &DisplayRenderTarget::getDisplayProvider() const
{
    return *_displayProvider;
}

// Get render target name
const char *DisplayRenderTarget::getName() const
{
    return _displayProvider->getName();
}

// Check if render target is enabled
bool DisplayRenderTarget::isEnabled() const
{
    return _enabled;
}

// Enable or disable the render target
void DisplayRenderTarget::setEnabled(bool enabled)
{
    _enabled = enabled;
}

// Get the graphics context to draw into
Adafruit_GFX &DisplayRenderTarget::getGFX()
{
    return _displayProvider->getGFX();
}

// Get display width in pixels
uint16_t DisplayRenderTarget::getScreenWidth() const
{
    return _displayProvider->getScreenWidth();
}

// Get display height in pixels
uint16_t DisplayRenderTarget::getScreenHeight() const
{
    return _displayProvider->getScreenHeight();
}

// Convert a color into the panel's format
uint16_t DisplayRenderTarget::convertColor(uint16_t color)
{
    return _displayProvider->convertColor(color);
}

// Whether the panel only has lit and unlit pixels
bool DisplayRenderTarget::isMonochrome() const
{
    return _displayProvider->isMonochrome();
}

// Push the framebuffer to the panel
bool DisplayRenderTarget::display()
{
    return _displayProvider->display();
}

#endif // __has_include(<Adafruit_GFX.h>)
