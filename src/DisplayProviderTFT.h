/*
 * DisplayProviderTFT.h - Shared base for the SPI TFT display providers
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_PROVIDER_TFT_H
#define DISPLAY_PROVIDER_TFT_H

#include "DisplayProviderBase.h"

// What the SPI TFT providers have in common: display() and convertColor().
// The driver type, its initialisation and the geometry stay in the provider,
// and so does a destructor that calls destroy(): one here would keep the
// vtable of this template, 26 bytes of RAM, in every sketch with such a
// panel. Seven of the providers of the library derive from this one.
template <typename TDisplay>
class DisplayProviderTFTCore : public DisplayProviderBase<TDisplay>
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
};

// Base of an SPI TFT provider that declares no destructor, as Display_ILI9325
// and the example in docs/DisplayProvider.md: this one releases the driver
// for it, at the cost of 26 bytes of RAM for its vtable.
template <typename TDisplay>
class DisplayProviderTFT : public DisplayProviderTFTCore<TDisplay>
{
public:
    // Releases the driver on behalf of the providers, which declare no destructor
    ~DisplayProviderTFT() override
    {
        this->destroy();
    }
};

#endif /* DISPLAY_PROVIDER_TFT_H */
