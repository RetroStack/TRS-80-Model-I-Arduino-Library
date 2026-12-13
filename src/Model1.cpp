/*
 * Model1.cpp - High-level interface to the TRS-80 Model 1 bus
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "Model1.h"
#include "utils.h"
// dumpMemoryToSD() is built only into a sketch that brings the SD library
// in, by including SDCard.h or another header that includes SD.h; without
// it the function is a stub that leaves a link error. The test comes before
// every include of SD.h: avr-gcc 7.3 skips an #include of a header that an
// earlier __has_include did not find (GCC bug 80753), and arduino-cli would
// then not add the library to the build. CONTRIBUTING.md has the rule.
#if __has_include(<SD.h>)
#include <SD.h>
#include "SDCard.h"
#endif
#include "Model1LowLevel.h"

// Refresh trigger
//
// Fastest possible with current code:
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

// Bits of _warningFlags. What activateTestSignal() warns of once after each begin():
constexpr uint8_t TEST_WARNING_UNREFRESHED = 0x01; // TEST* without memory refresh
constexpr uint8_t TEST_WARNING_UNPOWERED = 0x02;   // TEST* while the DETECT_5V line reads low
constexpr uint8_t TEST_WARNING_LINE_LOW = 0x40;    // TEST* while TEST* or WAIT* reads low on its pull-up
// Bits of _warningFlags still free: 0x80, 0x2000, 0x4000 and 0x8000

// What begin() has to warn of and no logger has heard yet:
constexpr uint16_t BEGIN_WARNING_INVALID_TIMER = 0x0004; // A refresh timer that is none
constexpr uint16_t BEGIN_WARNING_REFRESH_TIMER = 0x0008; // What follows from a refresh timer
constexpr uint16_t BEGIN_WARNING_TEST_LOW = 0x0100;      // TEST* read low on its pull-up
constexpr uint16_t BEGIN_WARNING_WAIT_LOW = 0x0200;      // WAIT* read low on its pull-up
constexpr uint16_t BEGIN_WARNING_INT_LOW = 0x0400;       // INT* read low on its pull-up
constexpr uint16_t BEGIN_ERROR_NO_ISR_TIMER1 = 0x0800;   // Timer 1 asked for, and the sketch has no interrupt function for it
constexpr uint16_t BEGIN_ERROR_NO_ISR_TIMER2 = 0x1000;   // Timer 2 asked for, and the sketch has no interrupt function for it
constexpr uint16_t BEGIN_WARNINGS = BEGIN_WARNING_INVALID_TIMER | BEGIN_WARNING_REFRESH_TIMER | BEGIN_WARNING_TEST_LOW | BEGIN_WARNING_WAIT_LOW | BEGIN_WARNING_INT_LOW | BEGIN_ERROR_NO_ISR_TIMER1 | BEGIN_ERROR_NO_ISR_TIMER2;

// How long the pull-up of a pin is given to lift a line that nobody holds low
// before begin() or activateTestSignal() reads it, in microseconds: ten times
// the time constant of the weakest pull-up of the Mega, 50 kOhm, on 100 pF of
// cable and inputs
constexpr uint8_t PULL_UP_SETTLE_US = 50;

// What a bus cycle cannot log:
constexpr uint8_t BUS_WARNING_ADDRESS_UNDRIVEN = 0x10; // The address bus was not writable and was left undriven
constexpr uint8_t BUS_WARNING_DATA_UNDRIVEN = 0x20;    // The data bus was not writable and was left undriven; never set, as deactivateTestSignal() explains
constexpr uint8_t BUS_WARNINGS = BUS_WARNING_ADDRESS_UNDRIVEN | BUS_WARNING_DATA_UNDRIVEN;

// Polls of INT_ACK* for the end of an acknowledge while triggerInterrupt()
// drives the data bus. They bound the time the bus is driven: in the compiled
// code D0-D7 are inputs again at most 23 processor cycles, 1.44 us, after the
// start of the poll that saw the acknowledge.
constexpr uint8_t INT_ACK_END_POLLS = 3;

// Bytes of one entry of the interrupt vector table of the ATmega2560: a jmp
constexpr uint8_t VECTOR_ENTRY_SIZE = 4;

// Define global instance
Model1Class Model1;

// Check if the sketch defines the interrupt function of the compare match A
// of a refresh timer, 1 or 2. The entry of that interrupt in the vector table
// is a jmp, whose second word is the word address it jumps to. Without a
// function of the sketch that is __bad_interrupt, which jumps to the start of
// the program. Its word address is put into the ldi instructions by the
// linker: the table and the routine are read as they are in flash, and the
// compiler can assume nothing about either.
static bool refreshInterruptDefined(int timer)
{
    const uint8_t vector = (timer == 1) ? TIMER1_COMPA_vect_num : TIMER2_COMPA_vect_num;
    const uint16_t target = pgm_read_word(vector * VECTOR_ENTRY_SIZE + 2);

    uint16_t badInterrupt;
    __asm__("ldi %A0, pm_lo8(__bad_interrupt)\n\t"
            "ldi %B0, pm_hi8(__bad_interrupt)"
            : "=d"(badInterrupt));

    return target != badInterrupt;
}

// Constructor
Model1Class::Model1Class() : _logger(nullptr),
                             _mutability(false),       // Defines the mutability of the bus systems and signals (e.g. activate TEST signal)
                             _nextMemoryRefreshRow(0), // Refresh starts at the first row
                             _activeRefresh(false),    // Memory refresh is off
                             _timer(-1),               // Set to default off
                             _warningFlags(0),
                             _begun(false)             // begin() has not run
{
}

// Every decision of this class on whether begin() has run, and on whether
// this board asserts TEST*, WAIT* or INT*, is taken through the functions
// below. They are always inlined, so that each decision compiles to the test
// it stands for. The public has...Signal() queries read the lines themselves.

// Check if begin() has run and end() has not since
__attribute__((always_inline)) inline bool Model1Class::_hasBegun() const
{
    return _begun;
}

// Check if this board asserts TEST*. Its pin is an output only then, driven
// low; released, it is an input on its pull-up. Another device that pulls the
// line low does not count.
__attribute__((always_inline)) inline bool Model1Class::_holdsTest() const
{
    return Model1LowLevel::configReadTEST() == OUTPUT;
}

// Check if this board asserts WAIT*, going by the direction of its pin
__attribute__((always_inline)) inline bool Model1Class::_holdsWait() const
{
    return Model1LowLevel::configReadWAIT() == OUTPUT;
}

// Check if this board asserts INT*, going by the direction of its pin
__attribute__((always_inline)) inline bool Model1Class::_holdsInt() const
{
    return Model1LowLevel::configReadINT() == OUTPUT;
}

// Initialize the Model1 interface with memory refresh timer
void Model1Class::begin(int refreshTimer)
{
    // Validate refresh timer parameter
    const bool invalidTimer = (refreshTimer != -1 && refreshTimer != 1 && refreshTimer != 2);
    if (invalidTimer)
    {
        refreshTimer = -1;
    }

    // Refresh starts with the first activateTestSignal(). Without the
    // interrupt function its first interrupt would restart the program with
    // the interrupt still on, and the sketch would hang with TEST* asserted.
    uint16_t noInterrupt = 0;
    if (refreshTimer != -1 && !refreshInterruptDefined(refreshTimer))
    {
        noInterrupt = (refreshTimer == 1) ? BEGIN_ERROR_NO_ISR_TIMER1 : BEGIN_ERROR_NO_ISR_TIMER2;
        refreshTimer = -1;
    }

    // Start from the released state. An earlier begin() may have left TEST*
    // asserted, the bus driven or a refresh timer selected. SYS_RES* and
    // INT_ACK* are inputs without pull-up from here on.
    end();

    _addressBus.begin();
    _dataBus.begin();

    const uint16_t heldLow = _findControlLinesHeldLow();
    _initExternalControlSignals();
    _begun = true;

    _deactivateBusControlSignals();
    _deactivateBusAccessSignals();

    // The idle levels go into the latches while the pins are inputs: RAS*,
    // CAS*, RD*, WR*, IN* and OUT* get their pull-ups, so that they rest high
    // and do not float while TEST* goes low and the Model 1 lets go of them
    _resetBusControlSignals();
    _resetBusAccessSignals();

    _timer = refreshTimer;

    // What there is to warn of. It is said at the end, to the logger there
    // is, or by setLogger() to one that is set only after begin().
    _warningFlags = (invalidTimer ? BEGIN_WARNING_INVALID_TIMER : 0) | ((refreshTimer != -1) ? BEGIN_WARNING_REFRESH_TIMER : 0) | noInterrupt | heldLow;

    // Without a timer, refresh stays off: end() above left it so
    if (refreshTimer == 1)
    {
        _setupMemoryRefreshTimer1();
    }
    else if (refreshTimer == 2)
    {
        _setupMemoryRefreshTimer2();
    }

    _logBeginWarnings();
}

// The format of the lines of _logDebugStep() and _warnUnchanged(), held in
// flash once
static const char STEP_FORMAT[] PROGMEM = "Model1: %S(): %S";

// The lines that read low on their pull-up, as the warnings of begin() and
// activateTestSignal() list them, and the empty text of a line not listed,
// held in flash once
static const char TEST_IN_LIST[] PROGMEM = " TEST*";
static const char WAIT_IN_LIST[] PROGMEM = " WAIT*";
static const char INT_IN_LIST[] PROGMEM = " INT*";
static const char NO_TEXT[] PROGMEM = "";

// Log a step of the interface at the debug level, as "Model1: <function>():
// <event>", both held in flash. Not inlined: its callers would each hold the
// arguments of the line.
__attribute__((noinline)) void Model1Class::_logDebugStep(const __FlashStringHelper *function, const __FlashStringHelper *event) const
{
    ILogger::logDebugF(_logger, (const __FlashStringHelper *)STEP_FORMAT, function, event);
}

// Warn of a USART that is started, given by its number and the TXEN and RXEN
// bits of its UCSRnB, whose TX and RX pins carry two lines of the Model I.
// Its transmitter drives the TX pin and its receiver holds the RX pin an
// input, whatever the library made them. Always inlined: only the callers
// in _logBeginWarnings(), behind ILogger::isSet(), may hold it, so that a
// sketch without a logger keeps none of it.
__attribute__((always_inline)) static inline void warnStartedSerial(ILogger *logger, uint8_t port, uint8_t enabled, uint8_t txPin, uint8_t rxPin, const char *txLine, const char *rxLine)
{
    if (enabled)
    {
        logger->warnF(F("Model1: begin(): Serial%u is started, and its pins %u and %u carry %S and %S; call Serial%u.end()"), port, txPin, rxPin, txLine, rxLine, port);
    }
}

// Log the warnings of begin() that no logger has heard yet
void Model1Class::_logBeginWarnings()
{
    if (!ILogger::isSet(_logger))
        return;

    if (_warningFlags & BEGIN_WARNING_INVALID_TIMER)
    {
        _logger->warnF(F("Model1: begin(): the refresh timer has to be -1 (disabled), 1 or 2; memory refresh is disabled"));
    }

    // A refresh timer whose interrupt has no function was not selected
    if (_warningFlags & (BEGIN_ERROR_NO_ISR_TIMER1 | BEGIN_ERROR_NO_ISR_TIMER2))
    {
        const int timer = (_warningFlags & BEGIN_ERROR_NO_ISR_TIMER1) ? 1 : 2;
        _logger->errF(F("Model1: begin(): timer %d has no ISR(TIMER%d_COMPA_vect); define one that calls Model1.nextUpdate(); memory refresh is disabled"), timer, timer);
    }

    // The timer is not free for PWM while it runs memory refresh, and an
    // interrupt function that does not call nextUpdate() refreshes nothing
    if (_warningFlags & BEGIN_WARNING_REFRESH_TIMER)
    {
        _logger->warnF(F("Model1: begin(): timer %d runs memory refresh; its ISR(TIMER%d_COMPA_vect) has to call Model1.nextUpdate(), and the M1Shield LED switches %S on and off without PWM"),
                       _timer, _timer, (_timer == 1) ? PSTR("green and red") : PSTR("blue"));
    }

    // TEST*, WAIT* and INT* that read low, named in one line
    if (_warningFlags & (BEGIN_WARNING_TEST_LOW | BEGIN_WARNING_WAIT_LOW | BEGIN_WARNING_INT_LOW))
    {
        _logger->warnF(F("Model1: begin(): read low on the pull-up:%S%S%S; held low by another device, or the Model I is off"),
                       (_warningFlags & BEGIN_WARNING_TEST_LOW) ? TEST_IN_LIST : NO_TEXT,
                       (_warningFlags & BEGIN_WARNING_WAIT_LOW) ? WAIT_IN_LIST : NO_TEXT,
                       (_warningFlags & BEGIN_WARNING_INT_LOW) ? INT_IN_LIST : NO_TEXT);
    }

    // Serial1 to 3 that are started, read as they are now: kept by no bit, so
    // that a sketch without a logger does not read them
    if (_hasBegun())
    {
        warnStartedSerial(_logger, 1, UCSR1B & (_BV(TXEN1) | _BV(RXEN1)), PIN_IN_NUMBER, PIN_RD_NUMBER, PSTR("IN*"), PSTR("RD*"));
        warnStartedSerial(_logger, 2, UCSR2B & (_BV(TXEN2) | _BV(RXEN2)), PIN_MUX_NUMBER, PIN_DETECT_5V_NUMBER, PSTR("MUX"), PSTR("DETECT_5V"));
        warnStartedSerial(_logger, 3, UCSR3B & (_BV(TXEN3) | _BV(RXEN3)), PIN_OUT_NUMBER, PIN_WR_NUMBER, PSTR("OUT*"), PSTR("WR*"));
    }

    _warningFlags &= (uint16_t)~BEGIN_WARNINGS;
}

// Shutdown the Model1 interface
void Model1Class::end()
{
    // Refresh stops and the bus becomes immutable before the bus pins are
    // released, so that neither the refresh interrupt nor a bus cycle drives
    // pins that are inputs. deactivateTestSignal() keeps that order. Before
    // begin() this board holds no TEST*, whatever the line reads, and that
    // call would be refused.
    const bool begun = _hasBegun();
    if (begun && _holdsTest())
    {
        deactivateTestSignal();
    }
    else
    {
        deactivateMemoryRefresh();
        _mutability = false;
        _deactivateBusAccessSignals();
        _deactivateBusControlSignals();
    }

    // The strobes are inputs by now, and the buses become inputs below; all
    // of their latches go low, which leaves no pull-up on, as before begin()
    _clearBusSignalLatches();
    _addressBus.end();
    _dataBus.end();

    // WAIT* and INT* may still be asserted. SYS_RES* and INT_ACK* become
    // inputs without pull-up as well, whatever Model1LowLevel made them.
    _releaseExternalControlSignals();
    _initSystemControlSignals();
    _begun = false;

    // The refresh interrupt is masked by now; the timer goes back as well
    _releaseMemoryRefreshTimer();

    // The warnings of begin() do not hold for an interface that is shut down
    _warningFlags &= (uint16_t)~BEGIN_WARNINGS;

    // Said after every line is released; the end() that begin() starts with
    // has nothing to report
    if (begun)
    {
        _logDebugStep(F("end"), F("every line released"));
    }
}

// Set the logger for debugging output
void Model1Class::setLogger(ILogger &logger)
{
    _logger = &logger;
    _addressBus.setLogger(logger);
    _dataBus.setLogger(logger);

    // What begin() had to warn of when there was no logger
    _logBeginWarnings();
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

// The name of this class in its refusals, held in flash once
static const char MODEL1_NAME[] PROGMEM = "Model1";

// Check that begin() has run and end() has not since, logging an error when
// that is not so. Until begin() this board has not taken INT*, TEST* and WAIT*
// over, and the bus pins have no idle levels.
bool Model1Class::_checkBegun(const __FlashStringHelper *function) const
{
    bool begun = _hasBegun();
    if (!begun)
    {
        _logNotBegun(function);
    }
    return begun;
}

// Log that a function was refused because begin() has not run. Not inlined:
// its callers would each hold the arguments of the line.
__attribute__((noinline)) void Model1Class::_logNotBegun(const __FlashStringHelper *function) const
{
    _logRefusal(_logger, (const __FlashStringHelper *)MODEL1_NAME, function, F("not initialized; call begin() first"));
}

// Check mutability, logging an error when the bus is not mutable
bool Model1Class::_checkMutability(const __FlashStringHelper *function) const
{
    bool mutability = isMutable();
    if (!mutability)
    {
        _logBusRefusal(_logger, (const __FlashStringHelper *)MODEL1_NAME, function);
    }
    return mutability;
}

// Log that a function was refused because the bus is not mutable. Every class
// that reaches the bus through this one logs the line from here, so that its
// text is held once.
void Model1Class::_logBusRefusal(ILogger *logger, const __FlashStringHelper *className, const __FlashStringHelper *function)
{
    _logRefusal(logger, className, function, F("bus is not mutable; call Model1.activateTestSignal() first"));
}

// Log that a function was refused, as "<Class>: <function>(): <reason>". The
// reason ends in what to call first. Every refusal of this kind is logged
// from here, so that the call that formats the line is held once.
__attribute__((noinline)) void Model1Class::_logRefusal(ILogger *logger, const __FlashStringHelper *className, const __FlashStringHelper *function, const __FlashStringHelper *reason)
{
    ILogger::logErrF(logger, F("%S: %S(): %S"), className, function, reason);
}

// Log that a String argument of a function has no text, as a String that
// found no memory has, in the words of the screens. It is a line about a
// failed allocation, logged only while the stack has room for it. Its callers
// test ILogger::isSet() in front of the call, so that a sketch without a
// logger keeps none of it.
__attribute__((noinline)) void Model1Class::_logNoStringText(ILogger *logger, const __FlashStringHelper *className, const __FlashStringHelper *function)
{
    if (ILogger::isSet(logger) && canLogAllocFailure(logger))
    {
        ILogger::logErrF(logger, F("%S: %S(): a String argument has no text, as when it found no memory"), className, function);
    }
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
bool Model1Class::activateMemoryRefresh()
{
    // The refresh interrupt writes the address bus and pulses RAS*. While
    // the bus is not taken those pins are inputs: it would refresh nothing
    // and take most of the processor time. The flag is asked directly: a
    // call of _checkMutability() from here makes avr-gcc stop expanding that
    // check into the read and write cycles of some sketches, which then take
    // one instruction more.
    if (!isMutable())
    {
        _logBusRefusal(_logger, (const __FlashStringHelper *)MODEL1_NAME, F("activateMemoryRefresh"));
        return false;
    }

    // The timer is set up again from zero: an analogWrite() on one of its
    // pins since begin() leaves it with another mode or period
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
        ILogger::logErrF(_logger, F("Model1: activateMemoryRefresh(): no refresh timer was selected in begin(); memory refresh stays off"));
        return false;
    }
    return true;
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
    // This function expects mutability as well as that the refresh is activated
    uint8_t currentRefreshRow = _nextMemoryRefreshRow;

    // Prepare next address; quicker way to manage overflow
    _nextMemoryRefreshRow = (_nextMemoryRefreshRow + 1) & 0x7F;

    // Set address
    _addressBus.writeRefreshAddress(currentRefreshRow);

    // Timing of various signals
    Model1LowLevel::writeRAS(LOW); // 125ns
    asmNoop();                     // 125ns
    asmNoop();                     // 125ns
    asmNoop();                     // 125ns

    // Reset, leaving address as-is
    Model1LowLevel::writeRAS(HIGH); // 125ns; RAS* was low for 8 CPU cycles, 500ns
}

// ----------------------------------------
// ---------- Memory
// ----------------------------------------

// Nothing logs in a bus cycle, between noInterrupts() and the restore of
// SREG: a log line takes milliseconds, and the refresh interrupt, which is due
// every few microseconds, would wait for it. A bus that is not writable in a
// cycle is left undriven and, if there is a logger to tell, noted in
// _warningFlags; deactivateTestSignal() reports it.

// Note that a bus cycle found a bus not writable. The bus is given by its bit
// of _warningFlags.
__attribute__((noinline)) void Model1Class::_noteUndrivenBus(uint8_t bus)
{
    _warningFlags |= bus;
}

// Put the address of a memory or I/O cycle on the address bus; an I/O port
// is the low byte
//
// Always inlined, as is _driveData(): both run in a bus cycle, with
// interrupts off, before its first strobe. Left to its own choice the
// compiler calls them in some sketches and not in others, and a call puts
// 8 or 9 processor cycles more before that strobe.
__attribute__((always_inline)) inline void Model1Class::_driveAddress(uint16_t address)
{
    if (!_addressBus.tryWrite(address) && ILogger::isSet(_logger))
    {
        _noteUndrivenBus(BUS_WARNING_ADDRESS_UNDRIVEN);
    }
}

// Put the data of a write cycle on the data bus
__attribute__((always_inline)) inline void Model1Class::_driveData(uint8_t data)
{
    if (!_dataBus.tryWrite(data) && ILogger::isSet(_logger))
    {
        _noteUndrivenBus(BUS_WARNING_DATA_UNDRIVEN);
    }
}

// The names of the forms of readMemory() and writeMemory() in their log
// lines, held in flash once
static const char READ_MEMORY[] PROGMEM = "readMemory";
static const char WRITE_MEMORY[] PROGMEM = "writeMemory";

// Read memory with single byte
uint8_t Model1Class::readMemory(uint16_t address)
{
    // Verification of access
    if (!_checkMutability((const __FlashStringHelper *)READ_MEMORY))
        return 0;

    uint8_t oldSREG = SREG;
    noInterrupts();

    // Set address
    _driveAddress(address);

    // Timing of various signals
    Model1LowLevel::writeRAS(LOW);
    Model1LowLevel::writeRD(LOW);
    Model1LowLevel::writeMUX(HIGH);
    Model1LowLevel::writeCAS(LOW);
    asmWait(3); // 1.75 us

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
    if (!_checkMutability((const __FlashStringHelper *)WRITE_MEMORY))
        return false;

    uint8_t oldSREG = SREG;
    noInterrupts();

    // Configure bus
    _dataBus.setAsWritable();

    // Set address and then data
    _driveAddress(address);
    _driveData(data);

    // Timing of various signals
    Model1LowLevel::writeRAS(LOW);
    asmNoop();
    asmNoop();
    asmNoop();
    Model1LowLevel::writeWR(LOW);
    Model1LowLevel::writeMUX(HIGH);
    Model1LowLevel::writeCAS(LOW);
    asmWait(1); // 1.25 us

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
    const __FlashStringHelper *function = (const __FlashStringHelper *)READ_MEMORY;

    if (length == 0)
    {
        _warnZeroLength(function);
        return nullptr;
    }

    // Verification of access, once for the whole block
    if (!_checkMutability(function))
        return nullptr;

    uint8_t *buffer = (uint8_t *)malloc(length * sizeof(uint8_t));
    if (!buffer)
    {
        if (ILogger::isSet(_logger) && canLogAllocFailure(_logger))
        {
            ILogger::logErrF(_logger, F("Model1: readMemory(): cannot allocate %u bytes"), length);
        }
        return nullptr;
    }

    for (uint16_t i = 0; i < length; i++)
    {
        buffer[i] = readMemory(address + i);
    }

    return buffer;
}

// Read memory block into a buffer of the caller
bool Model1Class::readMemory(uint16_t address, uint8_t *buffer, uint16_t length)
{
    const __FlashStringHelper *function = (const __FlashStringHelper *)READ_MEMORY;

    if (!buffer)
    {
        ILogger::logErrF(_logger, F("Model1: readMemory(): buffer is null"));
        return false;
    }
    if (length == 0)
    {
        _warnZeroLength(function);
        return true; // Nothing to do; the requested state already holds
    }

    // Verification of access, once for the whole block
    if (!_checkMutability(function))
        return false;

    for (uint16_t i = 0; i < length; i++)
    {
        buffer[i] = readMemory(address + i);
    }

    return true;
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
        ILogger::logErrF(_logger, F("Model1: writeMemory(): data is null"));
        return false;
    }
    if (length == 0)
    {
        _warnZeroLength((const __FlashStringHelper *)WRITE_MEMORY);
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
    const __FlashStringHelper *function = F("copyMemory");

    if (length == 0)
    {
        _warnZeroLength(function);
        return true; // Nothing to do; the requested state already holds
    }
    if (destinationAddress == sourceAddress)
    {
        ILogger::logWarnF(_logger, F("Model1: copyMemory(): source and destination are both 0x%04X; nothing copied"), sourceAddress);
        return true; // Nothing to do; the requested state already holds
    }

    // A destination inside the source range is filled from the last byte
    // down, so that no byte is overwritten before it has been read
    const CopyDirection direction = copyDirection(sourceAddress, destinationAddress, length);
    if (direction == CopyDirection::COPY_REFUSED)
    {
        // More than half the address space, wrapping onto itself at both
        // ends: neither direction keeps the source intact
        ILogger::logErrF(_logger, F("Model1: copyMemory(): %u bytes from 0x%04X to 0x%04X overlap at both ends; nothing copied"), length, sourceAddress, destinationAddress);
        return false;
    }

    // Verification of access, once for the whole block
    if (!_checkMutability(function))
        return false;

    const bool backward = (direction == CopyDirection::COPY_BACKWARD);
    for (uint16_t i = 0; i < length; i++)
    {
        uint16_t offset = backward ? (uint16_t)(length - 1 - i) : i;
        if (!writeMemory((uint16_t)(destinationAddress + offset), readMemory((uint16_t)(sourceAddress + offset))))
            return false;
    }
    return true;
}

// The name of both forms of fillMemory() in their warnings, held in flash once
static const char FILL_MEMORY[] PROGMEM = "fillMemory";

// Fill memory with a single value
bool Model1Class::fillMemory(uint8_t fillData, uint16_t address, uint16_t length)
{
    if (length == 0)
    {
        _warnZeroLength((const __FlashStringHelper *)FILL_MEMORY);
        return true; // Nothing to do; the requested state already holds
    }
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
        ILogger::logErrF(_logger, F("Model1: fillMemory(): fillData is null"));
        return false;
    }
    if (length == 0)
    {
        _warnZeroLength((const __FlashStringHelper *)FILL_MEMORY);
        return true; // Nothing to do; the requested state already holds
    }
    if (lengthInBytes == 0)
    {
        ILogger::logWarnF(_logger, F("Model1: fillMemory(): lengthInBytes is 0; nothing to do"));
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
    if (!_checkMutability(F("readIO")))
        return 0;

    uint8_t oldSREG = SREG;
    noInterrupts();

    // Set address
    _driveAddress(address);

    // Timing of various signals
    Model1LowLevel::writeIN(LOW);
    Model1LowLevel::writeMUX(HIGH);
    Model1LowLevel::writeCAS(LOW);
    asmWait(1); // 1.25 us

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
    if (!_checkMutability(F("writeIO")))
        return false;

    uint8_t oldSREG = SREG;
    noInterrupts();

    // Configure bus
    _dataBus.setAsWritable();

    // Set address and then data
    _driveAddress(address);
    _driveData(data);

    // Timing of various signals
    Model1LowLevel::writeOUT(LOW);
    Model1LowLevel::writeMUX(HIGH);
    Model1LowLevel::writeCAS(LOW);
    asmWait(1); // 1.25 us

    // Reset, leaving address as-is, removing data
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

// Make the system control signals inputs without pull-up: the Model I drives
// both lines, and this board never does
void Model1Class::_initSystemControlSignals()
{
    // Inputs first: a latch written low on an output would drive the line low
    Model1LowLevel::configWriteSYS_RES(INPUT);
    Model1LowLevel::configWriteINT_ACK(INPUT);

    // The latches go low, which switches the pull-ups off
    Model1LowLevel::writeSYS_RES(LOW);
    Model1LowLevel::writeINT_ACK(LOW);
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

// Clear the latches of the bus control and access signals, which switches
// their pull-ups off. Only for pins that are inputs: on an output, low
// asserts the strobe.
void Model1Class::_clearBusSignalLatches()
{
    Model1LowLevel::writeRAS(LOW);
    Model1LowLevel::writeMUX(LOW);
    Model1LowLevel::writeCAS(LOW);
    Model1LowLevel::writeRD(LOW);
    Model1LowLevel::writeWR(LOW);
    Model1LowLevel::writeIN(LOW);
    Model1LowLevel::writeOUT(LOW);
}

// ----------------------------------------
// ---------- External Control Signals
// ----------------------------------------

// Find the external control signals that another device holds low. Their
// latches go high while the pins are still inputs, which switches the
// pull-ups on; a line that still reads low once they have had the time to
// lift it is held low by someone else. Returns the BEGIN_WARNING bits of
// those lines.
uint16_t Model1Class::_findControlLinesHeldLow()
{
    Model1LowLevel::writeINT(HIGH);
    Model1LowLevel::writeTEST(HIGH);
    Model1LowLevel::writeWAIT(HIGH);

    delayMicroseconds(PULL_UP_SETTLE_US);

    uint16_t heldLow = 0;
    if (Model1LowLevel::readTEST() == LOW)
        heldLow |= BEGIN_WARNING_TEST_LOW;
    if (Model1LowLevel::readWAIT() == LOW)
        heldLow |= BEGIN_WARNING_WAIT_LOW;
    if (Model1LowLevel::readINT() == LOW)
        heldLow |= BEGIN_WARNING_INT_LOW;
    return heldLow;
}

// Initialize external control signals to their released state: inputs with
// the pull-up on, which hold a line high that nobody pulls low. This board
// never drives them high, so another device may pull the same line low.
void Model1Class::_initExternalControlSignals()
{
    Model1LowLevel::configWriteINT(INPUT);
    Model1LowLevel::configWriteTEST(INPUT);
    Model1LowLevel::configWriteWAIT(INPUT);

    Model1LowLevel::writeINT(HIGH);
    Model1LowLevel::writeTEST(HIGH);
    Model1LowLevel::writeWAIT(HIGH);
}

// Release external control signals and leave their pins plain inputs, as
// before begin()
void Model1Class::_releaseExternalControlSignals()
{
    // Inputs first: a signal that is still asserted has its latch low, and a
    // latch written high on an output would drive the line high
    Model1LowLevel::configWriteINT(INPUT);
    Model1LowLevel::configWriteTEST(INPUT);
    Model1LowLevel::configWriteWAIT(INPUT);

    // The latches go low, which switches the pull-ups off
    Model1LowLevel::writeINT(LOW);
    Model1LowLevel::writeTEST(LOW);
    Model1LowLevel::writeWAIT(LOW);
}

// Warn that a signal is already in the state it was asked to take, as
// "Model1: <function>(): <state>", both held in flash
void Model1Class::_warnUnchanged(const __FlashStringHelper *function, const __FlashStringHelper *state) const
{
    ILogger::logWarnF(_logger, (const __FlashStringHelper *)STEP_FORMAT, function, state);
}

// Warn that a function was given a length of 0 and has nothing to do
void Model1Class::_warnZeroLength(const __FlashStringHelper *function) const
{
    ILogger::logWarnF(_logger, F("Model1: %S(): length is 0; nothing to do"), function);
}

// ----------------------------------------
// ---------- Interrupt Request Signal
// ----------------------------------------

// Set the INT* signal. Asserted is the latch low, written on every assert,
// then the pin an output; released is the pin an input, then the latch high,
// which switches the pull-up on. The line is never driven high. Always
// inlined: triggerInterrupt() releases INT* in a stretch with interrupts off
// that is timed in processor cycles.
__attribute__((always_inline)) inline void Model1Class::_setInterruptRequestSignal(bool value)
{
    if (value)
    {
        Model1LowLevel::writeINT(LOW);
        Model1LowLevel::configWriteINT(OUTPUT);
    }
    else
    {
        Model1LowLevel::configWriteINT(INPUT);
        Model1LowLevel::writeINT(HIGH);
    }
}

// Trigger an interrupt
bool Model1Class::triggerInterrupt(uint8_t interrupt, uint16_t timeoutPolls)
{
    if (!_checkBegun(F("triggerInterrupt")))
        return false;

    // TEST* holds the CPU off the bus, where it acknowledges nothing
    if (Model1LowLevel::readTEST() == LOW)
    {
        ILogger::logErrF(_logger, F("Model1: triggerInterrupt(): TEST* is active and the CPU cannot acknowledge; INT* not asserted"));
        return false;
    }

    activateInterruptRequestSignal();

    // Each poll reads INT_ACK* with interrupts off, and the poll that sees the
    // acknowledge leaves them off until the data bus is released: no
    // interrupt handler may run between that poll and the drive, and nothing
    // from there to the release may log. Between two polls they are on.
    // INT_ACK* is read through pinRead(), which is expanded in place, where
    // Model1LowLevel::readINT_ACK() can become a call.
    uint8_t oldSREG = 0; // Set by the poll that sees the acknowledge; a timeout returns before it is used
    uint16_t polls = 0;
    for (; polls < timeoutPolls; polls++)
    {
        oldSREG = SREG;
        noInterrupts();
        if (pinRead(INT_ACK) == LOW)
            break;
        SREG = oldSREG;
    }

    if (polls == timeoutPolls)
    {
        deactivateInterruptRequestSignal();

        // A CPU that this board holds in a wait state does not end its
        // instruction and so never acknowledges. The pin is asked only when
        // there is a logger to tell.
        if (ILogger::isSet(_logger))
        {
            _logger->errF(F("Model1: triggerInterrupt(): no INT_ACK* within %u polls%S"), timeoutPolls,
                          _holdsWait() ? PSTR("; WAIT* is active and holds the CPU") : NO_TEXT);
        }
        return false; // CPU did not respond within timeout
    }

    // The byte goes into the port before the pins become outputs. INT* is
    // released by its direction alone, the one write that stops asserting
    // it; the rest of the release, its pull-up, waits until the data bus is
    // free. The CPU ignores INT* until its program enables interrupts again.
    Model1LowLevel::writeDataBus(interrupt);
    Model1LowLevel::configWriteDataBus(0xFF);
    Model1LowLevel::configWriteINT(INPUT);

    // The CPU reads the byte at the end of its acknowledge and writes to the
    // stack soon after: the bus is driven until INT_ACK* is high again, for
    // INT_ACK_END_POLLS polls at the most
    for (uint8_t poll = 0; poll < INT_ACK_END_POLLS && pinRead(INT_ACK) == LOW; poll++)
    {
    }

    // Inputs first, then the latches, which switches the pull-ups off
    Model1LowLevel::configWriteDataBus(0x00);
    Model1LowLevel::writeDataBus(0x00);

    // INT* released as _setInterruptRequestSignal() leaves it
    Model1LowLevel::writeINT(HIGH);

    SREG = oldSREG;
    return true;
}

// Check if INT* signal is active
bool Model1Class::hasActiveInterruptRequestSignal() const
{
    return Model1LowLevel::readINT() == LOW;
}

// Activate the INT* signal
bool Model1Class::activateInterruptRequestSignal()
{
    const __FlashStringHelper *function = F("activateInterruptRequestSignal");

    if (!_checkBegun(function))
        return false;

    if (_holdsInt())
    {
        _warnUnchanged(function, F("INT* is already active"));
        return true;
    }

    _setInterruptRequestSignal(true);
    return true;
}

// Deactivate the INT* signal
void Model1Class::deactivateInterruptRequestSignal()
{
    if (!_holdsInt())
    {
        _warnUnchanged(F("deactivateInterruptRequestSignal"), F("INT* is already inactive"));
        return;
    }

    _setInterruptRequestSignal(false);
}

// ----------------------------------------
// ---------- Test Signal
// ----------------------------------------

// Set the TEST* signal, as _setInterruptRequestSignal() sets INT*: asserted
// is the latch low, then an output; released is an input, then the pull-up
void Model1Class::_setTestSignal(bool value)
{
    if (value)
    {
        Model1LowLevel::writeTEST(LOW);
        Model1LowLevel::configWriteTEST(OUTPUT);
    }
    else
    {
        Model1LowLevel::configWriteTEST(INPUT);
        Model1LowLevel::writeTEST(HIGH);
    }
}

// Check if TEST signal is active
bool Model1Class::hasActiveTestSignal() const
{
    return Model1LowLevel::readTEST() == LOW;
}

// The end of the warnings of activateTestSignal() that do not refuse the bus,
// held in flash once
static const char ACTIVATED_ANYWAY[] PROGMEM = "; TEST* is activated anyway";

// Activate TEST signal and take the bus
bool Model1Class::activateTestSignal()
{
    const __FlashStringHelper *function = F("activateTestSignal");

    // begin() gives the bus pins their idle levels and TEST* its pull-up
    if (!_checkBegun(function))
        return false;

    // The bus is taken if an earlier call took it. TEST* asserted through
    // Model1LowLevel alone does not take it, and deactivateTestSignal()
    // releases it.
    if (_holdsTest())
    {
        if (!isMutable())
        {
            _logRefusal(_logger, (const __FlashStringHelper *)MODEL1_NAME, function, F("TEST* was asserted through Model1LowLevel and the bus is not taken; call deactivateTestSignal() first"));
            return false;
        }
        _warnUnchanged(function, F("TEST* is already active"));
        return true;
    }

    // A CPU that is held in a wait state does not end its machine cycle and
    // so never grants the bus. A Model 1 that lets go of its bus on that
    // grant, as one with the TEST modification does, would go on driving
    // every line this is about to drive.
    if (_holdsWait())
    {
        _logRefusal(_logger, (const __FlashStringHelper *)MODEL1_NAME, function, F("WAIT* is active and the CPU cannot give up the bus; call deactivateWaitSignal() first"));
        return false;
    }

    // A TEST* or WAIT* that reads low on its pull-up is held low by another
    // device, or the Model I is off; a CPU held in a wait state does not give
    // up the bus. The bus is taken all the same. A line that reads low is read
    // again once its pull-up has had the time to lift it, so that a short wait
    // state does not count. Read only when there is a logger that takes the
    // warning, so that a muted or filtering logger does not use it up, and
    // through pinRead(), which is expanded in place: more calls of
    // Model1LowLevel::readTEST() would make it a function, also in the
    // read-back of the take.
    if (ILogger::accepts(_logger, ILogger::LOGGER_LEVEL_WARN) && !(_warningFlags & TEST_WARNING_LINE_LOW))
    {
        bool testLow = pinRead(TEST) == LOW;
        bool waitLow = pinRead(WAIT) == LOW;
        if (testLow || waitLow)
        {
            delayMicroseconds(PULL_UP_SETTLE_US);
            testLow = testLow && pinRead(TEST) == LOW;
            waitLow = waitLow && pinRead(WAIT) == LOW;
        }
        if (testLow || waitLow)
        {
            _warningFlags |= TEST_WARNING_LINE_LOW;
            _logger->warnF(F("Model1: %S(): read low on the pull-up:%S%S; held low by another device, or the Model I is off%S"), function,
                           testLow ? TEST_IN_LIST : NO_TEXT, waitLow ? WAIT_IN_LIST : NO_TEXT, ACTIVATED_ANYWAY);
        }
    }

    // Said before the bus is taken, so that the line does not add to the time
    // without refresh
    if (_timer == -1 && ILogger::accepts(_logger, ILogger::LOGGER_LEVEL_WARN) && !(_warningFlags & TEST_WARNING_UNREFRESHED))
    {
        _warningFlags |= TEST_WARNING_UNREFRESHED;
        _logger->warnF(F("Model1: %S(): no memory refresh, so dynamic RAM loses its contents while TEST* is held; begin(1) or begin(2) selects a refresh timer"), function);
    }

    // A low DETECT_5V line does not refuse the bus: the pin is not wired to
    // edge pin 39 on every setup, and not every Model 1 supplies +5V there
    if (ILogger::accepts(_logger, ILogger::LOGGER_LEVEL_WARN) && !(_warningFlags & TEST_WARNING_UNPOWERED) && !isPowered())
    {
        _warningFlags |= TEST_WARNING_UNPOWERED;
        _logger->warnF(F("Model1: %S(): DETECT_5V (pin 17) reads low, so the Model I appears to be off, unless pin 17 is not wired to edge pin 39 or this Model I has no +5V there%S"), function, ACTIVATED_ANYWAY);
    }

    // A CPU in reset runs no machine cycle and so never grants the bus, as
    // one held in a wait state does not: a Model 1 with the TEST
    // modification keeps its buffers on until the reset ends. A DETECT_5V
    // line that reads high says the Model 1 is on, so a low SYS_RES* is then
    // a reset and not a machine that is off. Read after the warnings, which
    // can take a while on Serial, so that the reading is the newest one when
    // TEST* goes low, and through pinRead(), which is expanded in place.
    if (isPowered() && pinRead(SYS_RES) == LOW)
    {
        _logRefusal(_logger, (const __FlashStringHelper *)MODEL1_NAME, function, F("SYS_RES* is active and the CPU is in reset; call it again once the Model I runs"));
        return false;
    }

    // Said before TEST* goes low, as the warnings above, so that the line
    // holds neither the Model 1 nor the refresh up
    _logDebugStep(function, F("taking the bus"));

    // Activate the TEST* signal
    _setTestSignal(true);

    // Wait to avoid contention
    asmWait(16); // 5 us; the longest machine cycle of the Z80, 6 T states, and the clock after it take about 4 us at 1.77 MHz; the rest is margin

    // A line that does not read low now is driven high by another device,
    // and the Model 1 has not let go of the bus: no bus pin becomes an output
    if (Model1LowLevel::readTEST() != LOW)
    {
        _setTestSignal(false);
        ILogger::logErrF(_logger, F("Model1: activateTestSignal(): TEST* does not read low after 5 us, so another device drives it high; TEST* released, bus not taken"));
        return false;
    }

    // Set the signals as active from external system. The pins of the data
    // bus become inputs whatever the flag of the bus says: their direction
    // may have been written through Model1LowLevel. Their latches are cleared
    // after the direction, so that no pull-up lifts the reads that follow.
    _addressBus.setAsWritable();
    Model1LowLevel::configWriteDataBus(0x00);
    Model1LowLevel::writeDataBus(0x00);
    _dataBus.setAsReadable();
    _activateBusControlSignals();
    _activateBusAccessSignals();

    // Mark bus as mutable, enabling write requests from this code
    _mutability = true;

    // Activate background services
    if (_timer != -1)
    {
        activateMemoryRefresh();
    }
    return true;
}

// Deactivate TEST signal
void Model1Class::deactivateTestSignal()
{
    // Asked before the release and told after it: the bus pins are released
    // whatever the answers are, and nothing logs before they are
    const __FlashStringHelper *function = F("deactivateTestSignal");
    const bool begun = _hasBegun();
    const bool held = _holdsTest();

    // Deactivate background services
    if (_timer != -1)
    {
        deactivateMemoryRefresh();
    }

    // Set bus as immutable, blocking write requests from this code
    _mutability = false;

    // Set the signals as inactive from external system. The pins of both
    // buses become inputs whatever the flags of the buses say: a direction
    // may have been written through Model1LowLevel. Their latches go low
    // after the direction, which leaves no pull-up on, as in end(). The
    // flags follow.
    _deactivateBusAccessSignals();
    _deactivateBusControlSignals();
    Model1LowLevel::configWriteDataBus(0x00);
    Model1LowLevel::configWriteAddressBus(0x0000);
    Model1LowLevel::writeDataBus(0x00);
    Model1LowLevel::writeAddressBus(0x0000);
    _dataBus.setAsReadable();
    _addressBus.setAsReadable();

    // Refused only now, with every bus pin released
    if (!begun)
    {
        _logNotBegun(function);
        return;
    }

    if (!held)
    {
        _warnUnchanged(function, F("TEST* is already inactive"));
        return;
    }

    // Deactivate TEST* signal
    _setTestSignal(false);

    // Wait to avoid contention
    asmWait(16); // 5 us; the longest machine cycle of the Z80, 6 T states, and the clock after it take about 4 us at 1.77 MHz; the rest is margin

    // What the bus cycles since activateTestSignal() could not log. Only the
    // address bus can be found not writable: a cycle makes the data bus
    // writable, with interrupts off, right before it drives it, so
    // BUS_WARNING_DATA_UNDRIVEN is never set. Its test in _driveData() stays,
    // as taking it out moves the strobes of a write cycle.
    if (_warningFlags & BUS_WARNING_ADDRESS_UNDRIVEN)
    {
        ILogger::logErrF(_logger, F("Model1: deactivateTestSignal(): address bus not writable in a bus cycle and left undriven; what was read or written since activateTestSignal() is not valid"));
        _warningFlags &= (uint16_t)~BUS_WARNINGS;
    }

    _logDebugStep(function, F("bus released"));
}

// ----------------------------------------
// ---------- Wait Signal
// ----------------------------------------

// Set the WAIT* signal, as _setInterruptRequestSignal() sets INT*: asserted
// is the latch low, then an output; released is an input, then the pull-up
void Model1Class::_setWaitSignal(bool value)
{
    if (value)
    {
        Model1LowLevel::writeWAIT(LOW);
        Model1LowLevel::configWriteWAIT(OUTPUT);
    }
    else
    {
        Model1LowLevel::configWriteWAIT(INPUT);
        Model1LowLevel::writeWAIT(HIGH);
    }
}

// Check if WAIT signal is active
bool Model1Class::hasActiveWaitSignal() const
{
    return Model1LowLevel::readWAIT() == LOW;
}

// Activate WAIT signal
bool Model1Class::activateWaitSignal()
{
    const __FlashStringHelper *function = F("activateWaitSignal");

    if (!_checkBegun(function))
        return false;

    if (_holdsWait())
    {
        _warnUnchanged(function, F("WAIT* is already active"));
        return true;
    }

    _setWaitSignal(true);
    return true;
}

// Deactivate WAIT signal
void Model1Class::deactivateWaitSignal()
{
    if (!_holdsWait())
    {
        _warnUnchanged(F("deactivateWaitSignal"), F("WAIT* is already inactive"));
        return;
    }

    _setWaitSignal(false);
}

// ----------------------------------------
// ---------- State
// ----------------------------------------

// Get current state as a string
char *Model1Class::getState() const
{
    char *addrStatus = _addressBus.getState();
    char *dataStatus = _dataBus.getState();

    const uint16_t LEN = 255;
    char *buffer = (char *)malloc(LEN * sizeof(char));
    if (!buffer)
    {
        if (ILogger::isSet(_logger) && canLogAllocFailure(_logger))
        {
            ILogger::logErrF(_logger, F("Model1: getState(): cannot allocate %u bytes"), LEN);
        }
        free(addrStatus);
        free(dataStatus);
        return nullptr;
    }

    // Handle null returns from bus getState methods, which have logged why
    if (!addrStatus || !dataStatus)
    {
        free(buffer);
        free(addrStatus);
        free(dataStatus);
        return nullptr;
    }

    snprintf_P(
        buffer,
        LEN,
        PSTR("Mut<%c>, RfshEn<%c>, RfshRow<%3d>, RD<%c>(%d), WR<%c>(%d), IN<%c>(%d), OUT<%c>(%d), %s, %s, RAS<%c>(%d), CAS<%c>(%d), MUX<%c>(%d), SYS_RES<%c>(%d), INT_ACK<%c>(%d), INT<%c>(%d), TEST<%c>(%d), WAIT<%c>(%d), PWR<%d>"),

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
        pinStatus(Model1LowLevel::configReadWAIT()), Model1LowLevel::readWAIT(),

        isPowered() ? 1 : 0);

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
void Model1Class::logState() const
{
    // The state is read only for a logger that takes info lines
    if (!ILogger::accepts(_logger, ILogger::LOGGER_LEVEL_INFO))
        return;

    char *state = getState();
    if (!state)
        return; // getState() has logged why

    // The state, 228 characters, goes out in parts of up to 100 that end
    // between two fields, so that each line stays readable on a console or a
    // small display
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

// ----------------------------------------
// ---------- Version
// ----------------------------------------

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
    // Three numbers of up to 255, "255.255.255", and the terminator
    const uint16_t LEN = 12;
    char *buffer = (char *)malloc(LEN * sizeof(char));
    if (!buffer)
    {
        if (ILogger::isSet(_logger) && canLogAllocFailure(_logger))
        {
            ILogger::logErrF(_logger, F("Model1: getVersion(): cannot allocate %u bytes"), LEN);
        }
        return nullptr;
    }

    static const char VERSION_STRING[] PROGMEM = M1_VERSION_STRING;
    strcpy_P(buffer, VERSION_STRING);
    return buffer;
}

// Print memory contents to the logger
bool Model1Class::printMemoryContents(uint16_t start, uint16_t length, PRINT_STYLE style, bool relative, uint16_t bytesPerLine)
{
    if (!ILogger::isSet(_logger))
        return false;

    return printMemoryContents(*_logger, start, length, style, relative, bytesPerLine);
}

// Print memory contents to a Print target with specified formatting options
bool Model1Class::printMemoryContents(Print &output, uint16_t start, uint16_t length, PRINT_STYLE style, bool relative, uint16_t bytesPerLine)
{
    if (bytesPerLine == 0 || bytesPerLine > 60)
    {
        ILogger::logErrF(_logger, F("Model1: printMemoryContents(): bytesPerLine %u is not 1 to 60"), bytesPerLine);
        return false;
    }

    const __FlashStringHelper *function = F("printMemoryContents");

    if (length == 0)
    {
        _warnZeroLength(function);
        return true; // Nothing to print; no action taken
    }

    // Verification of access, once for the whole block
    if (!_checkMutability(function))
        return false;

    // Both buffers are reported in one line, held in flash once
    const __FlashStringHelper *noMemory = F("Model1: printMemoryContents(): cannot allocate %u bytes");
    uint8_t *buffer = (uint8_t *)malloc(bytesPerLine);
    if (!buffer)
    {
        if (ILogger::isSet(_logger) && canLogAllocFailure(_logger))
        {
            ILogger::logErrF(_logger, noMemory, bytesPerLine);
        }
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
        if (ILogger::isSet(_logger) && canLogAllocFailure(_logger))
        {
            ILogger::logErrF(_logger, noMemory, lineLength);
        }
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

        // Load from memory
        for (uint16_t i = 0; i < lineLengthActual; ++i)
        {
            buffer[i] = readMemory((uint16_t)(start + offset + i));
        }

        // Build the line string
        uint16_t addr = relative ? (uint16_t)offset : (uint16_t)(start + offset);
        formatDumpRow(lineBuffer, addr, buffer, lineLengthActual, bytesPerLine, style == BOTH || style == HEXADECIMAL, style == BOTH || style == ASCII);

        // Print the entire line
        output.println(lineBuffer);
    }

    free(buffer);
    free(lineBuffer);
    return true;
}

#if __has_include(<SD.h>)
// Dump memory region to SD card file as binary
bool Model1Class::dumpMemoryToSD(uint16_t address, uint32_t length, const char *filename)
{
    if (!filename)
    {
        ILogger::logErrF(_logger, F("Model1: dumpMemoryToSD(): filename is null"));
        return false;
    }

    // The SD library takes "" for the root directory, which cannot be
    // replaced or written: the dump would fail later with a misleading error
    if (filename[0] == '\0')
    {
        ILogger::logErrF(_logger, F("Model1: dumpMemoryToSD(): filename is empty"));
        return false;
    }

    if (length == 0)
    {
        ILogger::logErrF(_logger, F("Model1: dumpMemoryToSD(): length is 0; no file written"));
        return false;
    }

    if (length > 0x10000UL)
    {
        ILogger::logErrF(_logger, F("Model1: dumpMemoryToSD(): length %lu is more than the 65536 bytes of the address space"), length);
        return false;
    }

    // Verification of access, before anything on the card is touched
    if (!_checkMutability(F("dumpMemoryToSD")))
        return false;

    // An existing file is replaced. The card is mounted again first: a remove
    // through a mount that has gone stale fails without a trace, and
    // FILE_WRITE would then append to the old image.
    if (!SDCard.remount())
    {
        // The card is asked why. With an empty slot that takes as long again
        // as the mount that failed. A card that answers is mounted once more
        // by that question, after the block the SD library keeps was emptied:
        // when that works the dump goes on, as SDCardLogger::begin() does.
        const SDCardStatus status = SDCard.getStatus();
        if (status != SD_CARD_STATUS_OK)
        {
            ILogger::logErrF(_logger, F("Model1: dumpMemoryToSD(): cannot mount the SD card (%S)"), SDCard.getStatusText(status));
            return false;
        }
    }

    if (SD.exists(filename) && !SD.remove(filename))
    {
        ILogger::logErrF(_logger, F("Model1: dumpMemoryToSD(): cannot replace %s"), filename);
        return false;
    }

    // Open file for writing (binary mode). The card has just answered, so this
    // goes straight to the SD library.
    File memoryFile = SD.open(filename, FILE_WRITE);
    if (!memoryFile)
    {
        ILogger::logErrF(_logger, F("Model1: dumpMemoryToSD(): cannot open %s%S"), filename, SDCardClass::FOR_WRITING_HINT);
        return false;
    }

    ILogger::logDebugF(_logger, F("Model1: dumpMemoryToSD(): %lu bytes from 0x%04X to %s"), length, address, filename);

    // Read and write memory in chunks of 64 bytes, each on the stack. The bus
    // was found mutable above, and nothing in the loop releases it.
    const uint16_t CHUNK_SIZE = 64;
    uint8_t chunk[CHUNK_SIZE];
    uint32_t bytesWritten = 0;

    for (uint32_t offset = 0;; offset += CHUNK_SIZE)
    {
        uint16_t chunkSize = chunkLength(offset, length, CHUNK_SIZE);
        if (chunkSize == 0)
            break;

        uint16_t currentAddress = (uint16_t)(address + offset);
        for (uint16_t i = 0; i < chunkSize; i++)
        {
            chunk[i] = readMemory((uint16_t)(currentAddress + i));
        }

        // Write chunk to file
        size_t written = memoryFile.write(chunk, chunkSize);
        if (written != chunkSize)
        {
            ILogger::logErrF(_logger, F("Model1: dumpMemoryToSD(): write to %s failed after %lu of %lu bytes"), filename, bytesWritten + written, length);
            memoryFile.close();
            return false;
        }

        bytesWritten += written;

        if (dumpProgressDue(bytesWritten, length))
        {
            ILogger::logDebugF(_logger, F("Model1: dumpMemoryToSD(): %lu of %lu bytes written"), bytesWritten, length);
        }
    }

    memoryFile.close();

    ILogger::logInfoF(_logger, F("Model1: dumpMemoryToSD(): %lu bytes from 0x%04X written to %s"), bytesWritten, address, filename);

    return true;
}
#else
// Declared here and defined nowhere: a sketch that calls an SD function
// without the SD library in its build fails to link, and the error names
// this function, which says what the sketch lacks
void sketch_needs_include_SDCard_h_for_the_SD_card();

// Without the SD library in the build: a call leaves the link error
bool Model1Class::dumpMemoryToSD(uint16_t, uint32_t, const char *)
{
    sketch_needs_include_SDCard_h_for_the_SD_card();
    return false;
}
#endif

// Dump memory to an SD card file named by an Arduino String object
//
// A String without text, as one that found no memory has, is refused with a
// line that says so, where the C-string form would call the name null
bool Model1Class::dumpMemoryToSD(uint16_t address, uint32_t length, String filename)
{
    if (ILogger::isSet(_logger) && filename.c_str() == nullptr)
    {
        _logNoStringText(_logger, (const __FlashStringHelper *)MODEL1_NAME, F("dumpMemoryToSD"));
        return false;
    }
    return dumpMemoryToSD(address, length, filename.c_str());
}

// Dump memory to an SD card file named by a FlashString
bool Model1Class::dumpMemoryToSDF(uint16_t address, uint32_t length, const __FlashStringHelper *filename)
{
    // The SD library takes the name from RAM. A null name is refused by the
    // C-string form; one that cannot be copied, for want of heap, here.
    FlashBuffer name(filename);
    if (filename && !name.valid())
    {
        if (ILogger::isSet(_logger) && canLogAllocFailure(_logger))
        {
            ILogger::logErrF(_logger, F("Model1: dumpMemoryToSDF(): cannot copy the file name"));
        }
        return false;
    }
    return dumpMemoryToSD(address, length, name.c_str());
}
