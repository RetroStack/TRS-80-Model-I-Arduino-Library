/*
 * BusBase.h - Shared behaviour for the address and data buses
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef BUS_BASE_H
#define BUS_BASE_H

#include <Arduino.h>
#include "ILogger.h"
#include "utils.h"

// AddressBus and DataBus are the same class at two widths: the direction flag,
// the logger, the readable/writable predicates and the direction switch are
// identical, and only the port width and the mask differ.
//
// This uses CRTP rather than a virtual _configurePort() deliberately. These
// objects sit on Model1's bus-cycle path, where the timing is measured in
// processor cycles; static dispatch inlines away to exactly the code the
// hand-written classes produced, where a vtable would add an indirect call to
// every direction switch and a pointer to every instance.
template <typename TDerived, typename TWidth>
class BusBase
{
protected:
    ILogger *_logger;        // Logger instance for debugging output
    volatile bool _writable; // Flag indicating if bus is configured for writing

    // All ones for output, all zeros for input, at whatever width TWidth is.
    void _setBus(bool writableOption)
    {
        if (_writable == writableOption)
            return;

        static_cast<TDerived *>(this)->_configurePort(
            writableOption ? (TWidth)~(TWidth)0 : (TWidth)0);
        _writable = writableOption;
    }

    // Make the pins inputs whatever the flag says. The direction register may
    // have been written without it, through Model1LowLevel or before begin().
    // The flag is brought in line by setAsReadable() and not set here: with
    // begin() and end() among its callers avr-gcc keeps setAsReadable() a
    // function of its own. Set here, it is expanded into every write cycle,
    // which then ends 10 processor cycles sooner.
    void _release()
    {
        static_cast<TDerived *>(this)->_configurePort((TWidth)0);
        setAsReadable();
    }

    // The state of the bus as a new string of `size` bytes, which the caller
    // frees: the label, the status character of the direction of the pins,
    // the flag and the levels `value` of the pins in binary. The label and
    // `owner`, the name of the class for the error that is logged when there
    // is no memory for the string, are held in flash.
    char *_getState(const __FlashStringHelper *owner, const __FlashStringHelper *label, size_t size, char status, TWidth value) const
    {
        char *buffer = (char *)malloc(size);
        if (!buffer)
        {
            ILogger::logErrF(_logger, F("%S: getState(): cannot allocate %u bytes"), owner, (unsigned int)size);
            return nullptr;
        }

        char levels[sizeof(TWidth) * 8 + 1];
        snprintf_P(buffer, size, PSTR("%S<%c-%c>(%s)"), label, status, _writable ? 'w' : 'r',
                   (sizeof(TWidth) > 1) ? uint16ToBinary(value, levels) : uint8ToBinary(value, levels));
        return buffer;
    }

public:
    BusBase() : _logger(nullptr), _writable(false) {}

    void begin() { _release(); } // Initialize bus pins and configuration
    void end() { _release(); }   // Reset bus to default state

    void setLogger(ILogger &logger) { _logger = &logger; } // Set logger for debugging output
    ILogger *getLogger() const { return _logger; }         // Get logger instance; nullptr when none is set

    bool isReadable() const { return !_writable; } // Check if bus is configured for reading
    bool isWritable() const { return _writable; }  // Check if bus is configured for writing

    void setAsReadable() { _setBus(false); } // Configure bus pins as inputs
    void setAsWritable() { _setBus(true); }  // Configure bus pins as outputs

    // Put a value on the lines of the bus if it is writable; false, with
    // nothing driven, if it is not. It logs nothing, so that a bus cycle can
    // use it: that runs with interrupts off, where a log line would hold the
    // refresh interrupt up for as long as it takes. Always inlined, as a call
    // and a return would add to the cycle.
    __attribute__((always_inline)) bool tryWrite(TWidth value)
    {
        if (!_writable)
        {
            return false;
        }
        static_cast<TDerived *>(this)->_writePort(value);
        return true;
    }
};

#endif /* BUS_BASE_H */
