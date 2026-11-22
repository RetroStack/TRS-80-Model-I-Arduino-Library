/*
 * DisplayProviderMono.h - Shared base for the monochrome display providers
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_PROVIDER_MONO_H
#define DISPLAY_PROVIDER_MONO_H

#include "DisplayProviderBase.h"
#include "utils.h"

// Base of the 1-bit panel providers: a framebuffer that display() pushes out and a colour mapped to one of two values.
// The driver type and the values it calls lit and unlit are template arguments; the bus, the name, the geometry and the destructor that calls destroy() stay in the provider.
template <typename TDisplay, uint16_t litColor, uint16_t unlitColor>
class DisplayProviderMono : public DisplayProviderBase<TDisplay>
{
protected:
    // Last step of create(): begun is whether there is a driver and its begin() succeeded. A driver that did not
    // begin is freed and the provider left empty; one that did starts from a cleared buffer. Returns begun.
    bool _started(bool begun)
    {
        if (!begun)
        {
            this->destroy();
            return false;
        }

        this->_display->clearDisplay();
        return true;
    }

public:
    // Push the framebuffer out to the panel; false when there is no driver
    bool display() override
    {
        if (this->_display)
        {
            this->_display->display();
            return true;
        }
        return false;
    }

    // Convert an RGB565 color to the value the driver calls lit or unlit
    uint16_t convertColor(uint16_t color) override
    {
        // Lit from the low threshold of rgb565IsMonoForeground() up, not from
        // half scale: pure red (luminance 54) has to stay visible on black
        return rgb565IsMonoForeground(color) ? litColor : unlitColor;
    }

    // Report a panel that only has lit and unlit pixels
    bool isMonochrome() const override
    {
        return true;
    }
};

#endif /* DISPLAY_PROVIDER_MONO_H */
