/*
 * Arduino.h - Minimal stub for native (host) tests
 *
 * Just enough of the Arduino environment to compile the parts of this library
 * that run on a host: the fixed-width integer types, flash strings and flash
 * data as the ordinary pointers they are there, the number base HEX, malloc()
 * and free() by their plain names, and the pins, the clock and the port
 * registers of the Mega 2560 as declarations. A test that links a source
 * which reaches one of those defines them, and with that decides what the
 * board answers.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_STUB_ARDUINO_H
#define TEST_STUB_ARDUINO_H

#include <cstdarg>
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>

// The board the library is written for: port_config.h refuses any other
#define __AVR_ATmega2560__

// Flash strings and flash data. On AVR these live in program memory and need
// the _P family and pgm_read_byte() to read; on the host there is one address
// space, so they are ordinary pointers and the readers are their plain
// equivalents.
class __FlashStringHelper;
#define PROGMEM
#define F(string_literal) (reinterpret_cast<const __FlashStringHelper *>(string_literal))
#define PSTR(string_literal) (string_literal)

using std::free;
using std::malloc;

inline size_t strlen_P(const char *s) { return std::strlen(s); }
inline char *strcpy_P(char *dest, const char *src) { return std::strcpy(dest, src); }
inline char *strncpy_P(char *dest, const char *src, size_t size) { return std::strncpy(dest, src, size); }
inline int strcmp_P(const char *a, const char *b) { return std::strcmp(a, b); }
inline void *memcpy_P(void *destination, const void *source, size_t length) { return std::memcpy(destination, source, length); }
#define pgm_read_byte(address) (*(const uint8_t *)(address))

// A 16-bit value in flash, copied out: what is read may be an enum, which is
// not to be read through a pointer to an integer
inline uint16_t pgm_read_word(const void *address)
{
    uint16_t value;
    std::memcpy(&value, address, sizeof(value));
    return value;
}

// A format from flash as the host takes it. There %S is a string in flash,
// which is an ordinary string here and which the host would read as a wide one.
inline std::string hostFormat(const char *format)
{
    std::string host(format);
    for (size_t i = 0; i + 1 < host.size(); i++)
    {
        if (host[i] != '%')
        {
            continue;
        }

        // The conversion behind the flags, the width and the length; "%%" has none
        i = host.find_first_not_of("-+ #0123456789.lh", i + 1);
        if (i == std::string::npos)
        {
            break;
        }
        if (host[i] == 'S')
        {
            host[i] = 's';
        }
    }
    return host;
}

// On the host a format string in flash is an ordinary one
inline int snprintf_P(char *buffer, size_t size, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    const int length = vsnprintf(buffer, size, hostFormat(format).c_str(), args);
    va_end(args);
    return length;
}

// The base a number is written in as hexadecimal digits
#define HEX 16

// Levels and modes of a pin
#define HIGH 0x1
#define LOW 0x0
#define INPUT 0x0
#define OUTPUT 0x1
#define INPUT_PULLUP 0x2

// The pins of the Mega 2560 that the library names: the SPI bus and the
// analog inputs, which follow the 54 digital pins
#define NUM_DIGITAL_PINS 70
enum : uint8_t { MISO = 50, MOSI, SCK, A0 = 54, A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15 };

// The timers a pin can be a PWM output of, as the pin table of the core numbers them
enum : uint8_t { NOT_ON_TIMER, TIMER0A, TIMER0B, TIMER1A, TIMER1B, TIMER1C, TIMER2, TIMER2A, TIMER2B };

// The bytes free between the heap and the stack, as the library reads them
// before it logs that an allocation failed. A host has no AVR heap: there is
// room for the line until a test plays a board short of memory.
inline int &fakeHeapStackGap()
{
    static int gap = 8192;
    return gap;
}

// Whether a block lies on the heap, as M1Shield asks before it deletes a
// screen. A host has no AVR heap: every block does, but the one a test names
// as not on it, as a global screen or a local one of a sketch would be.
inline const void *&fakeNotHeapBlock()
{
    static const void *block = nullptr;
    return block;
}
inline bool fakeIsHeapBlock(const void *block)
{
    return block != fakeNotHeapBlock();
}

// The largest block the heap has room for, as heapHasRoom() reads it on a
// host. A host has no AVR heap: there is room for every block until a test
// plays a heap that is short of it.
inline size_t &fakeHeapRoomLimit()
{
    static size_t limit = SIZE_MAX;
    return limit;
}

// Pins and time. Declared only: the test that links a caller defines them.
void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t value);
int digitalRead(uint8_t pin);
int analogRead(uint8_t pin);
void analogWrite(uint8_t pin, int value);
unsigned long millis();
void delay(unsigned long ms);
void noInterrupts();

// The pin table of the core: the timer, the port and the bit of a pin, and
// the output and the data direction register of a port
uint8_t digitalPinToTimer(uint8_t pin);
uint8_t digitalPinToPort(uint8_t pin);
uint8_t digitalPinToBitMask(uint8_t pin);
volatile uint8_t *portOutputRegister(uint8_t port);
volatile uint8_t *portModeRegister(uint8_t port);

// The status register, and the registers of the ports the Model 1 bus is on
extern volatile uint8_t SREG;
extern volatile uint8_t DDRA, DDRC, DDRD, DDRE, DDRF, DDRH, DDRJ, DDRL;
extern volatile uint8_t PORTA, PORTC, PORTD, PORTE, PORTF, PORTH, PORTJ, PORTL;
extern volatile uint8_t PINA, PINC, PIND, PINE, PINF, PINH, PINJ, PINL;

// The registers that tell whether the Serial port (USART0) and the I2C bus
// (TWI) are switched on, with the numbers of the bits that do it
extern volatile uint8_t UCSR0B, TWCR;
#define TXEN0 3
#define RXEN0 4
#define TWEN 2

// String, as the core's Arduino.h brings it along; last, after every name WString.h uses
#include <WString.h>

#endif /* TEST_STUB_ARDUINO_H */
