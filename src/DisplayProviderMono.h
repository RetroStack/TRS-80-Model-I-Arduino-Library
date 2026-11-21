/*
 * DisplayProviderMono.h - Shared base for the monochrome display providers
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_PROVIDER_MONO_H
#define DISPLAY_PROVIDER_MONO_H

#include "DisplayProviderBase.h"
#include "utils.h"

// Every 1-bit panel draws into a framebuffer that display() pushes out, maps
// a colour to one of two values and ends create() the same way. The driver
// type and the two values the driver calls lit and unlit are template
// arguments. The bus, the driver's constructor and begin() arguments, the
// name, the geometry and the destructor that calls destroy() stay in the
// provider.
template <typename TDisplay, uint16_t litColor, uint16_t unlitColor>
class DisplayProviderMono : public DisplayProviderBase<TDisplay>
{
protected:
    // Last step of create(): begun is whether there is a driver and its begin()
    // succeeded. A driver that did not come up has no framebuffer behind it: it
    // is freed and the provider left empty. One that did starts from a cleared
    // buffer.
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
    bool display() override
    {
        if (this->_display)
        {
            this->_display->display();
            return true;
        }
        return false;
    }

    uint16_t convertColor(uint16_t color) override
    {
        // A 50% threshold is right for dithering a photograph and wrong for a
        // light-on-dark UI: pure red has a BT.709 luminance of 54, and an error
        // message drawn in it has to stay visible on a black background.
        // Anything meaningfully brighter than black is foreground on a 1-bit
        // panel, which is the rule rgb565IsMonoForeground() holds.
        return rgb565IsMonoForeground(color) ? litColor : unlitColor;
    }

    bool isMonochrome() const override
    {
        return true;
    }
};

#endif /* DISPLAY_PROVIDER_MONO_H */
