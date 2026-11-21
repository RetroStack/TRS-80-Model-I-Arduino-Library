/*
 * DisplayProviderBase.h - Driver ownership shared by the display providers
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_PROVIDER_BASE_H
#define DISPLAY_PROVIDER_BASE_H

#include <new>
#include "DisplayProvider.h"

// A display provider owns one Adafruit driver object. Taking it over, handing
// it out, releasing it and refusing to be copied are the same for every panel
// and live here; DisplayProviderTFT and DisplayProviderMono add what a colour
// TFT and a 1-bit panel each answer on top.
//
// A sketch activates one or two providers, so this instantiates once or twice
// per binary rather than once per provider.
//
// There is no destructor here, and the class that derives from this one calls
// destroy() from its own. A destructor runs with the object's vtable pointer
// set to its own class, so a release in a template between DisplayProvider
// and the provider keeps that template's vtable in the sketch, 26 bytes of
// RAM. DisplayProviderTFT spends them on behalf of its providers; the
// monochrome providers release the driver themselves.
template <typename TDisplay>
class DisplayProviderBase : public DisplayProvider
{
protected:
    TDisplay *_display;

    // Replaces any existing instance and reports whether the new one was
    // allocated. Call this first in create(), before anything is called
    // through the pointer. Allocate with new (std::nothrow): plain new on AVR
    // runs the constructor on a null pointer when memory is out.
    bool _reset(TDisplay *created)
    {
        destroy();
        _display = created;
        return _display != nullptr;
    }

public:
    DisplayProviderBase() : _display(nullptr) {}

    // The driver instance has one owner
    DisplayProviderBase(const DisplayProviderBase &) = delete;
    DisplayProviderBase &operator=(const DisplayProviderBase &) = delete;

    Adafruit_GFX &getGFX() override
    {
        return *_display;
    }

    void destroy() override
    {
        if (_display)
        {
            delete _display;
            _display = nullptr;
        }
    }
};

#endif /* DISPLAY_PROVIDER_BASE_H */
