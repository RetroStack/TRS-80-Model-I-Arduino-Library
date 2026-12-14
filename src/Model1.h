/*
 * Model1.h - High-level interface to the TRS-80 Model 1 bus
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef MODEL1_H
#define MODEL1_H

#include <Arduino.h>
#include "M1Version.h"
#include "M1MemoryMap.h"
#include "ILogger.h"
#include "AddressBus.h"
#include "DataBus.h"

// Print style enumeration for memory output formatting
enum PRINT_STYLE
{
    ASCII,       // Display as ASCII characters only
    HEXADECIMAL, // Display as hexadecimal values only
    BOTH         // Display both ASCII and hexadecimal formats
};

class Model1Class
{
private:
    friend class Video;    // Calls _logBusRefusal() and _logNoStringText()
    friend class ROM;      // Calls _logBusRefusal() and _logNoStringText()
    friend class Cassette; // Calls _logBusRefusal()
    friend class Keyboard; // Calls _logBusRefusal()

    ILogger *_logger = nullptr; // Logger instance for debugging output
    AddressBus _addressBus;     // Address bus controller
    DataBus _dataBus;           // Data bus controller

    volatile bool _mutability = false;    // Flag indicating if bus modification is allowed; set when activateTestSignal() takes the bus
    uint8_t _nextMemoryRefreshRow = 0;    // Next memory row to refresh; refresh starts at the first row
    volatile bool _activeRefresh = false; // Flag indicating if memory refresh is active
    int8_t _timer = -1;                   // Timer selection for memory refresh; -1 for none
    uint16_t _warningFlags = 0;           // One bit each: warnings of activateTestSignal() that were logged since begin(), warnings of begin() that no logger has heard, and a bus that a bus cycle left undriven
    bool _begun = false;                  // begin() has run and end() has not since

    bool _hasBegun() const;  // Check if begin() has run and end() has not since
    bool _holdsTest() const; // Check if this board asserts TEST*
    bool _holdsWait() const; // Check if this board asserts WAIT*
    bool _holdsInt() const;  // Check if this board asserts INT*

    bool _checkBegun(const __FlashStringHelper *function) const;                                                                                            // Check that begin() has run and end() has not since, logging an error for the function named in flash when that is not so
    void _logNotBegun(const __FlashStringHelper *function) const;                                                                                           // Log that the function named in flash was refused because begin() has not run
    void _logDebugStep(const __FlashStringHelper *function, const __FlashStringHelper *event) const;                                                        // Log a step of the interface at the debug level, as "Model1: <function>(): <event>"; both are held in flash
    bool _checkMutability(const __FlashStringHelper *function) const;                                                                                       // Check that bus modification is enabled, logging an error for the function named in flash when it is not
    static void _logBusRefusal(ILogger *logger, const __FlashStringHelper *className, const __FlashStringHelper *function);                                 // Log that a function of a class, both named in flash, was refused because the bus is not mutable
    static void _logRefusal(ILogger *logger, const __FlashStringHelper *className, const __FlashStringHelper *function, const __FlashStringHelper *reason); // Log that a function of a class was refused for a reason, which ends in what to call first; all three are held in flash
    static void _logNoStringText(ILogger *logger, const __FlashStringHelper *className, const __FlashStringHelper *function);                                // Log that a String argument of a function of a class, both named in flash, has no text, as when it found no memory; only while canLogAllocFailure() allows

    void _noteUndrivenBus(uint8_t bus);   // Note that a bus cycle found a bus, given by its bit of _warningFlags, not writable and left it undriven, for deactivateTestSignal() to report
    void _driveAddress(uint16_t address); // Put the address of a memory or I/O cycle on the address bus; a bus that is not writable is left undriven and, with a logger set, noted
    void _driveData(uint8_t data);        // Put the data of a write cycle on the data bus; a bus that is not writable is left undriven and, with a logger set, noted

    void _releaseSystemControlSignals();   // Make SYS_RES* and INT_ACK* inputs without pull-up, as end() leaves them, and so begin(), which calls end() first: the Model 1 drives both, this board never does
    uint16_t _findControlLinesHeldLow();   // Read TEST*, WAIT* and INT* on their pull-ups at begin(); the warning bits of those another device holds low
    void _initExternalControlSignals();    // Put INT*, TEST* and WAIT* in their released state: inputs with the pull-up on
    void _releaseExternalControlSignals(); // Deassert INT*, TEST* and WAIT* and leave their pins inputs without pull-up, as before begin()

    void _setupMemoryRefreshTimer1();  // Configure timer 1 for memory refresh
    void _setupMemoryRefreshTimer2();  // Configure timer 2 for memory refresh
    void _releaseMemoryRefreshTimer(); // Stop refresh and give the selected timer back as the Arduino core configures it

    void _activateBusControlSignals();   // Enable bus control signals
    void _deactivateBusControlSignals(); // Disable bus control signals
    void _resetBusControlSignals();      // Reset bus control signals to default state

    void _activateBusAccessSignals();   // Enable bus access signals
    void _deactivateBusAccessSignals(); // Disable bus access signals
    void _resetBusAccessSignals();      // Reset bus access signals to default state
    void _clearBusSignalLatches();      // Write the latches of the bus control and access signals low, so that no pull-up stays on; their pins have to be inputs

    void _setInterruptRequestSignal(bool value); // Set interrupt request signal state
    void _setTestSignal(bool value);             // Set test signal state
    void _setWaitSignal(bool value);             // Set wait signal state

    void _warnUnchanged(const __FlashStringHelper *function, const __FlashStringHelper *state) const; // Warn that a signal is already in the state it was asked to take, as "Model1: <function>(): <state>"; both are held in flash
    void _warnZeroLength(const __FlashStringHelper *function) const;                                  // Warn that a function, named in flash, was given a length of 0 and has nothing to do
    void _logBeginWarnings();                                                                         // Log the warnings of begin() that no logger has heard, if there is a logger now

public:
    Model1Class(); // Constructor

    void begin(int refreshTimer = -1); // Initialize Model 1 interface; refreshTimer selects timer 1 or 2 for memory refresh, -1 none
    void end();                        // Shutdown Model 1 interface: release TEST*, the buses, the control signals and the refresh timer

    void setLogger(ILogger &logger); // Set logger for debugging output; it is told what begin() had to warn of before there was one
    ILogger *getLogger() const;      // Get logger instance; nullptr when none is set

    bool activateMemoryRefresh();       // Enable memory refresh cycles; false if refused: the bus has to be taken and a refresh timer selected
    void deactivateMemoryRefresh();     // Disable memory refresh cycles
    int getRefreshTimer() const;        // Get the refresh timer selected in begin(): 1 or 2, -1 for none
    bool isMemoryRefreshActive() const; // Check if memory refresh cycles are running

    // ---------- Address Space
    bool isROMAddress(uint16_t address) const;            // Check if address is in ROM space
    bool isUnusedAddress(uint16_t address) const;         // Check if address is unused
    bool isMemoryMappedIOAddress(uint16_t address) const; // Check if address is memory-mapped I/O
    bool isKeyboardAddress(uint16_t address) const;       // Check if address is keyboard interface
    bool isVideoAddress(uint16_t address) const;          // Check if address is video memory
    bool isSystemAddress(uint16_t address) const;         // Check if address is system space
    bool isLowerMemoryAddress(uint16_t address) const;    // Check if address is lower memory
    bool isHigherMemoryAddress(uint16_t address) const;   // Check if address is higher memory

    // ---------- Update
    void nextUpdate(); // Refresh the next memory row; the sketch calls this from the interrupt of the refresh timer

    // ---------- Memory
    uint8_t readMemory(uint16_t address);             // Read byte from memory; 0 if the bus is not mutable
    bool writeMemory(uint16_t address, uint8_t data); // Write byte to memory; false if the bus is not mutable
    // A length of 0 is not refused by the block calls, printMemoryContents() included, once the other arguments have
    // passed: a null pointer, and for printMemoryContents() a bytesPerLine outside 1 to 60, is refused first. Each
    // then warns, does nothing and returns true, or nullptr from the readMemory() that allocates, before the bus is
    // checked. dumpMemoryToSD() is the exception: it refuses a length of 0 with an error, as a dump of nothing would
    // replace the file with an empty one.
    uint8_t *readMemory(uint16_t address, uint16_t length);                                              // Read memory block into a new buffer that the caller must free(); nullptr if refused
    bool readMemory(uint16_t address, uint8_t *buffer, uint16_t length);                                 // Read memory block into a buffer of the caller that holds length bytes; false if refused or buffer is null
    bool writeMemory(uint16_t address, const uint8_t *data, uint16_t length);                            // Write memory block; false if refused
    bool writeMemory(uint16_t address, const uint8_t *data, uint16_t length, uint16_t offset);           // Write memory block with offset; false if refused
    bool copyMemory(uint16_t sourceAddress, uint16_t destinationAddress, uint16_t length);               // Copy memory between addresses; false if refused
    bool fillMemory(uint8_t fillData, uint16_t address, uint16_t length);                                // Fill length bytes from address with a byte value; the value comes first, before the address, unlike writeMemory(); false if refused
    bool fillMemory(const uint8_t *fillData, uint16_t length, uint16_t address, uint16_t lengthInBytes); // Fill lengthInBytes bytes from address with a pattern of length bytes, repeated; the pattern and its length come first, before the address, unlike writeMemory(); false if refused

    // ---------- IO
    uint8_t readIO(uint8_t address);             // Read from I/O port; 0 if the bus is not mutable
    bool writeIO(uint8_t address, uint8_t data); // Write to I/O port; false if the bus is not mutable

    // ---------- System Control Signals
    bool readSystemResetSignal() const;          // Check if the system reset signal is active (low)
    bool readInterruptAcknowledgeSignal() const; // Check if the interrupt acknowledge signal is active (low)
    bool isPowered() const;                      // Check if the DETECT_5V line (pin 17, edge pin 39 on the shield) reads high: a Model 1 that supplies +5V there is switched on

    // ---------- Interrupt Request Signal
    bool triggerInterrupt(uint8_t interrupt, uint16_t timeoutPolls = 1000); // Trigger interrupt; the timeout counts polls of INT_ACK*; false if not acknowledged, TEST* is active or begin() has not run
    bool activateInterruptRequestSignal();                                  // Activate interrupt request signal; true if this board asserts it, also when it already did; false if refused: begin() has to have run
    void deactivateInterruptRequestSignal();                                // Deactivate interrupt request signal
    bool hasActiveInterruptRequestSignal() const;                           // Check if the INT* line reads low: asserted by this board, or pulled low by another device or a Model 1 that is off

    // ---------- Test Signal
    bool activateTestSignal();        // Activate test signal and take the bus; begin() has to have run, this board must not hold WAIT*, and a Model 1 that reads powered on pin 17 must not hold SYS_RES* (CPU in reset); true if the bus is taken, also when it already was
    void deactivateTestSignal();      // Release the bus pins, whatever TEST* reads, then deactivate test signal; refused after the release if begin() has not run
    bool hasActiveTestSignal() const; // Check if the TEST* line reads low: asserted by this board, or pulled low by another device or a Model 1 that is off
    bool isMutable() const;           // Check if the bus was taken with activateTestSignal() and can be driven

    // ---------- Wait Signal
    bool activateWaitSignal();        // Activate wait signal; true if this board asserts it, also when it already did; false if refused: begin() has to have run
    void deactivateWaitSignal();      // Deactivate wait signal
    bool hasActiveWaitSignal() const; // Check if the WAIT* line reads low: asserted by this board, or pulled low by another device or a Model 1 that is off

    // ---------- State
    char *getState() const;              // Get current state as a new string that the caller must free(); nullptr when memory is out
    uint64_t getStateData() const;       // Get the levels of all lines as packed data, laid out as in Model1LowLevel::getStateData()
    uint64_t getStateConfigData() const; // Get the direction of all lines as packed data, laid out as in Model1LowLevel::getStateConfigData()
    void logState() const;               // Log current state to logger

    // ---------- Version
    uint8_t getVersionMajor() const;    // Get major version number
    uint8_t getVersionMinor() const;    // Get minor version number
    uint8_t getVersionRevision() const; // Get revision number
    char *getVersion() const;           // Get full version as a new string that the caller must free(); nullptr when memory is out

    // ---------- Memory Display
    bool printMemoryContents(uint16_t start, uint16_t length, PRINT_STYLE style = BOTH, bool relative = false, uint16_t bytesPerLine = 32);                // Print memory contents to the logger; false without a logger or if refused
    bool printMemoryContents(Print &output, uint16_t start, uint16_t length, PRINT_STYLE style = BOTH, bool relative = false, uint16_t bytesPerLine = 32); // Print memory contents to output; false if refused
    bool printMemoryContents(Print &output, uint16_t start) = delete;                                                                                      // Does not compile: without a length the logger form would take the Print, through its operator bool, for the start 1 or 0

    // ---------- SD Card Export
    // Each needs #include <SDCard.h> in the sketch: without the SD library it does not link
    // true once the SD library took every byte; the last block and the file size reach the card in close(), which reports nothing
    bool dumpMemoryToSD(uint16_t address, uint32_t length, const char *filename);                 // Dump up to 65536 bytes of memory to an SD card file as binary, replacing the file
    bool dumpMemoryToSD(uint16_t address, uint32_t length, String filename);                      // Dump memory to an SD card file named by an Arduino String object
    bool dumpMemoryToSDF(uint16_t address, uint32_t length, const __FlashStringHelper *filename); // Dump memory to an SD card file named by a FlashString (F() macro)
};

extern Model1Class Model1; // Global instance

#endif /* MODEL1_H */
