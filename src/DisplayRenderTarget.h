/*
 * DisplayRenderTarget.h - Render target backed by a DisplayProvider
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_RENDER_TARGET_H
#define DISPLAY_RENDER_TARGET_H

#include "RenderTarget.h"
#include "DisplayProvider.h"
#include <Adafruit_GFX.h>

// Render target that draws through a DisplayProvider, a display panel: the shield's primary one, which M1Shield creates and registers
// in begin(provider), or one added with addDisplay(). M1Shield's own display accessors delegate here. The provider is taken by
// reference: there is no target without one.
class DisplayRenderTarget : public RenderTarget
{
private:
    DisplayProvider *_displayProvider; // Never null; pointer only so it can be reseated
    bool _enabled;                     // Whether the target is drawn to and presented

public:
    explicit DisplayRenderTarget(DisplayProvider &provider); // Constructor - the provider is required and is not owned

    // Reset and create the panel on the given pins, switch its text wrap off
    // and start it blank: filled in the background of the screens and pushed.
    // Pass rst = -1 when the panel has no reset line of its own - sharing
    // another panel's reset pin would reset that panel too.
    bool begin(int8_t cs, int8_t dc, int8_t rst = -1);

    // Swap the backing provider (does not take ownership of either)
    void setDisplayProvider(DisplayProvider &provider);
    DisplayProvider &getDisplayProvider() const;   // Get the backing provider
    DisplayProvider *getProvider() const override; // RenderTarget's optional accessor

    // RenderTarget interface
    const char *getName() const override;   // Name of the provider
    bool isEnabled() const override;        // Whether the target is drawn to and presented
    void setEnabled(bool enabled) override; // Enable or disable the target

    Adafruit_GFX &getGFX() override;                // Graphics context of the provider
    uint16_t getScreenWidth() const override;       // Width of the panel in pixels
    uint16_t getScreenHeight() const override;      // Height of the panel in pixels
    uint16_t convertColor(uint16_t color) override; // Convert a color into the format of the panel
    bool isMonochrome() const override;             // Whether the panel only has lit and unlit pixels

    bool display() override; // Push what was drawn to the panel
};

#endif /* DISPLAY_RENDER_TARGET_H */
