/*
 * AddressBus.h - Class for accessing the address bus
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef ADDRESS_BUS_H
#define ADDRESS_BUS_H

#include <Arduino.h>
#include "BusBase.h"

class AddressBus : public BusBase<AddressBus, uint16_t>
{
    friend class BusBase<AddressBus, uint16_t>; // Calls _configurePort() and _writePort()

private:
    void _configurePort(uint16_t config); // Set port configuration for direction control; the latches are left as they are
    void _writePort(uint16_t value);      // Put a value on the address lines

public:
    uint16_t readMemoryAddress() const;        // Read 16-bit memory address from bus
    void writeMemoryAddress(uint16_t address); // Write 16-bit memory address to bus
    void writeRefreshAddress(uint8_t address); // Write 8-bit refresh address for DRAM operations; the bus is not checked for being writable

    uint8_t readIOAddress() const;        // Read 8-bit I/O port address from bus
    void writeIOAddress(uint8_t address); // Write 8-bit I/O port address to bus

    char *getState() const; // Get current bus state for debugging as a new string that the caller must free(); nullptr when memory is out
};

#endif /* ADDRESS_BUS_H */
