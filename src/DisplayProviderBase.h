/*
 * DisplayProviderBase.h - Driver ownership shared by the display providers
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DISPLAY_PROVIDER_BASE_H
#define DISPLAY_PROVIDER_BASE_H

#include <new>
#include "DisplayProvider.h"

// Owns the one Adafruit driver object of a display provider: takes it over, hands it out, releases it and refuses to be copied.
// There is no destructor: a class that derives from this one calls destroy() from its own, as one here would keep the vtable of this template, 26 bytes of RAM, in the sketch.
template <typename TDisplay>
class DisplayProviderBase : public DisplayProvider
{
protected:
    TDisplay *_display; // The driver object; nullptr while there is none

    // Replace any existing driver with a new one; false when that is null. Call this first in create(), with an object
    // from new (std::nothrow): plain new on AVR runs the constructor on a null pointer when memory is out.
    bool _reset(TDisplay *created)
    {
        destroy();
        _display = created;
        return _display != nullptr;
    }

public:
    DisplayProviderBase() : _display(nullptr) {} // Constructor: no driver yet

    // The driver instance has one owner
    DisplayProviderBase(const DisplayProviderBase &) = delete;
    DisplayProviderBase &operator=(const DisplayProviderBase &) = delete;

    // Get the driver as Adafruit_GFX; valid only while there is a driver, after create() succeeded
    Adafruit_GFX &getGFX() override
    {
        return *_display;
    }

    // Delete the driver object, if there is one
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
