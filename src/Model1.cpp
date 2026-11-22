/*
 * Model1.cpp - Class for accessing the TRS-80 Model 1 low-level signals
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "Model1.h"
#include "utils.h"
#include <SD.h>
#include "SDCard.h"
#include "Model1LowLevel.h"

// Refresh trigger
//
// Fasted possible with current code:
//   (71+1) x 62.5ns = 4.5us -> 4.5us * 128 rows => 0.576ms
//
// Reasonable:
//   (89+1) x 62.5ns = 5.625us -> 5.625us * 128 rows => 0.720ms
//
// Reasonable:
//   (100+1) x 62.5ns = 6.3125us -> 6.3125us * 128 rows => 0.808ms
//
// Minimum needed:
//   (124+1) x 62.5ns = 7.8125us -> 7.8125us * 128 rows => 1.0ms
constexpr uint8_t CTC_TRIGGER = 89;

// Bits of _testWarningsLogged: what activateTestSignal() warns of once after each begin()
constexpr uint8_t TEST_WARNING_UNREFRESHED = 0x01; // TEST* without memory refresh
constexpr uint8_t TEST_WARNING_UNPOWERED = 0x02;   // TEST* while the DETECT_5V line reads low

// Define global instance
Model1Class Model1;

// Constructor
Model1Class::Model1Class() : _logger(nullptr),
                             _mutability(false), // Defines the mutability of the bus systems and signals (e.g. activate TEST signal)
                             _timer(-1),         // Set to default off
                             _testWarningsLogged(0)
{
    // Initializes memory refresh to default values
    deactivateMemoryRefresh();
}

// Initialize the Model1 interface with memory refresh timer
void Model1Class::begin(int refreshTimer)
{
    // Validate refresh timer parameter
    if (refreshTimer != -1 && refreshTimer != 1 && refreshTimer != 2)
    {
        if (_logger)
            _logger->warnF(F("Model1: Invalid refresh timer %d. Valid values are -1 (disabled), 1, or 2. Using disabled."), refreshTimer);
        refreshTimer = -1;
    }

    // Start from the released state. An earlier begin() may have left TEST*
    // asserted, the bus driven or a refresh timer selected.
    end();

    _addressBus.begin();
    _dataBus.begin();

    _initSystemControlSignals();
    _initExternalControlSignals();

    _deactivateBusControlSignals();
    _deactivateBusAccessSignals();

    _timer = refreshTimer;
    _testWarningsLogged = 0;

    if (refreshTimer == 1)
    {
        _setupMemoryRefreshTimer1();
    }
    else if (refreshTimer == 2)
    {
        _setupMemoryRefreshTimer2();
    }
    else
    {
        deactivateMemoryRefresh();
    }

    // The timer is no longer free for PWM, and its interrupt has no handler
    // unless the sketch defines one
    if (refreshTimer != -1 && _logger)
    {
        _logger->warnF(F("Model1: Timer %d runs memory refresh. The sketch has to define ISR(TIMER%d_COMPA_vect). The M1Shield LED switches %S on and off without PWM."),
                       refreshTimer, refreshTimer, (refreshTimer == 1) ? PSTR("green and red") : PSTR("blue"));
    }
}

// Shutdown the Model1 interface
void Model1Class::end()
{
    // Order matters, and this used to be backwards. Releasing the buses first
    // left the refresh ISR -- which fires roughly every 5.6us and writes the
    // address bus -- driving pins that had already been reconfigured as inputs.
    // And nothing set the bus immutable or released TEST*, so _checkMutability()
    // still passed after end(): a read pulsed control lines on input pins and
    // returned garbage rather than refusing, while the Z80 stayed halted.
    //
    // deactivateTestSignal() already performs that sequence in the right order,
    // so reuse it when TEST* is asserted.
    if (Model1LowLevel::readTEST() == LOW)
    {
        deactivateTestSignal();
    }
    else
    {
        deactivateMemoryRefresh();
        _setImmutable();
        _deactivateBusAccessSignals();
        _deactivateBusControlSignals();
    }

    _addressBus.end();
    _dataBus.end();

    // WAIT* and INT* may still be asserted, and all three external control
    // signals are still driven
    _releaseExternalControlSignals();

    // The refresh interrupt is masked by now; the timer goes back as well
    _releaseMemoryRefreshTimer();
}

// Set the logger for debugging output
void Model1Class::setLogger(ILogger &logger)
{
    _logger = &logger;
    _addressBus.setLogger(logger);
    _dataBus.setLogger(logger);
}

// Get the logger for debugging output
ILogger *Model1Class::getLogger() const
{
    return _logger;
}

// ----------------------------------------
// ---------- Address Space
// ----------------------------------------

// Check if address is in ROM range (0x0000-0x2FFF)
bool Model1Class::isROMAddress(uint16_t address) const
{
    return (address <= M1_ROM_END);
}

// Check if address is in unused range (0x3000-0x37DF)
bool Model1Class::isUnusedAddress(uint16_t address) const
{
    return (address >= M1_UNUSED_START && address <= M1_UNUSED_END);
}

// Check if address is memory-mapped I/O (0x37E0-0x37FF)
bool Model1Class::isMemoryMappedIOAddress(uint16_t address) const
{
    return (address >= M1_MEMORY_MAPPED_IO_START && address <= M1_MEMORY_MAPPED_IO_END);
}

// Check if address is keyboard range (0x3800-0x3BFF)
bool Model1Class::isKeyboardAddress(uint16_t address) const
{
    return (address >= M1_KEYBOARD_START && address <= M1_KEYBOARD_END); // memory space is shadowed from 0x3900 to 0x3BFF (3x)
}

// Check if address is video memory range (0x3C00-0x3FFF)
bool Model1Class::isVideoAddress(uint16_t address) const
{
    return (address >= M1_VIDEO_START && address <= M1_VIDEO_END);
}

// Check if address is system memory range (0x4000-0x41FF)
bool Model1Class::isSystemAddress(uint16_t address) const
{
    return (address >= M1_SYSTEM_START && address <= M1_SYSTEM_END);
}

// Check if address is lower memory range (0x4200-0x7FFF)
bool Model1Class::isLowerMemoryAddress(uint16_t address) const
{
    return (address >= M1_LOWER_RAM_START && address <= M1_LOWER_RAM_END);
}

// Check if address is higher memory range (0x8000-0xFFFF)
bool Model1Class::isHigherMemoryAddress(uint16_t address) const
{
    return (address >= M1_HIGHER_RAM_START && address <= M1_HIGHER_RAM_END);
}

// ----------------------------------------
// ---------- Mutability
// ----------------------------------------

// Set mutable
void Model1Class::_setMutable()
{
    _setMutability(true);
}

// Set immutability
void Model1Class::_setImmutable()
{
    _setMutability(false);
}

// Set mutability
void Model1Class::_setMutability(bool value)
{
    _mutability = value;
}

// Check mutability
bool Model1Class::_isMutable() const
{
    return _mutability;
}

// Check mutability
bool Model1Class::_checkMutability() const
{
    bool mutability = _isMutable();
    if (!mutability)
    {
        if (_logger)
            _logger->errF(F("Model1: System is not mutable, but a request to access the system was made."));
    }
    return mutability;
}

// Check if the bus can be driven
bool Model1Class::isMutable() const
{
    return _mutability;
}

// ----------------------------------------
// ---------- Refresh
// ----------------------------------------

// Setup memory refresh timer 1
void Model1Class::_setupMemoryRefreshTimer1()
{
    uint8_t oldSREG = SREG;
    noInterrupts();

    // Reset and init
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;
    TIMSK1 &= ~(1 << OCIE1A);

    OCR1A = CTC_TRIGGER;

    TCCR1B |= (1 << WGM12); // Turn on CTC mode
    TCCR1B |= (1 << CS10);  // Set prescaler to 1

    SREG = oldSREG;
}

// Setup memory refresh timer 2
void Model1Class::_setupMemoryRefreshTimer2()
{
    uint8_t oldSREG = SREG;
    noInterrupts();

    // Reset and init
    TCCR2A = 0;
    TCCR2B = 0;
    TCNT2 = 0;
    TIMSK2 &= ~(1 << OCIE2A);

    OCR2A = CTC_TRIGGER;

    TCCR2A |= (1 << WGM21); // Turn on CTC mode
    TCCR2B |= (1 << CS20);  // Set prescaler to 1

    SREG = oldSREG;
}

// Give the selected refresh timer back
void Model1Class::_releaseMemoryRefreshTimer()
{
    deactivateMemoryRefresh();

    // The configuration the Arduino core starts both timers with, and which
    // analogWrite() relies on: 8-bit phase correct PWM at a prescaler of 64
    if (_timer == 1)
    {
        TCCR1A = (1 << WGM10);
        TCCR1B = (1 << CS11) | (1 << CS10);
    }
    else if (_timer == 2)
    {
        TCCR2A = (1 << WGM20);
        TCCR2B = (1 << CS22);
    }

    _timer = -1;
}

// Activate memory refresh
void Model1Class::activateMemoryRefresh()
{
    // The timer is set up again from zero: an analogWrite() on one of its
    // pins or a tone() since begin() leaves it with another mode or period
    if (_timer == 1)
    {
        _setupMemoryRefreshTimer1();
        _activeRefresh = true;
        TIMSK1 |= (1 << OCIE1A); // Enable timer compare interrupt
    }
    else if (_timer == 2)
    {
        _setupMemoryRefreshTimer2();
        _activeRefresh = true;
        TIMSK2 |= (1 << OCIE2A); // Enable timer compare interrupt
    }
    else
    {
        // Nothing would refresh; the state must not claim otherwise
        if (_logger)
            _logger->warnF(F("Model1: No refresh timer was selected in begin(). Memory refresh stays off."));
    }
}

// Deactivate memory refresh
void Model1Class::deactivateMemoryRefresh()
{
    if (_timer == 1)
    {
        TIMSK1 &= ~(1 << OCIE1A); // Disable timer compare interrupt
    }
    else if (_timer == 2)
    {
        TIMSK2 &= ~(1 << OCIE2A); // Disable timer compare interrupt
    }
    _activeRefresh = false;
}

// Get the refresh timer selected in begin()
int Model1Class::getRefreshTimer() const
{
    return _timer;
}

// Check if memory refresh is running
bool Model1Class::isMemoryRefreshActive() const
{
    return _activeRefresh;
}

// Refresh the next memory row
void Model1Class::nextUpdate()
{
    _refreshNextMemoryRow();
}

// Refresh the next memory row
void Model1Class::_refreshNextMemoryRow()
{
    // This function expects mutibility as well as that the refresh is activated
    uint8_t currentRefreshRow = _nextMemoryRefreshRow;

    // Prepare next address; quicker way to manage overflow
    _nextMemoryRefreshRow = (_nextMemoryRefreshRow + 1) & 0x7F;

    // Set address
    _addressBus.writeRefreshAddress(currentRefreshRow);

    // Timing of various signals
    Model1LowLevel::writeRAS(LOW); // 45ns (62.5ns, but when the pulse is down)
    asmNoop();                     // 125ns
    asmNoop();                     // 125ns
    asmNoop();                     // 125ns

    // Reset, leaving address as-is
    Model1LowLevel::writeRAS(HIGH); // 45ns (62.5ns, but when the pulse is down)
}

// ----------------------------------------
// ---------- Memory
// ----------------------------------------

// Read memory with single byte
uint8_t Model1Class::readMemory(uint16_t address)
{
    // Verification of access
    if (!_checkMutability())
        return 0;

    uint8_t oldSREG = SREG;
    noInterrupts();

    // Set address and then data
    _addressBus.writeMemoryAddress(address);

    // Timing of various signals
    Model1LowLevel::writeRAS(LOW);
    Model1LowLevel::writeRD(LOW);
    Model1LowLevel::writeMUX(HIGH);
    Model1LowLevel::writeCAS(LOW);
    asmWait(3); // 772 ns

    // Read data
    uint8_t data = _dataBus.readData();

    // Reset, leaving address as-is
    Model1LowLevel::writeCAS(HIGH);
    Model1LowLevel::writeRD(HIGH);
    Model1LowLevel::writeRAS(HIGH);
    Model1LowLevel::writeMUX(LOW);

    SREG = oldSREG;

    return data;
}

// Write memory with single byte
bool Model1Class::writeMemory(uint16_t address, uint8_t data)
{
    // Verification of access
    if (!_checkMutability())
        return false;

    uint8_t oldSREG = SREG;
    noInterrupts();

    // Configure bus
    _dataBus.setAsWritable();

    // Set address and then data
    _addressBus.writeMemoryAddress(address);
    _dataBus.writeData(data);

    // Timing of various signals
    Model1LowLevel::writeRAS(LOW);
    asmNoop();
    asmNoop();
    asmNoop();
    Model1LowLevel::writeWR(LOW);
    Model1LowLevel::writeMUX(HIGH);
    Model1LowLevel::writeCAS(LOW);
    asmWait(1); // 252 ns

    // Reset, leaving address as-is, removing data
    Model1LowLevel::writeWR(HIGH);
    Model1LowLevel::writeCAS(HIGH);
    Model1LowLevel::writeRAS(HIGH);
    Model1LowLevel::writeMUX(LOW);
    _dataBus.setAsReadable();

    SREG = oldSREG;
    return true;
}

// Read memory with length
uint8_t *Model1Class::readMemory(uint16_t address, uint16_t length)
{
    if (length == 0)
        return nullptr;

    // Verification of access, once for the whole block
    if (!_checkMutability())
        return nullptr;

    uint8_t *buffer = (uint8_t *)malloc(length * sizeof(uint8_t));
    if (!buffer)
    {
        if (_logger)
        {
            _logger->errF(F("Model1: Failed to allocate memory buffer for readMemory (%u bytes)"), length);
        }
        return nullptr;
    }

    for (uint16_t i = 0; i < length; i++)
    {
        buffer[i] = readMemory(address + i);
    }

    return buffer;
}

// Write memory block
bool Model1Class::writeMemory(uint16_t address, const uint8_t *data, uint16_t length)
{
    return writeMemory(address, data, length, 0);
}

// Write memory with offset
bool Model1Class::writeMemory(uint16_t address, const uint8_t *data, uint16_t length, uint16_t offset)
{
    if (!data)
    {
        if (_logger)
            _logger->errF(F("Model1: writeMemory called with null data pointer"));
        return false;
    }
    if (length == 0)
    {
        if (_logger)
            _logger->warnF(F("Model1: writeMemory called with length 0"));
        return true; // Nothing to do; the requested state already holds
    }
    for (uint16_t i = 0; i < length; i++)
    {
        if (!writeMemory(address + i, data[offset + i]))
            return false;
    }
    return true;
}

// Copy memory from one location to another
bool Model1Class::copyMemory(uint16_t sourceAddress, uint16_t destinationAddress, uint16_t length)
{
    if (length == 0)
    {
        if (_logger)
            _logger->warnF(F("Model1: Copy memory called with length 0 - no action taken"));
        return true; // Nothing to do; the requested state already holds
    }
    if (destinationAddress == sourceAddress)
    {
        if (_logger)
            _logger->warnF(F("Model1: Copy memory called with same src and dst address 0x%04X - no action taken"), sourceAddress);
        return true; // Nothing to do; the requested state already holds
    }

    // A destination inside the source range is filled from the last byte
    // down, so that no byte is overwritten before it has been read
    bool backward = copyOverlapsAhead(sourceAddress, destinationAddress, length);
    if (backward && copyOverlapsAhead(destinationAddress, sourceAddress, length))
    {
        // More than half the address space, wrapping onto itself at both
        // ends: neither direction keeps the source intact
        if (_logger)
            _logger->errF(F("Model1: Memory copy src:0x%04X dst:0x%04X len:%u overlaps at both ends and cannot be done"), sourceAddress, destinationAddress, length);
        return false;
    }

    // Verification of access, once for the whole block
    if (!_checkMutability())
        return false;

    for (uint16_t i = 0; i < length; i++)
    {
        uint16_t offset = backward ? (uint16_t)(length - 1 - i) : i;
        if (!writeMemory((uint16_t)(destinationAddress + offset), readMemory((uint16_t)(sourceAddress + offset))))
            return false;
    }
    return true;
}

// Fill memory with a single value
bool Model1Class::fillMemory(uint8_t fillData, uint16_t address, uint16_t length)
{
    for (uint16_t i = 0; i < length; i++)
    {
        if (!writeMemory(address + i, fillData))
            return false;
    }
    return true;
}

// Fill memory with data from a buffer
bool Model1Class::fillMemory(const uint8_t *fillData, uint16_t length, uint16_t address, uint16_t lengthInBytes)
{
    if (!fillData)
    {
        if (_logger)
            _logger->errF(F("Model1: fillMemory called with null fill_data pointer"));
        return false;
    }
    if (length == 0)
    {
        if (_logger)
            _logger->warnF(F("Model1: fillMemory called with length 0"));
        return true; // Nothing to do; the requested state already holds
    }
    if (lengthInBytes == 0)
    {
        if (_logger)
            _logger->warnF(F("Model1: fillMemory called with length_in_bytes 0"));
        return true; // Nothing to do; the requested state already holds
    }
    for (uint16_t i = 0; i < lengthInBytes; i += length)
    {
        for (uint16_t j = 0; j < length; j++)
        {
            // Stop before writing past the end of the region, not after.
            // This is the normal end of the fill, not a refusal.
            if (i + j >= lengthInBytes)
                return true;

            if (!writeMemory(address + i + j, fillData[j]))
                return false;
        }
    }
    return true;
}

// ----------------------------------------
// ---------- IO
// ----------------------------------------

// Read from I/O port
uint8_t Model1Class::readIO(uint8_t address)
{
    // Verification of access
    if (!_checkMutability())
        return 0;

    uint8_t oldSREG = SREG;
    noInterrupts();

    // Set address and then data
    _addressBus.writeIOAddress(address);

    // Timing of various signals
    Model1LowLevel::writeIN(LOW);
    Model1LowLevel::writeMUX(HIGH);
    Model1LowLevel::writeCAS(LOW);

    // Read data
    uint8_t data = _dataBus.readData();

    // Reset, leaving address as-is
    Model1LowLevel::writeCAS(HIGH);
    Model1LowLevel::writeIN(HIGH);
    Model1LowLevel::writeMUX(LOW);

    SREG = oldSREG;

    return data;
}

// Write to I/O port
bool Model1Class::writeIO(uint8_t address, uint8_t data)
{
    // Verification of access
    if (!_checkMutability())
        return false;

    uint8_t oldSREG = SREG;
    noInterrupts();

    // Configure bus
    _dataBus.setAsWritable();

    // Set address and then data
    _addressBus.writeIOAddress(address);
    _dataBus.writeData(data);

    // Timing of various signals
    Model1LowLevel::writeOUT(LOW);
    Model1LowLevel::writeMUX(HIGH);
    Model1LowLevel::writeCAS(LOW);
    asmWait(1); // 252 ns

    // Reset, leving address as-is, removing data
    Model1LowLevel::writeCAS(HIGH);
    Model1LowLevel::writeOUT(HIGH);
    Model1LowLevel::writeMUX(LOW);
    _dataBus.setAsReadable();

    SREG = oldSREG;
    return true;
}

// ----------------------------------------
// ---------- System Control Signals
// ----------------------------------------

// Initialize system control signals
void Model1Class::_initSystemControlSignals()
{
    Model1LowLevel::writeSYS_RES(LOW);
    Model1LowLevel::writeINT_ACK(LOW);

    Model1LowLevel::configWriteSYS_RES(INPUT);
    Model1LowLevel::configWriteINT_ACK(INPUT);
}

// Read the system reset signal
bool Model1Class::readSystemResetSignal() const
{
    return Model1LowLevel::readSYS_RES() == LOW ? true : false;
}

// Read the INT_ACK signal
bool Model1Class::readInterruptAcknowledgeSignal() const
{
    return Model1LowLevel::readINT_ACK() == LOW ? true : false;
}

// Check if the DETECT_5V line reads high
bool Model1Class::isPowered() const
{
    // The pin is only read. It carries what edge pin 39 does: +5V from a
    // Model 1 that supplies it there and is switched on.
    return pinRead(DETECT_5V) == HIGH;
}

// ----------------------------------------
// ---------- Memory Control Signals
// ----------------------------------------

// Activate bus control signals
void Model1Class::_activateBusControlSignals()
{
    _resetBusControlSignals();

    Model1LowLevel::configWriteRAS(OUTPUT);
    Model1LowLevel::configWriteMUX(OUTPUT);
    Model1LowLevel::configWriteCAS(OUTPUT);
}

// Deactivate bus control signals
void Model1Class::_deactivateBusControlSignals()
{
    Model1LowLevel::configWriteRAS(INPUT);
    Model1LowLevel::configWriteMUX(INPUT);
    Model1LowLevel::configWriteCAS(INPUT);
}

// Reset bus control signals
void Model1Class::_resetBusControlSignals()
{
    Model1LowLevel::writeRAS(HIGH);
    Model1LowLevel::writeMUX(LOW);
    Model1LowLevel::writeCAS(HIGH);
}

// ----------------------------------------
// ---------- Memory Access Signals
// ----------------------------------------

// Activate bus access signals
void Model1Class::_activateBusAccessSignals()
{
    _resetBusAccessSignals();

    Model1LowLevel::configWriteRD(OUTPUT);
    Model1LowLevel::configWriteWR(OUTPUT);

    Model1LowLevel::configWriteIN(OUTPUT);
    Model1LowLevel::configWriteOUT(OUTPUT);
}

// Deactivate bus access signals
void Model1Class::_deactivateBusAccessSignals()
{
    Model1LowLevel::configWriteRD(INPUT);
    Model1LowLevel::configWriteWR(INPUT);

    Model1LowLevel::configWriteIN(INPUT);
    Model1LowLevel::configWriteOUT(INPUT);
}

// Reset bus access signals
void Model1Class::_resetBusAccessSignals()
{
    Model1LowLevel::writeRD(HIGH);
    Model1LowLevel::writeWR(HIGH);
    Model1LowLevel::writeIN(HIGH);
    Model1LowLevel::writeOUT(HIGH);
}

// ----------------------------------------
// ---------- External Control Signals
// ----------------------------------------

// Initialize external control signals
void Model1Class::_initExternalControlSignals()
{
    Model1LowLevel::writeINT(HIGH);
    Model1LowLevel::writeTEST(HIGH);
    Model1LowLevel::writeWAIT(HIGH);

    Model1LowLevel::configWriteINT(OUTPUT);
    Model1LowLevel::configWriteTEST(OUTPUT);
    Model1LowLevel::configWriteWAIT(OUTPUT);
}

// Release external control signals
void Model1Class::_releaseExternalControlSignals()
{
    // Inactive level first, for a signal that is still asserted
    Model1LowLevel::writeINT(HIGH);
    Model1LowLevel::writeTEST(HIGH);
    Model1LowLevel::writeWAIT(HIGH);

    Model1LowLevel::configWriteINT(INPUT);
    Model1LowLevel::configWriteTEST(INPUT);
    Model1LowLevel::configWriteWAIT(INPUT);

    // Only now the latches go low, which switches the pull-ups off: the pins
    // are inputs as they were before begin(). Low on a pin that is still an
    // output would assert the signal.
    Model1LowLevel::writeINT(LOW);
    Model1LowLevel::writeTEST(LOW);
    Model1LowLevel::writeWAIT(LOW);
}

// Warn that a signal is already in the state it was asked to take
void Model1Class::_warnUnchanged(const __FlashStringHelper *message)
{
    if (_logger)
        _logger->warnF(message);
}

// ---------- Interrupt Request Signal

// Set the INT* signal
void Model1Class::_setInterruptRequestSignal(bool value)
{
    Model1LowLevel::writeINT(value ? LOW : HIGH);
}

// Trigger an interrupt
bool Model1Class::triggerInterrupt(uint8_t interrupt, uint16_t timeoutPolls)
{
    // TEST* holds the CPU off the bus, where it acknowledges nothing
    if (Model1LowLevel::readTEST() == LOW)
    {
        if (_logger)
            _logger->errF(F("Model1: Interrupt not triggered. The CPU cannot acknowledge while TEST* is active."));
        return false;
    }

    activateInterruptRequestSignal();

    for (uint16_t i = 0; i < timeoutPolls; i++)
    {
        if (Model1LowLevel::readINT_ACK() == LOW)
        {
            _dataBus.setAsWritable();
            _dataBus.writeData(interrupt);

            asmWait(3);
            deactivateInterruptRequestSignal();
            asmWait(3);

            _dataBus.setAsReadable();

            return true;
        }
        asmNoop();
    }

    deactivateInterruptRequestSignal();

    if (_logger)
        _logger->errF(F("Model1: Interrupt trigger timeout - CPU did not respond within %u polls of INT_ACK*"), timeoutPolls);
    return false; // CPU did not respond within timeout
}

// Check if INT* signal is active
bool Model1Class::hasActiveInterruptRequestSignal() const
{
    return Model1LowLevel::readINT() == LOW;
}

// Activate the INT* signal
void Model1Class::activateInterruptRequestSignal()
{
    if (hasActiveInterruptRequestSignal())
    {
        _warnUnchanged(F("Model1: INT* signal already active."));
        return;
    }

    _setInterruptRequestSignal(true);
}

// Deactivate the INT* signal
void Model1Class::deactivateInterruptRequestSignal()
{
    if (!hasActiveInterruptRequestSignal())
    {
        _warnUnchanged(F("Model1: INT* signal already deactivated."));
        return;
    }

    _setInterruptRequestSignal(false);
}

// ---------- Test Signal

// Set the TEST* signal
void Model1Class::_setTestSignal(bool value)
{
    Model1LowLevel::writeTEST(value ? LOW : HIGH);
}

// Check if TEST signal is active
bool Model1Class::hasActiveTestSignal() const
{
    return Model1LowLevel::readTEST() == LOW;
}

// Get current state as a string
void Model1Class::activateTestSignal()
{
    // Only begin() makes TEST* an output. Before that a write to it asserts
    // nothing, and the Model 1 still drives every line this would drive.
    if (Model1LowLevel::configReadTEST() != OUTPUT)
    {
        if (_logger)
            _logger->errF(F("Model1: TEST* is not an output. Call begin() before activateTestSignal()."));
        return;
    }

    if (Model1LowLevel::readTEST() == LOW)
    {
        _warnUnchanged(F("Model1: TEST* signal already active."));
        return;
    }

    // Said before the bus is taken, so that the line does not add to the time
    // without refresh
    if (_timer == -1 && _logger && !(_testWarningsLogged & TEST_WARNING_UNREFRESHED))
    {
        _testWarningsLogged |= TEST_WARNING_UNREFRESHED;
        _logger->warnF(F("Model1: TEST* is activated without memory refresh. Dynamic RAM loses its contents while TEST* is held; begin(1) or begin(2) selects a refresh timer."));
    }

    // A low DETECT_5V line does not refuse the bus: the pin is not wired to
    // edge pin 39 on every setup, and not every Model 1 supplies +5V there
    if (_logger && !(_testWarningsLogged & TEST_WARNING_UNPOWERED) && !isPowered())
    {
        _testWarningsLogged |= TEST_WARNING_UNPOWERED;
        _logger->warnF(F("Model1: DETECT_5V (pin 17) reads low. The Model 1 appears to be off, unless pin 17 is not wired to edge pin 39 or this Model 1 has no +5V on that pin. TEST* is activated anyway."));
    }

    // Activate the TEST* signal
    _setTestSignal(true);

    // Wait to avoid contention
    asmWait(16); // Wait 4us. Only need 3 (value 12) for 5T, but this is to be safe

    // Set the signals as active from external system
    _addressBus.setAsWritable();
    _dataBus.setAsReadable();
    _activateBusControlSignals();
    _activateBusAccessSignals();

    // Mark bus as mutable, enabling write requests from this code
    _setMutable();

    // Activate background services
    if (_timer != -1)
    {
        activateMemoryRefresh();
    }
}

// Deactivate TEST signal
void Model1Class::deactivateTestSignal()
{
    if (Model1LowLevel::readTEST() == HIGH)
    {
        _warnUnchanged(F("Model1: TEST* signal already deactivated."));
        return;
    }

    // Deactivate background services
    if (_timer != -1)
    {
        deactivateMemoryRefresh();
    }

    // Set bus as immutable, blocking write requests from this code
    _setImmutable();

    // Set the signals as inactive from external system
    _deactivateBusAccessSignals();
    _deactivateBusControlSignals();
    _dataBus.setAsReadable();
    _addressBus.setAsReadable();

    // Deactivate TEST* signal
    _setTestSignal(false);

    // Wait to avoid contention
    asmWait(16); // Wait 4us. Only need 3 (value 12) for 5T, but this is to be safe
}

// ---------- Wait Signal

// Set the WAIT* signal
void Model1Class::_setWaitSignal(bool value)
{
    Model1LowLevel::writeWAIT(value ? LOW : HIGH);
}

// Check if WAIT signal is active
bool Model1Class::hasActiveWaitSignal() const
{
    return Model1LowLevel::readWAIT() == LOW;
}

// Activate WAIT signal
void Model1Class::activateWaitSignal()
{
    if (hasActiveWaitSignal())
    {
        _warnUnchanged(F("Model1: WAIT* signal already active."));
        return;
    }

    _setWaitSignal(true);
}

// Get current state as a string
void Model1Class::deactivateWaitSignal()
{
    if (!hasActiveWaitSignal())
    {
        _warnUnchanged(F("Model1: WAIT* signal already deactivated."));
        return;
    }

    _setWaitSignal(false);
}

// ---------- State

// Get current state as a string
char *Model1Class::getState() const
{
    char *addrStatus = _addressBus.getState();
    char *dataStatus = _dataBus.getState();

    const int LEN = 255;
    char *buffer = (char *)malloc(LEN * sizeof(char));
    if (!buffer)
    {
        if (_logger)
        {
            _logger->errF(F("Model1: Failed to allocate memory for state string"));
        }
        free(addrStatus);
        free(dataStatus);
        return nullptr;
    }

    // Handle null returns from bus getState methods
    if (!addrStatus || !dataStatus)
    {
        if (_logger)
        {
            _logger->errF(F("Model1: Failed to get bus state information"));
        }
        free(buffer);
        free(addrStatus);
        free(dataStatus);
        return nullptr;
    }

    snprintf(
        buffer,
        LEN,
        "Mut<%c>, RfshEn<%c>, RfshRow<%3.d>, RD<%c>(%d), WR<%c>(%d), IN<%c>(%d), OUT<%c>(%d), %s, %s, RAS<%c>(%d), CAS<%c>(%d), MUX<%c>(%d), SYS_RES<%c>(%d), INT_ACK<%c>(%d), INT<%c>(%d), TEST<%c>(%d), WAIT<%c>(%d)",

        _mutability ? 'T' : 'F',
        _activeRefresh ? 'T' : 'F',
        _nextMemoryRefreshRow,

        pinStatus(Model1LowLevel::configReadRD()), Model1LowLevel::readRD(),
        pinStatus(Model1LowLevel::configReadWR()), Model1LowLevel::readWR(),
        pinStatus(Model1LowLevel::configReadIN()), Model1LowLevel::readIN(),
        pinStatus(Model1LowLevel::configReadOUT()), Model1LowLevel::readOUT(),

        addrStatus,
        dataStatus,

        pinStatus(Model1LowLevel::configReadRAS()), Model1LowLevel::readRAS(),
        pinStatus(Model1LowLevel::configReadCAS()), Model1LowLevel::readCAS(),
        pinStatus(Model1LowLevel::configReadMUX()), Model1LowLevel::readMUX(),

        pinStatus(Model1LowLevel::configReadSYS_RES()), Model1LowLevel::readSYS_RES(),
        pinStatus(Model1LowLevel::configReadINT_ACK()), Model1LowLevel::readINT_ACK(),

        pinStatus(Model1LowLevel::configReadINT()), Model1LowLevel::readINT(),
        pinStatus(Model1LowLevel::configReadTEST()), Model1LowLevel::readTEST(),
        pinStatus(Model1LowLevel::configReadWAIT()), Model1LowLevel::readWAIT());

    free(addrStatus);
    free(dataStatus);

    return buffer;
}

// Get current state data
uint64_t Model1Class::getStateData() const
{
    return Model1LowLevel::getStateData();
}

// Get current state configuration data
uint64_t Model1Class::getStateConfigData() const
{
    return Model1LowLevel::getStateConfigData();
}

// Log current state to logger
void Model1Class::logState()
{
    if (!_logger)
        return;

    char *state = getState();
    if (!state)
        return; // getState() has logged why

    // A line through the flash format path of the logger holds 127
    // characters, so the state goes out in parts that end between two fields
    const uint16_t PART_LENGTH = 100;
    char *part = state;
    while (*part)
    {
        uint16_t length = textPartLength(part, PART_LENGTH);
        if (length == 0)
            break;

        char next = part[length];
        part[length] = '\0';
        _logger->infoF(F("Model1: State: %s"), part);
        part[length] = next;

        part += length;
        if (part[0] == ',' && part[1] == ' ')
            part += 2;
    }

    free(state);
}

// ---------- Version

// Get version major
uint8_t Model1Class::getVersionMajor() const
{
    return M1_VERSION_MAJOR;
}

// Get version minor
uint8_t Model1Class::getVersionMinor() const
{
    return M1_VERSION_MINOR;
}

// Get version revision
uint8_t Model1Class::getVersionRevision() const
{
    return M1_VERSION_REVISION;
}

// Get version string
char *Model1Class::getVersion() const
{
    const int LEN = 255;
    char *buffer = (char *)malloc(LEN * sizeof(char));
    if (!buffer)
    {
        if (_logger)
        {
            _logger->errF(F("Model1: Failed to allocate memory for version string"));
        }
        return nullptr;
    }

    snprintf(
        buffer,
        LEN,
        "%d.%d.%d",
        M1_VERSION_MAJOR,
        M1_VERSION_MINOR,
        M1_VERSION_REVISION);
    return buffer;
}

// Print memory contents with specified formatting options
bool Model1Class::printMemoryContents(uint16_t start, uint16_t length, PRINT_STYLE style, bool relative, uint16_t bytesPerLine)
{
    if (!_logger)
        return false;

    return printMemoryContents(*_logger, start, length, style, relative, bytesPerLine);
}

// Print memory contents with specified formatting options
bool Model1Class::printMemoryContents(Print &output, uint16_t start, uint16_t length, PRINT_STYLE style, bool relative, uint16_t bytesPerLine)
{
    if (bytesPerLine == 0 || bytesPerLine > 60)
    {
        if (_logger)
            _logger->errF(F("Model1: Unsupported value for bytesPerLine with %d."), bytesPerLine);
        return false;
    }

    // Verification of access, once for the whole block
    if (!_checkMutability())
        return false;

    uint8_t *buffer = (uint8_t *)malloc(bytesPerLine);
    if (!buffer)
    {
        if (_logger)
            _logger->errF(F("Model1: Cannot allocate byte buffer."));
        return false;
    }

    uint16_t lineLength = 6; // "0000: "
    if (style == HEXADECIMAL || style == BOTH)
        lineLength += 3 * bytesPerLine;
    if (style == BOTH)
        lineLength += 3; // " |" and closing '|'
    if (style == ASCII || style == BOTH)
        lineLength += bytesPerLine;
    lineLength += 1;

    char *lineBuffer = (char *)malloc(lineLength);
    if (!lineBuffer)
    {
        if (_logger)
            _logger->errF(F("Model1: Cannot allocate line buffer."));
        free(buffer);
        return false;
    }

    // offset is 32-bit so that stepping it by bytesPerLine cannot wrap at 65536
    // and restart the range; the addresses derived from it stay 16-bit and are
    // still allowed to wrap, which is how the Model 1 address space behaves.
    for (uint32_t offset = 0;; offset += bytesPerLine)
    {
        uint16_t lineLengthActual = chunkLength(offset, length, bytesPerLine);
        if (lineLengthActual == 0)
            break;

        // Load from ROM
        for (uint16_t i = 0; i < lineLengthActual; ++i)
        {
            buffer[i] = readMemory((uint16_t)(start + offset + i));
        }

        // Build the line string
        char *p = lineBuffer;

        // Address
        uint16_t addr = relative ? (uint16_t)offset : (uint16_t)(start + offset);
        p += sprintf(p, "%04X: ", addr);

        // Hex bytes
        if (style == BOTH || style == HEXADECIMAL)
        {
            for (uint16_t i = 0; i < bytesPerLine; ++i)
            {
                if (i < lineLengthActual)
                {
                    p += sprintf(p, "%02X ", buffer[i]);
                }
                else
                {
                    p += sprintf(p, "   "); // Padding for short lines
                }
            }
        }

        if (style == BOTH)
        {
            p += sprintf(p, " |");
        }

        // ASCII representation
        if (style == BOTH || style == ASCII)
        {
            for (uint16_t i = 0; i < lineLengthActual; ++i)
            {
                uint8_t b = buffer[i];
                if (b >= 32 && b <= 126)
                {
                    *p++ = b; // Printable ASCII
                }
                else
                {
                    *p++ = '.'; // Non-printable
                }
            }
        }

        if (style == BOTH)
        {
            *p++ = '|';
        }

        *p = '\0'; // Null-terminate

        // Print the entire line
        output.println(lineBuffer);
    }

    free(buffer);
    free(lineBuffer);
    return true;
}

// Dump memory region to SD card file as binary
bool Model1Class::dumpMemoryToSD(uint16_t address, uint32_t length, const char *filename)
{
    if (!filename)
    {
        if (_logger)
            _logger->errF(F("Model1: dumpMemoryToSD() called with null filename"));
        return false;
    }

    if (length == 0)
    {
        if (_logger)
            _logger->errF(F("Model1: dumpMemoryToSD() called with zero length"));
        return false;
    }

    if (length > 0x10000UL)
    {
        if (_logger)
            _logger->errF(F("Model1: dumpMemoryToSD() called with length %lu; the address space holds 65536 bytes"), length);
        return false;
    }

    // Verification of access, before anything on the card is touched
    if (!_checkMutability())
        return false;

    // An existing file is replaced. The card is mounted again first: a remove
    // through a mount that is no longer good fails without a trace, and
    // FILE_WRITE would then append to the old image.
    if (!SDCard.remount())
    {
        if (_logger)
            _logger->errF(F("Model1: Failed to initialize SD card"));
        return false;
    }

    if (SD.exists(filename) && !SD.remove(filename))
    {
        if (_logger)
            _logger->errF(F("Model1: Failed to replace file %s"), filename);
        return false;
    }

    // Open file for writing (binary mode). The card has just answered, so this
    // goes straight to the SD library.
    File memoryFile = SD.open(filename, FILE_WRITE);
    if (!memoryFile)
    {
        if (_logger)
            _logger->errF(F("Model1: Failed to open file %s for writing"), filename);
        return false;
    }

    if (_logger)
        _logger->infoF(F("Model1: Dumping memory from address 0x%04X, length %lu bytes to %s"), address, length, filename);

    // Read and write memory in chunks to manage memory usage
    const uint16_t CHUNK_SIZE = 64; // Read in 64-byte chunks
    uint32_t bytesWritten = 0;

    for (uint32_t offset = 0;; offset += CHUNK_SIZE)
    {
        uint16_t chunkSize = chunkLength(offset, length, CHUNK_SIZE);
        if (chunkSize == 0)
            break;

        uint16_t currentAddress = (uint16_t)(address + offset);

        // Read chunk from memory
        uint8_t *chunk = readMemory(currentAddress, chunkSize);
        if (!chunk)
        {
            if (_logger)
                _logger->errF(F("Model1: Failed to read memory at address 0x%04X"), currentAddress);
            memoryFile.close();
            return false;
        }

        // Write chunk to file
        size_t written = memoryFile.write(chunk, chunkSize);
        if (written != chunkSize)
        {
            if (_logger)
                _logger->errF(F("Model1: Failed to write chunk to file (wrote %u of %u bytes)"), written, chunkSize);
            free(chunk);
            memoryFile.close();
            return false;
        }

        bytesWritten += written;
        free(chunk); // Free the allocated buffer

        // Optional progress logging for large dumps
        if (_logger && length > 1024 && (offset % 256 == 0))
        {
            _logger->infoF(F("Model1: Progress: %lu / %lu bytes written"), bytesWritten, length);
        }
    }

    memoryFile.close();

    if (_logger)
        _logger->infoF(F("Model1: Successfully dumped %lu bytes to %s"), bytesWritten, filename);

    return true;
}

// Dump memory to an SD card file named by an Arduino String object
bool Model1Class::dumpMemoryToSD(uint16_t address, uint32_t length, String filename)
{
    return dumpMemoryToSD(address, length, filename.c_str());
}

// Dump memory to an SD card file named by a FlashString
bool Model1Class::dumpMemoryToSDF(uint16_t address, uint32_t length, const __FlashStringHelper *filename)
{
    // The SD library takes the name from RAM. A name that cannot be copied is
    // refused like a null one.
    FlashBuffer name(filename);
    return dumpMemoryToSD(address, length, name.c_str());
}
