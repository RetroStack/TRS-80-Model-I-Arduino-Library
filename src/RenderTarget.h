/*
 * RenderTarget.h - Abstract interface for rendering targets
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef RENDER_TARGET_H
#define RENDER_TARGET_H

#include <Arduino.h>
#include <Adafruit_GFX.h>

class DisplayProvider; // Defined in DisplayProvider.h; getProvider() returns a pointer, so the name is enough

// A destination that screens can be drawn to: it owns a drawing surface, knows its dimensions, converts colors into its format and
// pushes what has been drawn to the physical device. Implementations are registered with a RenderManager, which drives them as a group.
class RenderTarget
{
public:
    virtual ~RenderTarget() = default; // Virtual destructor, so that a target can be deleted through this interface

    // Configuration and identification
    virtual const char *getName() const = 0;   // Human-readable target name
    virtual bool isEnabled() const = 0;        // Whether this target should be drawn to and presented
    virtual void setEnabled(bool enabled) = 0; // Enable or disable the target

    // Drawing surface
    virtual Adafruit_GFX &getGFX() = 0;                // Graphics context to draw into
    virtual uint16_t getScreenWidth() const = 0;       // Target width in pixels
    virtual uint16_t getScreenHeight() const = 0;      // Target height in pixels
    virtual uint16_t convertColor(uint16_t color) = 0; // Convert a color to this target's format
    virtual bool isMonochrome() const { return false; } // Whether the target only has lit and unlit pixels (see UITheme.h)

    // Push whatever has been drawn to the physical device. Buffered targets
    // (OLED) transfer their framebuffer; direct-write targets (TFT) validate.
    virtual bool display() = 0;

    // Single home for the small-display rule, shared by every target: a
    // display is small when either of its dimensions is 128 pixels or less.
    static bool isSmallSize(uint16_t width, uint16_t height) { return height <= 128 || width <= 128; }
    bool isSmallDisplay() const { return isSmallSize(getScreenWidth(), getScreenHeight()); } // Whether this target is small by that rule

    // The provider behind this target, or nullptr for a target that is not a display panel, a serial mirror for instance.
    // M1Shield resolves the provider through the active target, like every other display property.
    virtual DisplayProvider *getProvider() const { return nullptr; }
};

#endif /* RENDER_TARGET_H */
