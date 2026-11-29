/*
 * DataBus.h - Class for accessing the data bus
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef DATA_BUS_H
#define DATA_BUS_H

#include <Arduino.h>
#include "BusBase.h"

class DataBus : public BusBase<DataBus, uint8_t>
{
    friend class BusBase<DataBus, uint8_t>; // Calls _configurePort() and _writePort()

private:
    void _configurePort(uint8_t config); // Set port configuration for direction control; pins made inputs get their latches cleared, so no pull-up stays on
    void _writePort(uint8_t value);      // Put a value on the data lines

public:
    uint8_t readData() const;     // Read 8-bit data value from bus
    void writeData(uint8_t data); // Write 8-bit data value to bus

    char *getState() const; // Get current bus state for debugging as a new string that the caller must free(); nullptr when memory is out
};

#endif /* DATA_BUS_H */
