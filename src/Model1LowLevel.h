/*
 * Model1LowLevel.h - Class for accessing the TRS-80 Model 1 low-level signals
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

/**
 * This class provides direct, low-level access to all TRS-80 Model 1 hardware control signals
 * and buses, bypassing the safety mechanisms of the main Model1 class. Use with caution.
 *
 * Features:
 * - Direct pin configuration (INPUT/OUTPUT mode setting)
 * - Pin configuration reading (check current INPUT/OUTPUT state)
 * - Signal control (HIGH/LOW state setting)
 * - Signal reading (current HIGH/LOW state)
 * - Complete address and data bus control
 * - Static inline functions for maximum performance (zero call overhead)
 *
 * Control Signals Available:
 * - RAS (Row Address Strobe)
 * - CAS (Column Address Strobe)
 * - MUX (Address Multiplexer)
 * - RD (Read signal)
 * - WR (Write signal)
 * - IN (Input signal)
 * - OUT (Output signal)
 * - INT (Interrupt signal)
 * - TEST (Test signal)
 * - WAIT (Wait signal)
 * - SYS_RES (System Reset)
 * - INT_ACK (Interrupt Acknowledge)
 *
 * Bus Control:
 * - 16-bit Address Bus (ADDR_LOW, ADDR_HIGH)
 * - 8-bit Data Bus (DATA)
 *
 * Usage Example:
 *   // Configure RAS pin as output and set it high
 *   Model1LowLevel::configWriteRAS(OUTPUT);
 *   Model1LowLevel::writeRAS(HIGH);
 *
 *   // Read current state
 *   uint8_t rasState = Model1LowLevel::readRAS();
 *   uint8_t rasConfig = Model1LowLevel::configReadRAS();
 *
 *   // Bus operations
 *   Model1LowLevel::writeAddressBus(0x1234);
 *   Model1LowLevel::writeDataBus(0xFF);
 *
 * WARNING: This class bypasses all safety checks and can potentially damage
 * hardware if used incorrectly. Only use if you understand the TRS-80 Model 1
 * hardware architecture and timing requirements.
 */

#ifndef MODEL1_LOW_LEVEL_H
#define MODEL1_LOW_LEVEL_H

#include <Arduino.h>
#include "port_config.h"
#include "port_macros.h"

class Model1LowLevel
{
public:
    // ========== Control Signals ==========
    //
    // The bus control signals, each with the bit it takes in the packed state of
    // getStateData() and getStateConfigData(). This is the one place a signal is
    // listed: the four accessors of every signal and its line in each of the two
    // packers are generated from it, with the token pasting the pin macros in
    // port_macros.h already use. The packers read the signals in the order of
    // the list.
    //
    // For every signal <SIG> of the list, as a static inline function:
    //
    //   void configWrite<SIG>(uint8_t outputMode)  - configure the pin as INPUT or OUTPUT
    //   void write<SIG>(uint8_t value)             - drive the pin HIGH or LOW
    //   uint8_t configRead<SIG>()                  - pin configuration, INPUT (0) or OUTPUT (1)
    //   uint8_t read<SIG>()                        - pin level, HIGH (1) or LOW (0)
    //
    // Bits 39-33 are the memory control signals and bits 31-27 the system
    // signals; bit 32 and bits 26-24 are spare.
#define M1LL_SIGNALS(X) \
    X(RD, 39)           \
    X(WR, 38)           \
    X(IN, 37)           \
    X(OUT, 36)          \
    X(RAS, 35)          \
    X(CAS, 34)          \
    X(MUX, 33)          \
    X(SYS_RES, 31)      \
    X(INT_ACK, 30)      \
    X(INT, 29)          \
    X(TEST, 28)         \
    X(WAIT, 27)

    // The four accessors of one signal; its bit is for the packers
#define M1LL_ACCESSORS(SIG, BIT)                                           \
    static inline void configWrite##SIG(uint8_t outputMode)                \
    {                                                                      \
        if (outputMode == OUTPUT)                                          \
            pinConfigWrite(SIG, OUTPUT);                                   \
        else                                                               \
            pinConfigWrite(SIG, INPUT);                                    \
    }                                                                      \
    static inline void write##SIG(uint8_t value)                           \
    {                                                                      \
        if (value == HIGH)                                                 \
            pinWrite(SIG, HIGH);                                           \
        else                                                               \
            pinWrite(SIG, LOW);                                            \
    }                                                                      \
    static inline uint8_t configRead##SIG() { return pinConfigRead(SIG); } \
    static inline uint8_t read##SIG() { return pinRead(SIG); }

    M1LL_SIGNALS(M1LL_ACCESSORS)

