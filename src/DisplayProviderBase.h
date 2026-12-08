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

    // Replace any existing driver with a new one; false when that is null. Call this at the start of create(), after destroy(), with an
    // object from new (std::nothrow): plain new on AVR runs the constructor on a null pointer when memory is out. The object is allocated
    // before this runs, so without destroy() first the old driver and the new one are on the heap together for a moment.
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

    // Get the driver as Adafruit_GFX; without one, before create() succeeded or after destroy(), a surface of 0 by 0 pixels that draws nothing
    Adafruit_GFX &getGFX() override
    {
        Adafruit_GFX &m1NullGFX(); // The stand-in of NullGFX.cpp, declared here so that it is no name of the library's interface
        if (_display == nullptr)
        {
            return m1NullGFX();
        }
        return *_display;
    }

    // Delete the driver object, if there is one
    void destroy() override
    {
        if (_display)
        {
            // Sound: create() made the driver as TDisplay. Most Adafruit drivers have no virtual destructor, so GCC warns here from -Wall on (-Wdelete-non-virtual-dtor)
            delete _display;
            _display = nullptr;
        }
    }
};

#endif /* DISPLAY_PROVIDER_BASE_H */
