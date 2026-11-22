/*
 * DisplayProviderTFT.h - Shared base for the SPI TFT display providers
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_PROVIDER_TFT_H
#define DISPLAY_PROVIDER_TFT_H

#include "DisplayProviderBase.h"

// Base of the SPI TFT providers, which answer display() and convertColor() alike.
// The driver type, its initialisation and the geometry stay in the provider.
template <typename TDisplay>
class DisplayProviderTFT : public DisplayProviderBase<TDisplay>
{
public:
    // Check that there is a driver; a TFT has nothing to push out
    bool display() override
    {
        // TFT displays update immediately, no explicit display() call needed
        return (this->_display != nullptr);
    }

    // Return the RGB565 color as it is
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