    // ========== Bus Control Functions ==========
    // Control 16-bit address bus and 8-bit data bus
    // Address bus: pins 22-37 (ADDR_LOW: 22-29, ADDR_HIGH: 30-37)
    // Data bus: port F, analog pins A0-A7 (digital pins 54-61)

    static inline void writeAddressBus(uint16_t address)
    {
        busWrite(ADDR_LOW, address & 0xff);
        busWrite(ADDR_HIGH, (address & 0xff00) >> 8);
    }

    static inline uint16_t readAddressBus()
    {
        return (busRead(ADDR_HIGH) << 8) | busRead(ADDR_LOW);
    }

    static inline void configWriteAddressBus(uint16_t outputMode)
    {
        busConfigWrite(ADDR_LOW, outputMode & 0xff);
        busConfigWrite(ADDR_HIGH, (outputMode >> 8) & 0xff);
    }

    static inline void writeDataBus(uint8_t data)
    {
        busWrite(DATA, data);
    }

    static inline uint8_t readDataBus()
    {
        return busRead(DATA);
    }

    static inline void configWriteDataBus(uint8_t outputMode)
    {
        busConfigWrite(DATA, outputMode);
    }

    static inline uint16_t configReadAddressBus()
    {
        return (busConfigRead(ADDR_HIGH) << 8) | busConfigRead(ADDR_LOW);
    }

    static inline uint8_t configReadDataBus()
    {
        return busConfigRead(DATA);
    }

    // ========== State Data Functions ==========
    //
    // One signal's line in a packer: its level or its configuration, at its bit
#define M1LL_PACK_LEVEL(SIG, BIT) state |= ((uint64_t)read##SIG()) << BIT;
#define M1LL_PACK_CONFIG(SIG, BIT) state |= ((uint64_t)configRead##SIG()) << BIT;

    /**
     * Returns the current state as packed data
     *
     * Bit layout (64-bit):
     * Bits 63-48: Address (16 bits) - Memory address bus
     * Bits 47-40: Data (8 bits) - Data bus value
     * Bits 39-32: Memory control signals (8 bits) - RD, WR, IN, OUT, RAS, CAS, MUX, (1 spare)
     * Bits 31-24: System signals (8 bits) - SYS_RES, INT_ACK, INT, TEST, WAIT, (3 spare)
     * Bits 23-0:  Reserved for future use (24 bits)
     */
    static inline uint64_t getStateData()
    {
        uint16_t addr = readAddressBus();
        uint8_t data = readDataBus();

        uint64_t state = 0;

        // Pack address (16 bits) in bits 63-48
        state |= ((uint64_t)addr) << 48;

        // Pack data (8 bits) in bits 47-40
        state |= ((uint64_t)data) << 40;

        // Pack the level of every control signal at its bit of the signal list:
        // memory control signals in bits 39-33, system signals in bits 31-27
        M1LL_SIGNALS(M1LL_PACK_LEVEL)

        // Bit 32, bits 26-24 and bits 23-0 are reserved

        return state;
    }

    /**
     * Returns the current configuration state as packed data
     *
     * Bit layout (64-bit):
     * Bits 63-48: Address Bus Config (16 bits) - Memory address bus pin configurations
     * Bits 47-40: Data Bus Config (8 bits) - Data bus pin configurations
     * Bits 39-32: Memory control signal configs (8 bits) - RD, WR, IN, OUT, RAS, CAS, MUX, (1 spare)
     * Bits 31-24: System signal configs (8 bits) - SYS_RES, INT_ACK, INT, TEST, WAIT, (3 spare)
     * Bits 23-0:  Reserved for future use (24 bits)
     *
     * Note: Configuration values represent pin direction (INPUT=0, OUTPUT=1)
     */
    static inline uint64_t getStateConfigData()
    {
        uint16_t addrConfig = configReadAddressBus();
        uint8_t dataConfig = configReadDataBus();

        uint64_t state = 0;

        // Pack address config (16 bits) in bits 63-48
        state |= ((uint64_t)addrConfig) << 48;

        // Pack data config (8 bits) in bits 47-40
        state |= ((uint64_t)dataConfig) << 40;

        // Pack the configuration of every control signal at its bit of the signal
        // list: memory control signals in bits 39-33, system signals in bits 31-27
        M1LL_SIGNALS(M1LL_PACK_CONFIG)

        // Bit 32, bits 26-24 and bits 23-0 are reserved

        return state;
    }
};

#undef M1LL_SIGNALS
#undef M1LL_ACCESSORS
#undef M1LL_PACK_LEVEL
#undef M1LL_PACK_CONFIG

#endif /* MODEL1_LOW_LEVEL_H */
