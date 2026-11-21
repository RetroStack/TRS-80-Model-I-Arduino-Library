/*
 * DisplayProviderTFT.h - Shared base for the SPI TFT display providers
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_PROVIDER_TFT_H
#define DISPLAY_PROVIDER_TFT_H

#include "DisplayProviderBase.h"

// Every SPI TFT provider owns its Adafruit driver object through
// DisplayProviderBase and answers display() and convertColor() identically;
// only the concrete type, the initialisation calls and the reported geometry
// differ. Those stay in the provider, everything else lives here and in the
// base.
template <typename TDisplay>
class DisplayProviderTFT : public DisplayProviderBase<TDisplay>
{
public:
    bool display() override
    {
        // TFT displays update immediately, no explicit display() call needed
        return (this->_display != nullptr);
    }

    uint16_t convertColor(uint16_t color) override
    {
        // These panels take 16-bit RGB565 directly
        return color;
    }

    // Releases the driver on behalf of the providers, which declare no destructor
    ~DisplayProviderTFT() override
    {
        this->destroy();
    }
};

#endif /* DISPLAY_PROVIDER_TFT_H */
