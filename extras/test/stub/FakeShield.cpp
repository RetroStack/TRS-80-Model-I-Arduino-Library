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
#include <strings.h>

namespace
{
    // A level a pin reads from a moment on, or the value analogRead()
    // answers for it where analog is set
    struct TapeEvent
    {
        unsigned long at;
        uint8_t pin;
        uint8_t level;
        bool analog;
        int value;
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
            if (tape().front().analog)
            {
                board.analogInput[tape().front().pin] = tape().front().value;
            }
            else
            {
                board.input[tape().front().pin] = tape().front().level;
            }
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

    // The entry of the card a file stands for. A file kept across remove()
    // or erase() may name one the card no longer has: that ends the run.
    FakeCardEntry &entryAt(int entry)
    {
        if ((size_t)entry >= fakeCard().entries.size())
        {
            giveUp("a File named an entry the card does not have, as one kept across remove() or erase() does; the run ends here");
        }
        return fakeCard().entries[(size_t)entry];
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
    sd2CardAnswer() = fakeCardAnswer;
}

void fakeAdvance(unsigned long ms)
{
    waited = 0;
    advance(ms);
}

// Put an event on the tape behind those of the same moment
static void putOnTape(const TapeEvent &event)
{
    std::vector<TapeEvent>::iterator place = tape().begin();
    while (place != tape().end() && place->at <= event.at)
    {
        ++place;
    }
    tape().insert(place, event);
}

void fakeTape(unsigned long afterMs, uint8_t pin, uint8_t level)
{
    putOnTape({fakeBoard().now + afterMs, pin, level, false, 0});
}

void fakeTapeAnalog(unsigned long afterMs, uint8_t pin, int value)
{
    putOnTape({fakeBoard().now + afterMs, pin, HIGH, true, value});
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
volatile uint8_t *portModeRegister(uint8_t port) { return &fakeBoard().mode[pinIndex(port)]; } // The bit of a pin is 1 for OUTPUT, 0 for INPUT and INPUT_PULLUP

volatile uint8_t SREG = 0;
volatile uint8_t DDRA = 0, DDRC = 0, DDRD = 0, DDRE = 0, DDRF = 0, DDRH = 0, DDRJ = 0, DDRL = 0;
volatile uint8_t PORTA = 0, PORTC = 0, PORTD = 0, PORTE = 0, PORTF = 0, PORTH = 0, PORTJ = 0, PORTL = 0;
volatile uint8_t PINA = 0, PINC = 0, PIND = 0, PINE = 0, PINF = 0, PINH = 0, PINJ = 0, PINL = 0;
volatile uint8_t UCSR0B = 0, TWCR = 0; // Serial and I2C off, as before Serial.begin() and Wire.begin()

// ---------- SD library

FakeCard &fakeCard()
{
    static FakeCard &card = *new FakeCard{true, 0, {FakeCardEntry{"/", true, ""}}, 0, 0, false, {}, false, false};
    return card;
}

SDClass SD;

bool SDClass::begin(uint8_t csPin)
{
    (void)csPin;
    FakeCard &card = fakeCard();
    card.begins++;
    if (!card.inserted)
    {
        advance(2000); // SD_INIT_TIMEOUT of the SD library
        return false;
    }
    if (card.staleBlock)
    {
        return false; // The card answers, and its volume is looked for in the block held back
    }
    card.mountedAt = card.swaps;
    return true;
}

// The card below the file system answers while it is in the slot. An empty
// slot does not answer the first command, after the time-out SD.begin()
// waits as well.
uint8_t fakeCardAnswer(uint8_t chipSelectPin)
{
    (void)chipSelectPin;
    if (fakeCard().inserted)
    {
        return 0;
    }
    advance(2000); // SD_INIT_TIMEOUT of the SD library
    return SD_CARD_ERROR_CMD0;
}

// The fake card keeps no block cache; emptying it lets a card whose mount
// failed on the block of another card be mounted
uint8_t *SdVolume::cacheClear()
{
    fakeCard().staleBlock = false;
    return nullptr;
}

// Names are found whatever their case, as on a FAT volume. The SD library
// allocates a block for every File it returns open, and for the top folder
// also when it is not open. A FAT16 card that does not answer opens its top
// folder and the entries directly in it from the block of that folder the
// library holds, with their size; the real library does so only for the
// entries of the block it holds, this one for every entry of the top folder.
File SDClass::open(const char *filepath, uint8_t mode)
{
    (void)mode;

    FakeCard &card = fakeCard();
    if (!card.answers())
    {
        if (strcmp(filepath, "/") == 0)
        {
            return File(!card.fat32, 0, card.handle());
        }
        if (card.fat32 || filepath[0] != '/' || strchr(filepath + 1, '/') != nullptr)
        {
            return File();
        }
    }
    for (size_t i = 0; i < card.entries.size(); i++)
    {
        if (strcasecmp(card.entries[i].path.c_str(), filepath) == 0)
        {
            return File(true, (int)i, card.handle());
        }
    }
    return File();
}

// A file that is not open answers as the SD library does: no name to rely
// on, no size, nothing to read, and 0 from peek(). A card that does not
// answer has nothing to read either.
void File::close()
{
    if (_handle >= 0)
    {
        fakeCard().handles[(size_t)_handle] = false;
        _handle = -1;
    }
    _isOpen = false;
}

bool File::isDirectory() { return _isOpen && entryAt(_entry).isDirectory; }
uint32_t File::size() { return _isOpen ? (uint32_t)entryAt(_entry).bytes.size() : 0; }
int File::available() { return (isDirectory() || _position >= size()) ? 0 : (int)(size() - _position); }
uint32_t File::position() { return _position; }

const char *File::name()
{
    const std::string &path = entryAt(_entry).path;
    return path.c_str() + path.rfind('/') + 1;
}

// A folder always has a block to read, its first entry or zeros: 0 here. Of
// a card that does not answer, only the top folder can be peeked at, in the
// block the library holds.
int File::peek()
{
    if (!_isOpen)
    {
        return 0;
    }
    if (!fakeCard().answers())
    {
        return (_entry == 0) ? 0 : -1;
    }
    if (entryAt(_entry).isDirectory)
    {
        return 0;
    }
    return (_position < size()) ? (uint8_t)entryAt(_entry).bytes[_position] : -1;
}

int File::read()
{
    if (!_isOpen || !fakeCard().answers() || fakeCard().failReads || _position >= size())
    {
        return -1;
    }
    return (uint8_t)entryAt(_entry).bytes[_position++];
}

// A folder has no bytes to read: its position counts the entries
// openNextFile() has looked at.
int File::read(void *buffer, uint16_t length)
{
    if (!_isOpen)
    {
        return 0;
    }
    if (!fakeCard().answers() || fakeCard().failReads)
    {
        return -1;
    }
    if (entryAt(_entry).isDirectory || _position >= size())
    {
        return 0;
    }

    const uint32_t left = size() - _position;
    const uint16_t count = (left < length) ? (uint16_t)left : length;
    memcpy(buffer, entryAt(_entry).bytes.data() + _position, count);
    _position += count;
    return count;
}

bool File::seek(uint32_t position)
{
    if (!_isOpen || position > size())
    {
        return false;
    }
    _position = position;
    return true;
}

// The entries of a folder are those whose path is its own, a slash and a name
File File::openNextFile()
{
    if (!isDirectory() || !fakeCard().answers())
    {
        return File();
    }

    const std::vector<FakeCardEntry> &entries = fakeCard().entries;
    const std::string prefix = (entryAt(_entry).path == "/") ? "/" : entryAt(_entry).path + "/";

    while (_position < entries.size())
    {
        const std::string &path = entries[_position++].path;
        if (path.size() > prefix.size() && path.compare(0, prefix.size(), prefix) == 0 && path.find('/', prefix.size()) == std::string::npos)
        {
            return File(true, (int)(_position - 1), fakeCard().handle());
        }
    }
    return File();
}
