/*
 * DataBus.cpp - Class for accessing the data bus
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "DataBus.h"
#include "BusText.h"
#include "Model1LowLevel.h"

// Configure data bus port direction. Pins that become inputs have their
// latches cleared after the direction, which switches their pull-ups off: a
// latch that kept the last byte written would pull up the lines of every read
// that follows. Cleared before the direction, it would drive 0x00 for an
// instruction.
void DataBus::_configurePort(uint8_t config)
{
    Model1LowLevel::configWriteDataBus(config);
    if (config == 0)
    {
        Model1LowLevel::writeDataBus(0);
    }
}

// Put a value on the data lines
void DataBus::_writePort(uint8_t value)
{
    Model1LowLevel::writeDataBus(value);
}

// Read 8-bit data value from bus
uint8_t DataBus::readData() const
{
    return Model1LowLevel::readDataBus();
}

// Write 8-bit data value to bus
void DataBus::writeData(uint8_t data)
{
    if (!tryWrite(data))
    {
        ILogger::logErrF(_logger, F("DataBus: writeData(): bus is not writable; 0x%02X not driven"), data);
    }
}

// Get the current state of the data bus
char *DataBus::getState() const
{
    uint8_t dataConfig = Model1LowLevel::configReadDataBus();
    uint8_t data = Model1LowLevel::readDataBus();
    return _getState(F("DataBus"), F("DATA"), 20, busStatus(dataConfig), data);
}
