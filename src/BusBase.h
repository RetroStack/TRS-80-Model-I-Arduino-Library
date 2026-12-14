/*
 * BusBase.h - Shared behaviour for the address and data buses
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef BUS_BASE_H
#define BUS_BASE_H

#include <Arduino.h>
#include "ILogger.h"
#include "BusText.h"

// The part AddressBus and DataBus share. They differ in the width of the port, and DataBus also clears the latches of the pins
// it makes inputs; AddressBus leaves its latches to _release() and to Model1Class::deactivateTestSignal().
// CRTP, not a virtual _configurePort(): static dispatch is inlined on the bus-cycle path of Model1, which is timed in processor cycles.
template <typename TDerived, typename TWidth>
class BusBase
{
protected:
    ILogger *_logger;        // Logger instance for debugging output
    volatile bool _writable; // Flag indicating if bus is configured for writing

    // Switch all pins to outputs or to inputs, unless the flag says they are: all ones for output, all zeros for input
    void _setBus(bool writableOption)
    {
        if (_writable == writableOption)
            return;

        static_cast<TDerived *>(this)->_configurePort(
            writableOption ? (TWidth)~(TWidth)0 : (TWidth)0);
        _writable = writableOption;
    }

    // Make the pins inputs whatever the flag says: the direction register may have been written without it.
    // Then clear the latches, which leaves no pull-up on.
    // The flag is left to setAsReadable(): with begin() and end() among its callers, through this function, avr-gcc keeps it a
    // function of its own.
    // Set here, it is expanded into every write cycle, which then ends 10 processor cycles sooner: the write cycles would no
    // longer be the instructions that the bus-cycle gate compares and that the bench checks were reasoned from.
    void _release()
    {
        static_cast<TDerived *>(this)->_configurePort((TWidth)0);
        static_cast<TDerived *>(this)->_writePort((TWidth)0);
        setAsReadable();
    }

    // Get the state of the bus as a new string of `size` bytes that the caller frees: label, direction status, flag
    // and the pin levels `value` in binary; nullptr, logged under the class name `owner`, when memory is out
    char *_getState(const __FlashStringHelper *owner, const __FlashStringHelper *label, size_t size, char status, TWidth value) const
    {
        char *buffer = (char *)malloc(size);
        if (!buffer)
        {
            if (ILogger::isSet(_logger) && canLogAllocFailure(_logger))
            {
                ILogger::logErrF(_logger, F("%S: getState(): cannot allocate %u bytes"), owner, (unsigned int)size);
            }
            return nullptr;
        }

        char levels[sizeof(TWidth) * 8 + 1];
        snprintf_P(buffer, size, PSTR("%S<%c-%c>(%s)"), label, status, _writable ? 'w' : 'r',
                   (sizeof(TWidth) > 1) ? uint16ToBinary(value, levels) : uint8ToBinary(value, levels));
        return buffer;
    }

public:
    BusBase() : _logger(nullptr), _writable(false) {} // Constructor: no logger, bus taken as readable

    void begin() { _release(); } // Initialize bus pins and configuration
    void end() { _release(); }   // Reset bus to default state

    void setLogger(ILogger &logger) { _logger = &logger; } // Set logger for debugging output
    ILogger *getLogger() const { return _logger; }         // Get logger instance; nullptr when none is set

    bool isReadable() const { return !_writable; } // Check if bus is configured for reading
    bool isWritable() const { return _writable; }  // Check if bus is configured for writing

    void setAsReadable() { _setBus(false); } // Configure bus pins as inputs
    void setAsWritable() { _setBus(true); }  // Configure bus pins as outputs

    // Put a value on the lines of the bus if it is writable; false, with nothing driven, if it is not.
    // Logs nothing and is always inlined, for a bus cycle: that runs with interrupts off and is timed in processor cycles.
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
