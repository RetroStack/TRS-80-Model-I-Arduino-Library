/*
 * AddressBus.cpp - Class for accessing the address bus
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "AddressBus.h"
#include "BusText.h"
#include "Model1LowLevel.h"

// Configure address bus port direction
void AddressBus::_configurePort(uint16_t config)
{
    Model1LowLevel::configWriteAddressBus(config);
}

// Put a value on the address lines
void AddressBus::_writePort(uint16_t value)
{
    Model1LowLevel::writeAddressBus(value);
}

// Read 16-bit memory address from bus
uint16_t AddressBus::readMemoryAddress() const
{
    return Model1LowLevel::readAddressBus();
}

// Write 16-bit memory address to bus
void AddressBus::writeMemoryAddress(uint16_t address)
{
    if (!tryWrite(address))
    {
        ILogger::logErrF(_logger, F("AddressBus: writeMemoryAddress(): bus is not writable; 0x%04X not driven"), address);
    }
}

// Write refresh address to bus
void AddressBus::writeRefreshAddress(uint8_t address)
{
    Model1LowLevel::writeAddressBus(address);
}

// Read 8-bit IO address from bus
uint8_t AddressBus::readIOAddress() const
{
    return Model1LowLevel::readAddressBus() & 0xFF;
}

// Write 8-bit IO address to bus
void AddressBus::writeIOAddress(uint8_t address)
{
    if (!tryWrite(address))
    {
        ILogger::logErrF(_logger, F("AddressBus: writeIOAddress(): bus is not writable; 0x%02X not driven"), address);
    }
}

// Get current state of address bus
char *AddressBus::getState() const
{
    uint16_t addrConfig = Model1LowLevel::configReadAddressBus();
    uint16_t addr = Model1LowLevel::readAddressBus();
    return _getState(F("AddressBus"), F("ADDR"), 31, busStatus16(addrConfig), addr);
}
