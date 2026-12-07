/*
 * port_config.h - File to configure all ports and pins
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef PORT_CONFIG_H
#define PORT_CONFIG_H

#include <Arduino.h>

// The port and pin assignments below are specific to the ATmega2560. Without this
// check another board fails deep inside the port macros, with errors that do not name the cause.
#if !defined(__AVR_ATmega2560__)
#error "The TRS-80 Model I library requires an Arduino Mega 2560 (ATmega2560)."
#endif

// The bus cycles, their waits and the refresh timer are counted in cycles of
// the 16 MHz clock of the Mega. A core that lets the clock be chosen builds
// with another one, and the timing is then wrong; the build goes on.
#if defined(F_CPU) && F_CPU != 16000000UL
#warning "The TRS-80 Model I library counts its bus timing for a 16 MHz clock (F_CPU 16000000); with another clock the timing is wrong."
#endif

// Low- and high-byte port for Address Bus
#define BUS_ADDR_LOW_PORT A
#define BUS_ADDR_HIGH_PORT C

// Byte port for Data Bus
#define BUS_DATA_PORT F

// Arduino pins of the buses: the address bus on 22 to 37 (port A on 22-29,
// port C on 37-30), the data bus on A0 to A7 (port F)
const uint8_t BUS_ADDR_FIRST_PIN = 22;
const uint8_t BUS_ADDR_LAST_PIN = 37;
const uint8_t BUS_DATA_FIRST_PIN = A0;
const uint8_t BUS_DATA_LAST_PIN = A7;

// Pins 14-19 below are also the Serial1-3 pins and 2, 3, 44-46 are PWM pins,
// so those peripherals cannot be used with this library (see docs/PinMapping.md).

// Port L carries SYS_RES*, INT_ACK*, INT*, TEST* and WAIT* below, and the SD
// card select and CR1 and CR2 of the shield. Its pins are written with the
// read-modify-write macros of port_macros.h, which are not atomic: no
// interrupt handler may write PORTL or DDRL.

// Port L, Bit(0) 4, Pin 45
const uint8_t PIN_SYS_RES_ON = 0b00000001 << 4;
const uint8_t PIN_SYS_RES_OFF = ~PIN_SYS_RES_ON;
const uint8_t PIN_SYS_RES_NUMBER = 45; // Arduino pin
#define PIN_SYS_RES_PORT L

// Port L, Bit(0) 5, Pin 44
const uint8_t PIN_INT_ACK_ON = 0b00000001 << 5;
const uint8_t PIN_INT_ACK_OFF = ~PIN_INT_ACK_ON;
const uint8_t PIN_INT_ACK_NUMBER = 44; // Arduino pin
#define PIN_INT_ACK_PORT L

// Port E, Bit(0) 4, Pin 2
const uint8_t PIN_RAS_ON = 0b00000001 << 4;
const uint8_t PIN_RAS_OFF = ~PIN_RAS_ON;
const uint8_t PIN_RAS_NUMBER = 2; // Arduino pin
#define PIN_RAS_PORT E

// Port E, Bit(0) 5, Pin 3
const uint8_t PIN_CAS_ON = 0b00000001 << 5;
const uint8_t PIN_CAS_OFF = ~PIN_CAS_ON;
const uint8_t PIN_CAS_NUMBER = 3; // Arduino pin
#define PIN_CAS_PORT E

// Port H, Bit(0) 1, Pin 16
const uint8_t PIN_MUX_ON = 0b00000001 << 1;
const uint8_t PIN_MUX_OFF = ~PIN_MUX_ON;
const uint8_t PIN_MUX_NUMBER = 16; // Arduino pin
#define PIN_MUX_PORT H

// Port D, Bit(0) 2, Pin 19
const uint8_t PIN_RD_ON = 0b00000001 << 2;
const uint8_t PIN_RD_OFF = ~PIN_RD_ON;
const uint8_t PIN_RD_NUMBER = 19; // Arduino pin
#define PIN_RD_PORT D

// Port J, Bit(0) 0, Pin 15
const uint8_t PIN_WR_ON = 0b00000001 << 0;
const uint8_t PIN_WR_OFF = ~PIN_WR_ON;
const uint8_t PIN_WR_NUMBER = 15; // Arduino pin
#define PIN_WR_PORT J

// Port D, Bit(0) 3, Pin 18
const uint8_t PIN_IN_ON = 0b00000001 << 3;
const uint8_t PIN_IN_OFF = ~PIN_IN_ON;
const uint8_t PIN_IN_NUMBER = 18; // Arduino pin
#define PIN_IN_PORT D

// Port J, Bit(0) 1, Pin 14
const uint8_t PIN_OUT_ON = 0b00000001 << 1;
const uint8_t PIN_OUT_OFF = ~PIN_OUT_ON;
const uint8_t PIN_OUT_NUMBER = 14; // Arduino pin
#define PIN_OUT_PORT J

// Port L, Bit(0) 1, Pin 48
const uint8_t PIN_INT_ON = 0b00000001 << 1;
const uint8_t PIN_INT_OFF = ~PIN_INT_ON;
const uint8_t PIN_INT_NUMBER = 48; // Arduino pin
#define PIN_INT_PORT L

// Port L, Bit(0) 2, Pin 47
const uint8_t PIN_TEST_ON = 0b00000001 << 2;
const uint8_t PIN_TEST_OFF = ~PIN_TEST_ON;
const uint8_t PIN_TEST_NUMBER = 47; // Arduino pin
#define PIN_TEST_PORT L

// Port L, Bit(0) 3, Pin 46
const uint8_t PIN_WAIT_ON = 0b00000001 << 3;
const uint8_t PIN_WAIT_OFF = ~PIN_WAIT_ON;
const uint8_t PIN_WAIT_NUMBER = 46; // Arduino pin
#define PIN_WAIT_PORT L

// Port H, Bit(0) 0, Pin 17
// The shield wires this pin straight to edge pin 39, where a Model 1 may
// supply +5V. It is read only: never an output, and without a pull-up.
const uint8_t PIN_DETECT_5V_ON = 0b00000001 << 0;
const uint8_t PIN_DETECT_5V_OFF = ~PIN_DETECT_5V_ON;
const uint8_t PIN_DETECT_5V_NUMBER = 17; // Arduino pin
#define PIN_DETECT_5V_PORT H

#endif /* PORT_CONFIG_H */
