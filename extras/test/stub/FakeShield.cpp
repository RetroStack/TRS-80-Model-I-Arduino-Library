/*
 * FakeShield.cpp - The hardware of the shield as a test sets it, for native (host) tests
 *
 * Defines what stub/Arduino.h and stub/SD.h declare: the pins, the clock, the
 * registers and the SD library, all of them answering from the board and the
 * card of FakeShield.h.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "FakeShield.h"
#include <SD.h>
#include "../check.h"

namespace
{
    // A level a pin reads from a moment on
    struct TapeEvent
    {
        unsigned long at;
        uint8_t pin;
        uint8_t level;
    };

    // The tape, in the order of its moments. Never destroyed, as the lists
    // of the other stubs.
    std::vector<TapeEvent> &tape()
    {
        static std::vector<TapeEvent> &events = *new std::vector<TapeEvent>;
        return events;
    }

    // Time the code under test has waited in delay() since the test or the
    // tape last did something. A dialog that waits for a button nothing will
    // press would wait forever: past this limit the run ends as a failure.
    unsigned long waited = 0;
    const unsigned long WAIT_LIMIT_MS = 120000;

    // Let time pass and play what the tape holds for it
    void advance(unsigned long ms)
    {
        FakeBoard &board = fakeBoard();
        board.now += ms;

        while (!tape().empty() && tape().front().at <= board.now)
        {
            board.input[tape().front().pin] = tape().front().level;
            tape().erase(tape().begin());
            waited = 0;
        }
    }

    // End the run as a failure, with a line that says why
    void giveUp(const char *reason)
    {
        checkFailed(reason);
        std::exit(checkSummary());
    }

    // A pin as an index into the board. The core looks a pin that the board
    // does not have up beyond its tables; here that ends the run.
    uint8_t pinIndex(uint8_t pin)
    {
        if (pin >= NUM_DIGITAL_PINS)
        {
            giveUp("the code under test used a pin the board does not have; the run ends here");
        }
        return pin;
    }
}

FakeBoard &fakeBoard()
{
    static FakeBoard board = {};
    return board;
}

void fakeBoardReset()
{
    FakeBoard &board = fakeBoard();
    for (uint8_t pin = 0; pin < NUM_DIGITAL_PINS; pin++)
    {
        board.mode[pin] = INPUT;
        board.input[pin] = HIGH;
        board.output[pin] = LOW;
        board.analogInput[pin] = 512;
        board.analogOutput[pin] = -1;
    }
    tape().clear();
    waited = 0;
}

void fakeAdvance(unsigned long ms)
{
    waited = 0;
    advance(ms);
}

void fakeTape(unsigned long afterMs, uint8_t pin, uint8_t level)
{
    const TapeEvent event = {fakeBoard().now + afterMs, pin, level};

    std::vector<TapeEvent>::iterator place = tape().begin();
    while (place != tape().end() && place->at <= event.at)
    {
        ++place;
    }
    tape().insert(place, event);
}

// ---------- Arduino core

void pinMode(uint8_t pin, uint8_t mode) { fakeBoard().mode[pinIndex(pin)] = mode; }
void digitalWrite(uint8_t pin, uint8_t value) { fakeBoard().output[pinIndex(pin)] = (value != LOW) ? HIGH : LOW; }
int digitalRead(uint8_t pin) { return fakeBoard().input[pinIndex(pin)]; }
int analogRead(uint8_t pin) { return fakeBoard().analogInput[pinIndex(pin)]; }
void analogWrite(uint8_t pin, int value) { fakeBoard().analogOutput[pinIndex(pin)] = value; }
unsigned long millis() { return fakeBoard().now; }
void noInterrupts() {}

void delay(unsigned long ms)
{
    waited += ms;
    if (tape().empty() && waited > WAIT_LIMIT_MS)
    {
        giveUp("the code under test is still in delay() 120 s after the last input, and the tape holds no further one; the run ends here");
    }
    advance(ms);
}

// The LED pins of the shield are PWM outputs of these timers on the Mega 2560
uint8_t digitalPinToTimer(uint8_t pin)
{
    switch (pin)
    {
    case 10:
        return TIMER2A;
    case 11:
        return TIMER1A;
    case 12:
        return TIMER1B;
    case 13:
        return TIMER0A;
    default:
        return NOT_ON_TIMER;
    }
}

uint8_t digitalPinToPort(uint8_t pin) { return pin; }
uint8_t digitalPinToBitMask(uint8_t pin) { return (pin < NUM_DIGITAL_PINS) ? 1 : 0; }
volatile uint8_t *portOutputRegister(uint8_t port) { return &fakeBoard().output[pinIndex(port)]; }

volatile uint8_t SREG = 0;
volatile uint8_t DDRA = 0, DDRC = 0, DDRD = 0, DDRE = 0, DDRF = 0, DDRH = 0, DDRJ = 0, DDRL = 0;
volatile uint8_t PORTA = 0, PORTC = 0, PORTD = 0, PORTE = 0, PORTF = 0, PORTH = 0, PORTJ = 0, PORTL = 0;
volatile uint8_t PINA = 0, PINC = 0, PIND = 0, PINE = 0, PINF = 0, PINH = 0, PINJ = 0, PINL = 0;

// ---------- SD library: a card that mounts or does not, and holds no file

FakeCard &fakeCard()
{
    static FakeCard card = {true, 0};
    return card;
}

SDClass SD;

bool SDClass::begin(uint8_t csPin)
{
    (void)csPin;
    fakeCard().begins++;
    return fakeCard().inserted;
}

File SDClass::open(const char *filepath, uint8_t mode)
{
    (void)filepath;
    (void)mode;
    return File();
}

// A file that is not open answers 0, as in the SD library
int File::peek() { return 0; }
void File::close() { _isOpen = false; }
