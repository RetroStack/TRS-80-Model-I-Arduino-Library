/*
 * Model1LowLevel.h - Class for accessing the TRS-80 Model 1 low-level signals
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

// Direct access to the control signals and buses of the Model 1 as static
// inline functions, without the checks of the Model1 class.
// WARNING: the Model 1 drives the buses and the bus control lines until TEST* is active; driving them before that can damage hardware.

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
    // The control signals, each with the bit it takes in the packed state of getStateData() and getStateConfigData().
    // Its line in the two packers is generated from this list, and so are its accessors, as static inline functions:
    //
    //   void configWrite<SIG>(uint8_t outputMode)  - configure the pin as INPUT or OUTPUT
    //   void write<SIG>(uint8_t value)             - drive the pin HIGH or LOW
    //   uint8_t configRead<SIG>()                  - pin configuration, INPUT (0) or OUTPUT (1)
    //   uint8_t read<SIG>()                        - pin level, HIGH (1) or LOW (0)
    //
    // SYS_RES and INT_ACK are driven by the Model 1: their pins stay inputs, and write<SIG>() only switches their pull-up.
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

    // The four accessors of every signal of the list
    M1LL_SIGNALS(M1LL_ACCESSORS)

    // ========== Bus Control Functions ==========
    // Control 16-bit address bus and 8-bit data bus
    // Address bus: ADDR_LOW is port A, pins 22-29 (A0-A7); ADDR_HIGH is port C, pins 37-30 (A8-A15)
    // Data bus: port F, analog pins A0-A7 (digital pins 54-61)

    // Write a 16-bit address to the address bus port; it drives the pins that are outputs
    static inline void writeAddressBus(uint16_t address)
    {
        busWrite(ADDR_LOW, address & 0xff);
        busWrite(ADDR_HIGH, (address & 0xff00) >> 8);
    }

    // Read the levels of the 16 address bus pins
    static inline uint16_t readAddressBus()
    {
        return (busRead(ADDR_HIGH) << 8) | busRead(ADDR_LOW);
    }

    // Set the direction of the address bus pins, a bit for each: 1 for output, 0 for input
    static inline void configWriteAddressBus(uint16_t outputMode)
    {
        busConfigWrite(ADDR_LOW, outputMode & 0xff);
        busConfigWrite(ADDR_HIGH, (outputMode >> 8) & 0xff);
    }

    // Write a byte to the data bus port; it drives the pins that are outputs
    static inline void writeDataBus(uint8_t data)
    {
        busWrite(DATA, data);
    }

    // Read the levels of the 8 data bus pins
    static inline uint8_t readDataBus()
    {
        return busRead(DATA);
    }

    // Set the direction of the data bus pins, a bit for each: 1 for output, 0 for input
    static inline void configWriteDataBus(uint8_t outputMode)
    {
        busConfigWrite(DATA, outputMode);
    }

    // Get the direction of the address bus pins, a bit for each: 1 for output, 0 for input
    static inline uint16_t configReadAddressBus()
    {
        return (busConfigRead(ADDR_HIGH) << 8) | busConfigRead(ADDR_LOW);
    }

    // Get the direction of the data bus pins, a bit for each: 1 for output, 0 for input
    static inline uint8_t configReadDataBus()
    {
        return busConfigRead(DATA);
    }

    // ========== State Data Functions ==========
    //
    // One signal's line in a packer: its level or its configuration, at its bit
#define M1LL_PACK_LEVEL(SIG, BIT) state |= ((uint64_t)read##SIG()) << BIT;
#define M1LL_PACK_CONFIG(SIG, BIT) state |= ((uint64_t)configRead##SIG()) << BIT;

    // Get the levels of all lines as packed data: the address bus in bits 63-48, the data bus in
    // bits 47-40, every control signal at its bit of the signal list and DETECT_5V in bit 32; the
    // other bits are 0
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

        // DETECT_5V in bit 32: high while the Model 1 supplies +5V on edge pin 39
        state |= ((uint64_t)pinRead(DETECT_5V)) << 32;

        // Bits 26-24 and bits 23-0 are reserved

        return state;
    }

    // Get the direction of all lines (INPUT=0, OUTPUT=1) as packed data, each at the bits its
    // level has in getStateData(); the other bits are 0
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

        // The pin of DETECT_5V in bit 32, as its level is in getStateData()
        state |= ((uint64_t)pinConfigRead(DETECT_5V)) << 32;

        // Bits 26-24 and bits 23-0 are reserved

        return state;
    }
};

#undef M1LL_SIGNALS
#undef M1LL_ACCESSORS
#undef M1LL_PACK_LEVEL
#undef M1LL_PACK_CONFIG

#endif /* MODEL1_LOW_LEVEL_H */
