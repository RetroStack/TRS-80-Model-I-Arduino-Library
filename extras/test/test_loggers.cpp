/*
 * test_loggers.cpp - Native tests for the loggers
 *
 * SerialLogger.cpp, SDCardLogger.cpp and CompositeLogger.cpp are compiled as
 * they are, against stub/Print.h and stub/SD.h. The serial port keeps every
 * byte it is sent while its transmitter is on, and notes the write that would
 * not return while it is off. The clock stands where the test puts it. The card
 * answers nothing until begin() has initialised it, opens only 8.3 names,
 * creates a file opened for writing and opens the root directory for an empty
 * path, as the SD library does. A test can make it refuse a number of mounts.
 *
 * Run with: make -C extras/test
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <type_traits>

// Names a sketch may define as macros before it includes the library
#define INFO 1
#define WARN 2
#define ERR 3
#define DEBUG

#include <Print.h>
#include "check.h"

// Control register B of USART0, which stub/Arduino.h declares with its
// transmitter bit, as the board has it. The port below sets the bit, and
// SerialLogger.cpp and SDCardLogger.cpp read it.
volatile uint8_t UCSR0B = 0;
#define _BV(bit) (1 << (bit))

// The serial port as the AVR core runs it. While the transmitter is on, every
// byte is sent. While it is off, nothing is: the core keeps 64 bytes, one in
// the data register and 63 in its ring, and the write that brings one more
// waits for room that never comes. That write returns here, and is noted. So
// is a flush() while bytes are kept: the core waits for them to be sent.
// availableForWrite() tells the room left in the ring, as the core does.
struct SerialPort : public Print
{
    static const size_t KEPT_SIZE = 64; // Bytes the core keeps for a transmitter that is off

    std::string out;      // Everything sent since the last clear
    std::string kept;     // Bytes written while the transmitter was off, which nothing sends
    bool blocked = false; // A byte came for a full buffer, or a flush() for kept bytes, while the transmitter was off: on the board that call never returns
    int flushes = 0;      // Calls to flush()

    void begin(unsigned long) { UCSR0B |= _BV(TXEN0); }
    void end() { UCSR0B &= static_cast<uint8_t>(~_BV(TXEN0)); }

    // The 63 bytes of the ring, less the kept bytes behind the first, which
    // waits in the data register. A port that sends at once has the ring free.
    int availableForWrite() const
    {
        return static_cast<int>(KEPT_SIZE - (kept.empty() ? 1 : kept.size()));
    }

    void flush() override
    {
        flushes++;
        blocked = blocked || (!(UCSR0B & _BV(TXEN0)) && !kept.empty());
    }

    size_t write(uint8_t c) override
    {
        if (UCSR0B & _BV(TXEN0))
        {
            out += static_cast<char>(c);
            return 1;
        }
        if (kept.size() >= KEPT_SIZE)
        {
            blocked = true;
            return 0;
        }
        kept += static_cast<char>(c);
        return 1;
    }
};

static SerialPort Serial;

static uint32_t clockMs = 0; // What millis() returns

// Defines the millis() that stub/Arduino.h declares
unsigned long millis()
{
    return clockMs;
}

// The two loggers that write to Serial are compiled into this file, below it
// and below the clock
#include "SerialLogger.cpp"
#include "SDCardLogger.cpp"
#include "CompositeLogger.h"
#include "utils.h"

struct FakeCard
{
    bool inserted;                            // A card is in the slot
    bool initialised;                         // begin() has run since the card went in
    bool full;                                // The card takes no more data
    int refusedMounts;                        // Calls to SD.begin() that fail before the card in the slot is mounted
    std::map<std::string, std::string> files; // Content of the files on the card, by path
    std::string openPath;                     // Path of the file that is open, empty when none is
    int begins;                               // Calls to SD.begin()
    int opens;                                // Calls to SD.open()
};

static FakeCard card;

// An empty card in the slot, never mounted, and nothing on the serial port
static void freshCard()
{
    card = FakeCard();
    card.inserted = true;
    Serial.out.clear();
}

// Whether the last name of a path has up to 8 characters and an optional extension of up to 3
static bool is83Name(const std::string &path)
{
    const std::string name = path.substr(path.rfind('/') + 1);
    const size_t dot = name.find('.');
    const size_t base = dot == std::string::npos ? name.size() : dot;
    return base >= 1 && base <= 8 && (dot == std::string::npos || (name.size() - dot >= 2 && name.size() - dot <= 4));
}

SDClass SD;

bool SDClass::begin(uint8_t)
{
    card.begins++;
    card.initialised = card.inserted && card.refusedMounts == 0;
    if (card.refusedMounts > 0)
    {
        card.refusedMounts--;
    }
    return card.initialised;
}

// The card of this test keeps no block cache
uint8_t *SdVolume::cacheClear()
{
    return nullptr;
}

File SDClass::open(const char *filepath, uint8_t mode)
{
    card.opens++;
    const std::string path(filepath);
    const bool isRoot = path.empty() || path == "/";
    if (!card.initialised || (!isRoot && (!is83Name(path) || (card.files.count(path) == 0 && mode != FILE_WRITE))))
    {
        return File(false);
    }

    if (!isRoot)
    {
        card.files.insert(std::make_pair(path, std::string())); // Opening for writing creates the file
    }
    card.openPath = isRoot ? "/" : path;
    return File(true);
}

int File::peek() { return -1; }
bool File::isDirectory() { return _isOpen && card.openPath == "/"; }

size_t File::write(const uint8_t *buffer, size_t size)
{
    if (!_isOpen || !card.initialised || card.full || card.openPath == "/")
    {
        return 0;
    }
    card.files[card.openPath].append(reinterpret_cast<const char *>(buffer), size);
    return size;
}

void File::close()
{
    _isOpen = false;
    card.openPath.clear();
}

// A logger as a sketch may write one: what ILogger requires and nothing more
struct SketchLogger : public ILogger
{
    std::string out; // Every line taken, and everything written

    void _take(char level, const char *fmt, va_list arguments)
    {
        char buffer[400];
        vsnprintf(buffer, sizeof(buffer), fmt, arguments);
        out += std::string(1, level) + ":" + buffer + "\n";
    }

    void info(const char *fmt, ...) override { va_list a; va_start(a, fmt); _take('I', fmt, a); va_end(a); }
    void warn(const char *fmt, ...) override { va_list a; va_start(a, fmt); _take('W', fmt, a); va_end(a); }
    void err(const char *fmt, ...) override { va_list a; va_start(a, fmt); _take('E', fmt, a); va_end(a); }
    void debug(const char *fmt, ...) override { va_list a; va_start(a, fmt); _take('D', fmt, a); va_end(a); }
    using ILogger::info;

    size_t write(uint8_t c) override { return write(&c, 1); }
    size_t write(const uint8_t *buffer, size_t size) override
    {
        out.append(reinterpret_cast<const char *>(buffer), size);
        return size;
    }
};

static const std::string LONGEST(ILogger::LOG_MESSAGE_SIZE - 1, 'm'); // The longest message that is not cut

static void testSerial()
{
    printf("ILogger and SerialLogger\n");
    CHECK(std::has_virtual_destructor<ILogger>::value, "ILogger has a virtual destructor");
    CHECK(ILogger::LOG_MESSAGE_SIZE == 255, "a message is formatted into 255 bytes");
    SketchLogger sketch;
    ILogger &plain = sketch;
    plain.infoF(F("flash %d"), INFO);
    plain.warnF(F("flash %d"), WARN);
    plain.errF(F("flash %d"), ERR);
    plain.debugF(F("flash"));
    plain.info(String("100% plain"));
    plain.infoF(nullptr);
    CHECK(sketch.out == "I:flash 1\nW:flash 2\nE:flash 3\nD:flash\nI:100% plain\n", "a logger that implements the level methods alone gets F() lines and Strings at their level");

    freshCard();
    SerialLogger logger;
    logger.info("value %d", 7);
    logger.warn("%s", "careful");
    logger.errF(F("flash %d"), 2);
    logger.debug("x");
    CHECK(Serial.out == "[INFO] value 7\r\n[WARN] careful\r\n[ERR ] flash 2\r\n[DBUG] x\r\n", "each level has its prefix and ends its line with CR LF");
    Serial.out.clear();
    logger.info("%s", LONGEST.c_str());
    logger.infoF(F("%sxyz"), LONGEST.c_str());
    CHECK(Serial.out == "[INFO] " + LONGEST + "\r\n[INFO] " + LONGEST + "\r\n", "a message of 254 characters arrives whole, also through infoF(), and a longer one is cut there");
    Serial.out.clear();
    logger.warn(String((LONGEST + "xyz").c_str()));
    CHECK(Serial.out == "[WARN] " + LONGEST + "\r\n", "a longer String is cut there as well, at its own level");
    Serial.out.clear();
    CHECK(logger.println("hello") > 0 && Serial.out == "hello\r\n", "println() ends the line with one CR LF");
    logger.println(F("flash"));
    logger.print("a\nb\n\n\rc\r");
    logger.write(static_cast<uint8_t>('\n'));
    CHECK(Serial.out == "hello\r\nflash\r\na\r\nb\r\n\r\n\rc\r\n", "so does a flash string; a line feed alone becomes CR LF, a carriage return alone stays, and CR and LF in separate calls stay one CR LF");
    Serial.out.clear();
    logger.mute();
    logger.info("hidden");
    logger.infoF(F("hidden"));
    CHECK(logger.println("hidden") == 0 && logger.print(F("hidden")) == 0, "println() and print() on a muted logger report nothing written");
    CHECK(logger.write(static_cast<uint8_t>('x')) == 0 && logger.write(reinterpret_cast<const uint8_t *>("xy"), 2) == 0, "and so do both forms of write()");
    CHECK(Serial.out.empty(), "a muted logger sends nothing, through the level methods or the print path");
    logger.unmute();
    logger.println("back");
    logger.info("again");
    CHECK(Serial.out == "back\r\n[INFO] again\r\n", "after unmute() both write again");
}

static void testComposite()
{
    printf("CompositeLogger\n");
    freshCard();
    CompositeLogger composite;
    SerialLogger serial;
    SketchLogger sketch;
    CHECK(!composite.addLogger(nullptr) && !composite.addLogger(&composite), "no logger and the composite itself are refused");
    CHECK(composite.getLoggerCount() == 0 && !composite.hasLogger(&composite), "and the composite is not registered in itself");
    CHECK(composite.addLogger(&serial) && composite.addLogger(&sketch) && !composite.addLogger(&sketch), "a logger is accepted once");
    composite.info("a %d", 1);
    composite.warnF(F("flash %d%%"), 50);
    composite.err("%s", LONGEST.c_str());
    composite.println("text");
    CHECK(Serial.out == "[INFO] a 1\r\n[WARN] flash 50%\r\n[ERR ] " + LONGEST + "\r\ntext\r\n", "a logger of the library gets each line once, whole and formatted once");
    CHECK(sketch.out == "I:a 1\nW:flash 50%\nE:" + LONGEST + "\ntext\r\n", "and so does a logger a sketch wrote");
    Serial.out.clear();
    serial.mute();
    composite.info("quiet");
    composite.errF(F("quiet"));
    composite.println("quiet");
    CHECK(Serial.out.empty(), "a muted logger stays silent when the line comes through a composite");
    CompositeLogger first, second;
    SketchLogger firstSink, secondSink;
    first.addLogger(&firstSink);
    first.addLogger(&second);
    second.addLogger(&first);
    second.addLogger(&secondSink);
    first.info("once");
    second.print("p");
    CHECK(firstSink.out == "I:once\np" && secondSink.out == "I:once\np", "two composites that hold each other pass a line and printed text to every logger once");
}

// A composite whose subclass hands it a formatted line itself
struct DirectComposite : public CompositeLogger
{
    void logDirect(Level level, const char *message) { _logFormatted(level, message); }
};

static void testCompositeFormattedLine()
{
    printf("CompositeLogger::_logFormatted()\n");
    Serial.out.clear();
    SerialLogger serial;
    DirectComposite composite;
    composite.addLogger(&serial);
    composite.logDirect(ILogger::LOGGER_LEVEL_INFO, "passed");
    CHECK(Serial.out == "[INFO] passed\r\n", "a formatted line a subclass hands to the composite reaches its loggers");
    Serial.out.clear();
    composite.mute();
    composite.logDirect(ILogger::LOGGER_LEVEL_ERROR, "muted");
    CHECK(Serial.out.empty(), "not while the composite is muted, as with the other loggers of the library");
    composite.unmute();
    composite.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);
    composite.logDirect(ILogger::LOGGER_LEVEL_INFO, "below");
    composite.logDirect(ILogger::LOGGER_LEVEL_WARN, "at");
    CHECK(Serial.out == "[WARN] at\r\n", "nor below its minimum level; a line at it passes");
    Serial.out.clear();
}

static void testCompositeByReference()
{
    printf("CompositeLogger takes its loggers by reference as well\n");
    CompositeLogger composite;
    SketchLogger first, second;
    CHECK(composite.addLogger(first) && composite.getLoggerCount() == 1 && composite.hasLogger(&first), "a logger added by reference is registered, and found by its pointer");
    CHECK(composite.hasLogger(first) && !composite.hasLogger(second), "hasLogger() by reference finds it, and not one that was never added");
    CHECK(!composite.addLogger(first) && !composite.addLogger(&first) && composite.getLoggerCount() == 1, "it is refused a second time, by reference and by pointer");
    CHECK(composite.addLogger(&second) && !composite.addLogger(second), "a logger added by pointer is refused by reference");
    CHECK(!composite.addLogger(composite) && !composite.hasLogger(composite) && composite.getLoggerCount() == 2, "the composite itself is refused by reference");
    composite.info("line");
    CHECK(first.out == "I:line\n" && second.out == "I:line\n", "both loggers take a line once");
    CHECK(composite.removeLogger(first) && !composite.hasLogger(first) && composite.hasLogger(second) && composite.getLoggerCount() == 1, "removeLogger() by reference removes that logger and leaves the other");
    const ILogger *constFirst = &first;
    const ILogger *constNone = nullptr;
    const ILogger &constSecond = second;
    CHECK(!composite.hasLogger(constFirst) && composite.hasLogger(&constSecond) && !composite.hasLogger(constNone), "hasLogger() takes a const ILogger *, and answers as for the logger itself and for no logger");
    CHECK(composite.hasLogger(constSecond) && !composite.hasLogger(*constFirst), "and a const ILogger &");
    CHECK(!composite.removeLogger(first), "and says so when the logger is not registered");
    composite.info("more");
    CHECK(first.out == "I:line\n" && second.out == "I:line\nI:more\n", "a removed logger takes no further line");

    CompositeLogger full;
    SketchLogger sinks[9];
    bool eightTaken = true;
    for (int i = 0; i < 8; i++)
    {
        eightTaken = eightTaken && full.addLogger(sinks[i]);
    }
    CHECK(eightTaken && !full.addLogger(sinks[8]) && full.getLoggerCount() == 8 && !full.hasLogger(sinks[8]), "a list of eight is full: the ninth logger is refused by reference");
}

// The list of a composite at its ends: no logger, the first, the last, and every place taken
static void testCompositeRegistry()
{
    printf("CompositeLogger removes and clears its loggers\n");
    CompositeLogger composite;
    SketchLogger a, b, c;

    CHECK(!composite.removeLogger(nullptr) && !composite.removeLogger(&a) && !composite.hasLogger(nullptr), "an empty composite has no logger to remove or to find, not even no logger");
    composite.clearLoggers();
    composite.info("nobody");
    CHECK(composite.getLoggerCount() == 0 && composite.println("nobody") == 0, "clearing it changes nothing, and what it is sent goes nowhere");

    composite.addLogger(&a);
    composite.addLogger(&b);
    composite.addLogger(&c);
    CHECK(!composite.removeLogger(nullptr) && !composite.hasLogger(nullptr) && composite.getLoggerCount() == 3, "no logger is neither removed nor found among three");

    CHECK(composite.removeLogger(&b) && composite.getLoggerCount() == 2, "removeLogger() by pointer removes the logger between two others");
    CHECK(composite.hasLogger(&a) && !composite.hasLogger(&b) && composite.hasLogger(&c), "and leaves those two registered");
    CHECK(!composite.removeLogger(&b) && composite.getLoggerCount() == 2, "it says so when the logger is no longer registered");
    composite.info("two");
    CHECK(a.out == "I:two\n" && b.out.empty() && c.out == "I:two\n", "the two that are left take a line once each, the removed one none");

    CHECK(composite.removeLogger(&c) && composite.hasLogger(&a) && composite.getLoggerCount() == 1, "the last logger of the list is removed");
    CHECK(composite.removeLogger(&a) && composite.getLoggerCount() == 0 && !composite.hasLogger(&a), "and so is the only one");

    CHECK(composite.addLogger(&b) && composite.addLogger(&a) && composite.getLoggerCount() == 2, "loggers that were removed are accepted again");
    composite.info("again");
    CHECK(a.out == "I:two\nI:again\n" && b.out == "I:again\n" && c.out == "I:two\n", "and take lines again, once each");

    composite.clearLoggers();
    CHECK(composite.getLoggerCount() == 0 && !composite.hasLogger(&a) && !composite.hasLogger(&b), "clearLoggers() leaves no logger registered");
    composite.warn("cleared");
    CHECK(a.out == "I:two\nI:again\n" && b.out == "I:again\n", "and none of them takes a further line");

    // Every place taken, then freed
    SketchLogger sinks[9];
    bool eightTaken = true;
    for (int i = 0; i < 8; i++)
    {
        eightTaken = eightTaken && composite.addLogger(&sinks[i]);
    }
    CHECK(eightTaken && composite.getLoggerCount() == 8 && !composite.addLogger(&sinks[8]), "a cleared composite takes eight loggers again and refuses the ninth by pointer");
    CHECK(composite.removeLogger(&sinks[0]) && composite.addLogger(&sinks[8]) && composite.getLoggerCount() == 8, "with the first of eight removed the ninth has a place");
    CHECK(composite.removeLogger(&sinks[7]) && composite.addLogger(&sinks[0]) && !composite.addLogger(&sinks[7]), "and so has one more for each further logger removed, and no more");
    composite.err("full");
    bool reached = sinks[7].out.empty();
    for (int i = 0; i < 9; i++)
    {
        reached = reached && (i == 7 || sinks[i].out == "E:full\n");
    }
    CHECK(reached, "a line reaches each of the eight that are registered once, and not the one that is not");
}

// write() with a buffer that is not there or holds nothing, on the three loggers of the library
static void testMissingBuffer()
{
    printf("write() without a buffer\n");
    freshCard();
    CompositeLogger composite;
    SketchLogger sketch;
    SDCardLogger sd;
    SerialLogger serial;
    sd.begin();
    composite.addLogger(&sketch);
    composite.addLogger(&sd);
    std::string &file = card.files["log.txt"];
    const int opens = card.opens;
    const uint8_t *const noBuffer = nullptr;
    const uint8_t *const text = reinterpret_cast<const uint8_t *>("abc");

    CHECK(sd.write(noBuffer, 3) == 0, "SDCardLogger takes nothing from a buffer that is not there");
    sd.flush();
    CHECK(file.empty() && card.opens == opens, "and has nothing to write to the card when it is flushed");
    CHECK(composite.write(noBuffer, 3) == 0 && sketch.out.empty(), "CompositeLogger takes nothing from one either and forwards nothing");
    CHECK(sd.write(text, 0) == 0 && composite.write(text, 0) == 0 && sketch.out.empty(), "a buffer of no size is nothing written on both");
    composite.print("ok\n");
    CHECK(sketch.out == "ok\n" && file == "ok\r\n", "and both write as ever afterwards");

    Serial.out.clear();
    CHECK(serial.write(noBuffer, 3) == 0 && Serial.out.empty(), "SerialLogger takes nothing from a buffer that is not there and sends nothing");
    CHECK(serial.write(text, 0) == 0 && Serial.out.empty(), "nor from a buffer of no size");
    CHECK(serial.write(text, 3) == 3 && serial.print("ok\n") == 4 && Serial.out == "abcok\r\n", "and writes as ever afterwards");
    Serial.out.clear();
}

// What write() reports to its caller, on the three loggers of the library
static void testWriteResults()
{
    printf("What write() returns\n");
    freshCard();
    SerialLogger serial;
    SDCardLogger sd;
    sd.begin();
    SketchLogger sketch;
    CompositeLogger composite;
    const uint8_t *const text = reinterpret_cast<const uint8_t *>("a\nb");
    const uint8_t lineFeed = '\n';

    CHECK(serial.write(text, 3) == 4 && serial.write(lineFeed) == 2, "SerialLogger counts what it sent: a line feed that got its carriage return is 2");
    CHECK(sd.write(text, 3) == 4 && sd.write(lineFeed) == 2, "SDCardLogger counts the same way: the carriage returns it adds are in its result");

    composite.addLogger(&serial);
    CHECK(composite.write(text, 3) == 3, "a CompositeLogger reports what it took from its caller: 3 bytes of a buffer of 3, whatever its logger added");
    CHECK(composite.write(lineFeed) == 1, "and 1 for a single character");
    composite.addLogger(&sd);
    composite.addLogger(&sketch);
    CHECK(composite.write(text, 3) == 3 && composite.write(lineFeed) == 1, "with three loggers that is still 3 and 1, not the sum of what they wrote");
    CHECK(composite.print("ab") == 2 && composite.println("ab") == 4 && composite.print(F("abc")) == 3, "so print() and println() on it return the length of their text");

    CompositeLogger outer;
    outer.addLogger(&composite);
    outer.addLogger(&sketch);
    CHECK(outer.write(text, 3) == 3 && outer.write(lineFeed) == 1, "a composite that holds another one reports the same");

    serial.mute();
    sd.mute();
    CHECK(composite.write(text, 3) == 3 && composite.write(lineFeed) == 1, "one logger that takes the text is enough");
    sketch.mute();
    CHECK(composite.write(text, 3) == 0 && composite.write(lineFeed) == 0, "and nothing is taken when every logger is muted");

    sd.unmute();
    card.inserted = card.initialised = false;
    sd.info("lost");
    CHECK(composite.write(text, 3) == 0 && composite.write(lineFeed) == 0, "nor when the one logger that is not muted has lost its card");
    Serial.out.clear();
}

static const size_t NOT_OFFERED = static_cast<size_t>(-1); // What writeText() and writeChars() return where the call does not compile

// write() of a text, on a class that offers that form as Serial does. The
// argument 0 picks this form wherever its call compiles.
template <typename Target>
static auto writeText(Target &target, const char *text, int) -> decltype(target.write(text))
{
    return target.write(text);
}

// And on a class that does not
template <typename Target>
static size_t writeText(Target &, const char *, long)
{
    return NOT_OFFERED;
}

// write() of a buffer of char with its size, picked the same way
template <typename Target>
static auto writeChars(Target &target, const char *buffer, size_t size, int) -> decltype(target.write(buffer, size))
{
    return target.write(buffer, size);
}

template <typename Target>
static size_t writeChars(Target &, const char *, size_t, long)
{
    return NOT_OFFERED;
}

// The forms of write() a sketch knows from Serial: a text, a buffer of char, and a number as the one byte it is
static void testWriteForms()
{
    printf("write() with a text, a buffer of char and a number\n");
    freshCard();
    SerialLogger serial;
    SDCardLogger sd;
    sd.begin();
    std::string &file = card.files["log.txt"];
    SketchLogger sketch;
    CompositeLogger composite;
    composite.addLogger(&sketch);
    ILogger &plain = sketch;
    const char buffer[] = {'x', 'y', 'z'};

    CHECK(writeText(serial, "abc", 0) == 3 && Serial.out == "abc", "write(\"abc\") on a SerialLogger writes the three characters, as it does on Serial");
    CHECK(writeText(sd, "abc\n", 0) == 5 && file == "abc\r\n", "on an SDCardLogger it puts the text into the file");
    CHECK(writeText(composite, "abc", 0) == 3 && sketch.out == "abc", "on a CompositeLogger it reaches the registered loggers");
    sketch.out.clear();
    CHECK(writeText(plain, "abc", 0) == 3 && sketch.out == "abc", "and through an ILogger & it reaches a logger a sketch wrote");

    Serial.out.clear();
    file.clear();
    sketch.out.clear();
    CHECK(writeChars(serial, buffer, 2, 0) == 2 && Serial.out == "xy", "write(buffer, 2) with a buffer of char writes two characters on a SerialLogger");
    CHECK(writeChars(sd, buffer, 3, 0) == 3 && writeText(sd, "\n", 0) == 2 && file == "xyz\r\n", "three, and the line end that sends them to the card, on an SDCardLogger");
    CHECK(writeChars(composite, buffer, 3, 0) == 3 && writeChars(plain, buffer, 1, 0) == 1 && sketch.out == "xyzx", "and the same on a CompositeLogger and through an ILogger &");

    Serial.out.clear();
    CHECK(serial.write(0) == 1 && Serial.out == std::string(1, '\0'), "write(0) is one byte of the value 0, not a text that is not there");
    Serial.out.clear();
    const uint8_t byte = 'F';
    CHECK(serial.write('a') == 1 && serial.write(66) == 1 && serial.write(0x143u) == 1 && serial.write(68L) == 1 && serial.write(0x10045UL) == 1 && serial.write(byte) == 1 && Serial.out == "aBCDEF",
          "a character and a number of every integer type are one byte each, the low byte of a wider number");
    sketch.out.clear();
    CHECK(composite.write(0) == 1 && composite.write('a') == 1 && plain.write(66) == 1 && plain.write(0x143u) == 1 && sketch.out == std::string("\0aBC", 4), "also on a CompositeLogger and through an ILogger &");
    file.clear();
    CHECK(sd.write('a') == 1 && sd.write(10) == 2 && file == "a\r\n", "and on an SDCardLogger, where the number 10 is the line feed that ends the line");

    Serial.out.clear();
    sketch.out.clear();
    serial.mute();
    composite.mute();
    CHECK(writeText(serial, "abc", 0) == 0 && writeChars(serial, buffer, 3, 0) == 0 && serial.write(65) == 0 && Serial.out.empty(), "a muted SerialLogger takes none of these forms");
    CHECK(writeText(composite, "abc", 0) == 0 && writeChars(composite, buffer, 3, 0) == 0 && composite.write(65) == 0 && sketch.out.empty(), "nor does a muted CompositeLogger");
}

// write() with a buffer of more bytes than 16 bits count, which a host can hand over
static void testSerialLongBuffer()
{
    printf("SerialLogger::write() with more than 65535 bytes\n");
    SerialLogger logger;
    std::string text(70000, 'x');
    std::string expected;
    for (size_t i = 0; i < text.size(); i++)
    {
        if (i % 100 == 99)
        {
            text[i] = '\n';
            expected += '\r';
        }
        expected += text[i];
    }

    Serial.out.clear();
    const size_t written = logger.write(reinterpret_cast<const uint8_t *>(text.data()), text.size());
    CHECK(written == 70700, "70000 bytes with 700 line feeds among them are 70700 bytes written");
    CHECK(Serial.out == expected, "each byte is sent once and in its place, each line feed as CR LF");
    Serial.out.clear();
}

// The helpers that lay a log line out, with the widest values their arguments hold
static void testLogLineLimits()
{
    printf("logLineIndent and logRowLength at the ends of their ranges\n");

    CHECK(logLineIndent(510, 255) == 255 && logLineIndent(65535, 255) == 255, "the longest prefix is the indent in a row twice as wide, and in the widest row");
    CHECK(logLineIndent(509, 255) == 2 && logLineIndent(256, 255) == 2, "a column less than twice its width, down to a single column behind it, is indented by 2");
    CHECK(logLineIndent(255, 255) == 0 && logLineIndent(254, 255) == 0, "a row the longest prefix fills, or does not fit, has no indent");
    CHECK(logLineIndent(400, 200) == 200 && logLineIndent(399, 200) == 2, "twice a prefix of 200 is 400 columns, not the 144 that 8 bits leave of it");
    CHECK(logLineIndent(65535, 0) == 0 && logLineIndent(1, 0) == 0 && logLineIndent(0, 0) == 0, "without a prefix there is nothing to indent by, whatever the row");

    const std::string longText(300, 'x');
    CHECK(logRowLength(longText.c_str(), 255) == 255 && logRowLength(longText.c_str(), 256) == 256, "a row of 255 or of 256 columns takes that many characters: the count is not cut to 8 bits");
    CHECK(logRowLength(longText.c_str(), 65535) == 300 && logRowLength("", 65535) == 0 && logRowLength("", 0) == 0, "the widest row takes a text whole, and no row takes anything of an empty text");
    CHECK(logRowLength("\n", 0) == 1 && logRowLength("\r\n", 0) == 2, "a row without a column still takes a line end");
}

// The rows of a console one log line takes, as LoggerScreen prints it
static void testLogLineRows()
{
    printf("logLineRows\n");

    // 53 columns behind a prefix of 16, "00:00:00 [INFO] ", as on 320x240
    const std::string row(37, 'x');
    CHECK(logLineRows("Entry 1", 53, 16, 4) == 1 && logLineRows(row.c_str(), 53, 16, 4) == 1, "a message that fits behind the prefix takes one row, also to the last column");
    CHECK(logLineRows((row + "y").c_str(), 53, 16, 4) == 2, "a character more takes a second row");
    CHECK(logLineRows(std::string(80, 'x').c_str(), 53, 16, 4) == 3, "80 characters take three rows of 37 behind the indent of 16");
    CHECK(logLineRows("a\nb", 53, 16, 4) == 2 && logLineRows("a\n", 53, 16, 4) == 2, "a line feed starts a row, also at the end of the message");
    CHECK(logLineRows("", 53, 16, 4) == 1 && logLineRows(nullptr, 53, 16, 4) == 1, "an empty message, or none, still takes the row of its prefix");
    CHECK(logLineRows("abcd", 20, 16, 4) == 1 && logLineRows("abcde", 20, 16, 4) == 2 && logLineRows(std::string(23, 'x').c_str(), 20, 16, 4) == 3,
          "where the prefix takes more than half the row, the rows after the first are indented by 2: 4 columns, then 18 a row");
    CHECK(logLineRows("Hi", 10, 16, 4) == 2, "a prefix wider than the row is wrapped by the console with the message: 18 characters on rows of 10");
    CHECK(logLineRows("a\tb", 53, 16, 4) == 1, "a message with a tab is laid out as the console wraps it");
    CHECK(logLineRows((std::string(36, 'x') + "\tb").c_str(), 53, 16, 4) == 2, "a tab whose stop lies past the row moves on to the next row");
    CHECK(logLineRows(std::string(600, 'x').c_str(), 255, 200, 4) == 4, "lengths and columns past 8 bits are not cut: 600 characters take 55 columns behind a prefix of 200, then 253 behind the indent of 2, twice, and 39");
}

static void testLoggerInUse()
{
    printf("The logger an object of the hardware layer logs to\n");
    SketchLogger own, shared;
    CHECK(loggerInUse(&own, &shared) == &own, "its own logger wins over the one of Model1");
    CHECK(loggerInUse(nullptr, &shared) == &shared, "without its own it logs to the one of Model1");
    CHECK(loggerInUse(&own, nullptr) == &own, "its own logger is used when Model1 has none");
    CHECK(loggerInUse(nullptr, nullptr) == nullptr, "with neither there is no logger");
}

static void testNullSafeLogging()
{
    printf("logInfoF(), logWarnF(), logErrF() and logDebugF(), for a logger pointer that may be nullptr\n");
    const unsigned formatted = flashFormatCount();
    ILogger *none = nullptr;
    ILogger::logDebugF(none, F("nobody %d"), 1);
    ILogger::logInfoF(none, F("nobody %d"), 2);
    ILogger::logWarnF(none, F("nobody %d"), 3);
    ILogger::logErrF(none, F("nobody %d"), 4);
    ILogger::logErrF(loggerInUse(nullptr, nullptr), F("nobody"));
    CHECK(flashFormatCount() == formatted, "without a logger nothing is logged and nothing is formatted");

    SketchLogger sketch, direct;
    const ILogger *setOne = &sketch;
    CHECK(!ILogger::isSet(nullptr) && ILogger::isSet(setOne) && ILogger::isSet(&direct), "isSet() is false for no logger and true for a logger, once one is made");
    ILogger::logDebugF(&sketch, F("d %d"), 1);
    ILogger::logInfoF(&sketch, F("i %s"), "two");
    ILogger::logWarnF(&sketch, F("w 0x%04X %u"), 0x3C00u, 65535u);
    ILogger::logErrF(&sketch, F("e"));
    direct.debugF(F("d %d"), 1);
    direct.infoF(F("i %s"), "two");
    direct.warnF(F("w 0x%04X %u"), 0x3C00u, 65535u);
    direct.errF(F("e"));
    CHECK(sketch.out == "D:d 1\nI:i two\nW:w 0x3C00 65535\nE:e\n", "with a logger each logs a line of its level, arguments included");
    CHECK(sketch.out == direct.out && flashFormatCount() == formatted + 8, "which is the line debugF(), infoF(), warnF() and errF() log, formatted once");

    uint8_t narrow = 200;
    uint16_t wide = 40000;
    char text[] = "text";
    sketch.out.clear();
    direct.out.clear();
    ILogger::logInfoF(&sketch, F("%d %u %s %lu"), narrow, wide, text, 70000ul);
    direct.infoF(F("%d %u %s %lu"), narrow, wide, text, 70000ul);
    CHECK(sketch.out == "I:200 40000 text 70000\n" && sketch.out == direct.out, "narrow, unsigned, array and long arguments arrive as they do in a direct call");

    SketchLogger own, shared;
    ILogger::logWarnF(loggerInUse(&own, &shared), F("own"));
    ILogger::logWarnF(loggerInUse(nullptr, &shared), F("shared"));
    CHECK(own.out == "W:own\n" && shared.out == "W:shared\n", "they log to the logger an object of the hardware layer has in use");

    const unsigned before = flashFormatCount();
    sketch.out.clear();
    sketch.mute();
    ILogger::logErrF(&sketch, F("muted %d"), 1);
    sketch.unmute();
    sketch.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);
    ILogger::logDebugF(&sketch, F("below %d"), 2);
    ILogger::logInfoF(&sketch, F("below %d"), 3);
    CHECK(flashFormatCount() == before && sketch.out.empty(), "a line the logger drops, muted or below its minimum level, is not formatted");
    ILogger::logWarnF(&sketch, F("at %d"), 4);
    CHECK(flashFormatCount() == before + 1 && sketch.out == "W:at 4\n", "one at its minimum level is");
}

// Log one line of a level through the helper of that level
static void logOneLine(ILogger *logger, ILogger::Level level)
{
    switch (level)
    {
    case ILogger::LOGGER_LEVEL_DEBUG:
        ILogger::logDebugF(logger, F("m"));
        break;
    case ILogger::LOGGER_LEVEL_INFO:
        ILogger::logInfoF(logger, F("m"));
        break;
    case ILogger::LOGGER_LEVEL_WARN:
        ILogger::logWarnF(logger, F("m"));
        break;
    case ILogger::LOGGER_LEVEL_ERROR:
        ILogger::logErrF(logger, F("m"));
        break;
    }
}

// Whether a line of a level would be logged, asked of a logger pointer that
// may be nullptr, as a caller does before it works out a slow argument
static void testAccepts()
{
    printf("ILogger::accepts(), for a logger pointer that may be nullptr\n");
    const ILogger *none = nullptr;
    bool noneTakes = false;
    for (int level = 0; level < 4; level++)
    {
        noneTakes = noneTakes || ILogger::accepts(none, static_cast<ILogger::Level>(level));
    }
    CHECK(!noneTakes && !ILogger::accepts(nullptr, ILogger::LOGGER_LEVEL_ERROR), "no logger takes a line of any level");

    SketchLogger sketch;
    const ILogger *held = &sketch;
    bool fromMinimum = true, asLogged = true;
    for (int minimum = 0; minimum < 4; minimum++)
    {
        sketch.setMinimumLevel(static_cast<ILogger::Level>(minimum));
        for (int level = 0; level < 4; level++)
        {
            const ILogger::Level asked = static_cast<ILogger::Level>(level);
            fromMinimum = fromMinimum && ILogger::accepts(held, asked) == (level >= minimum);
            sketch.out.clear();
            logOneLine(&sketch, asked);
            asLogged = asLogged && ILogger::accepts(held, asked) == !sketch.out.empty();
        }
    }
    CHECK(fromMinimum, "a logger takes the levels from its minimum level up, and none below it");
    CHECK(asLogged, "which are the levels whose lines it logs");

    sketch.setMinimumLevel(ILogger::LOGGER_LEVEL_DEBUG);
    sketch.mute();
    bool mutedTakes = false;
    for (int level = 0; level < 4; level++)
    {
        mutedTakes = mutedTakes || ILogger::accepts(held, static_cast<ILogger::Level>(level));
    }
    CHECK(!mutedTakes, "a muted logger takes no level, errors included");
    sketch.unmute();
    CHECK(ILogger::accepts(held, ILogger::LOGGER_LEVEL_DEBUG), "and takes them again after unmute()");

    CompositeLogger composite;
    SketchLogger inside;
    composite.addLogger(&inside);
    inside.mute();
    composite.err("dropped");
    CHECK(ILogger::accepts(&composite, ILogger::LOGGER_LEVEL_DEBUG) && inside.out.empty(), "a composite takes a line by its own mute and minimum level, though every logger in it drops the line");
    composite.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);
    CHECK(!ILogger::accepts(&composite, ILogger::LOGGER_LEVEL_INFO) && ILogger::accepts(&composite, ILogger::LOGGER_LEVEL_WARN), "and drops the levels below its own minimum level");
    composite.mute();
    CHECK(!ILogger::accepts(&composite, ILogger::LOGGER_LEVEL_ERROR), "and every level while it is muted");
}

// A String that could not be allocated hands out a null c_str(); the String
// forms log it as an empty message. A null format logs nothing, as it does in
// the F() forms. The format is passed with an argument, so that the compiler
// takes it for a format that a variable holds, as in a sketch.
static void testNullTexts()
{
    printf("a String that could not be allocated, and a null format\n");
    const char *noFormat = nullptr;

    SketchLogger sketch;
    ILogger &plain = sketch;
    plain.info(String::invalid());
    plain.warn(String::invalid());
    plain.err(String::invalid());
    plain.debug(String::invalid());
    CHECK(sketch.out == "I:\nW:\nE:\nD:\n", "the String forms of ILogger log a String that could not be allocated as an empty message, at its level");

    Serial.out.clear();
    SerialLogger serial;
    serial.info(String::invalid());
    serial.err(String::invalid());
    CHECK(Serial.out == "[INFO] \r\n[ERR ] \r\n", "a SerialLogger writes it as a line without a message");

    freshCard();
    SDCardLogger sd;
    sd.begin();
    std::string &file = card.files["log.txt"];
    sd.warn(String::invalid());
    CHECK(file == "[WARN] \r\n", "and so does an SDCardLogger");

    Serial.out.clear();
    serial.info(noFormat, 0);
    serial.warn(noFormat, 0);
    serial.err(noFormat, 0);
    serial.debug(noFormat, 0);
    CHECK(Serial.out.empty(), "a null format logs nothing on a SerialLogger");

    file.clear();
    const int opens = card.opens;
    sd.info(noFormat, 0);
    sd.debug(noFormat, 0);
    CHECK(file.empty() && card.opens == opens, "nor on an SDCardLogger, which leaves the card alone");

    CompositeLogger composite;
    composite.addLogger(&serial);
    composite.addLogger(&sketch);
    sketch.out.clear();
    composite.info(noFormat, 0);
    composite.err(noFormat, 0);
    CHECK(Serial.out.empty() && sketch.out.empty(), "nor on a CompositeLogger, which passes nothing on");
}

static void testSDBegin()
{
    printf("SDCardLogger begin() and file name\n");
    freshCard();
    SDCardLogger standard;
    CHECK(standard.begin() && card.files.count("log.txt") == 1, "begin() succeeds with a card and has opened log.txt for writing, which creates it");
    CHECK(card.openPath.empty() && Serial.out.empty(), "the file is closed again and nothing is said on the serial port");
    freshCard();
    card.inserted = false;
    CHECK(!standard.begin() && Serial.out == "[ERR ] SDCardLogger: begin(): cannot mount the SD card (no card)\r\n", "begin() fails without a card, and says so in one error line on the serial port");
    freshCard();
    SDCardLogger longName("system_log.txt"), noName(""), nullName(nullptr), root("/");
    CHECK(!longName.begin() && Serial.out == "[ERR ] SDCardLogger: begin(): cannot open system_log.txt for writing (8.3 names only, in a folder that exists)\r\n", "begin() fails for a name the SD library cannot open, and names it");
    Serial.out.clear();
    CHECK(!noName.begin() && !nullName.begin() && !root.begin(), "and for an empty or missing name and for a directory, which the SD library does open");
    CHECK(Serial.out == "[ERR ] SDCardLogger: begin(): the file name is missing or longer than 31 characters\r\n"
                        "[ERR ] SDCardLogger: begin(): the file name is missing or longer than 31 characters\r\n"
                        "[ERR ] SDCardLogger: begin(): cannot open / for writing (8.3 names only, in a folder that exists)\r\n",
          "each of them says why, once");
    Serial.out.clear();
    nullName.info("dropped");
    CHECK(card.files.empty() && Serial.out.empty(), "nothing is created, and a line that is dropped afterwards says nothing more");
    SDCardLogger inFolders("/LOGS/2024/NOVEMBER/SESSION.TXT"), tooLong("/LOGS/2024/NOVEMBER/SESSIONS.TXT");
    CHECK(inFolders.begin() && card.files.count("/LOGS/2024/NOVEMBER/SESSION.TXT") == 1, "a path of 31 characters is opened");
    CHECK(!tooLong.begin() && card.files.size() == 1 && Serial.out == "[ERR ] SDCardLogger: begin(): the file name is missing or longer than 31 characters\r\n", "one of 32 characters is more than the logger keeps: begin() fails, creates nothing and says that the name is too long");
    freshCard();
    char name[13] = "first.txt";
    SDCardLogger owner(name);
    strcpy(name, "other.txt");
    owner.begin();
    owner.info("kept");
    CHECK(card.files["first.txt"] == "[INFO] kept\r\n" && card.files.count("other.txt") == 0, "the logger writes to the file named at construction, whatever the caller's buffer holds later");
    freshCard();
    SDCardLogger fromString(String("run1.txt"));
    fromString.begin();
    fromString.info("kept");
    CHECK(card.files["run1.txt"] == "[INFO] kept\r\n", "a name given as a String is kept as well, after the String it came from is gone");
}

static void testSDLines()
{
    printf("SDCardLogger lines and print path\n");
    freshCard();
    SDCardLogger logger;
    logger.begin();
    std::string &file = card.files["log.txt"];
    int opens = card.opens;
    logger.info("value %d", 7);
    logger.errF(F("%s"), LONGEST.c_str());
    CHECK(file == "[INFO] value 7\r\n[ERR ] " + LONGEST + "\r\n", "a line has its prefix, ends with CR LF and takes a message of 254 characters whole");
    CHECK(card.opens == opens + 2 && card.openPath.empty(), "each line opens the file once and closes it");
    file.clear();
    opens = card.opens;
    logger.println(F("hello"));
    CHECK(file == "hello\r\n" && card.opens == opens + 1, "println() of a flash string is one line with one CR LF and one open, not one per character");
    logger.print("a\nb\r\nc");
    CHECK(file == "hello\r\na\r\nb\r\n" && card.opens == opens + 3, "a line feed alone becomes CR LF, a CR LF stays one, and each finished line is one open");
    logger.flush();
    logger.flush();
    CHECK(file == "hello\r\na\r\nb\r\nc" && card.opens == opens + 4, "flush() writes the line that has not ended, once");
    file.clear();
    opens = card.opens;
    logger.print(F("partial "));
    logger.info("line");
    CHECK(file == "partial [INFO] line\r\n" && card.opens == opens + 1, "a log line goes behind the text that was waiting, with one open for both");
    file.clear();
    opens = card.opens;
    logger.print(std::string(300, 'w').c_str());
    logger.flush();
    CHECK(file == std::string(300, 'w') && card.opens - opens <= 10, "a line longer than the logger holds back arrives whole, in a few pieces");
    file.clear();
    opens = card.opens;
    logger.mute();
    logger.info("hidden");
    logger.flush();
    CHECK(logger.println("hidden") == 0 && logger.print(F("hidden")) == 0 && file.empty() && card.opens == opens, "println() and print() on a muted logger report nothing written and leave the card alone");
    logger.unmute();
    logger.println("back");
    CHECK(file == "back\r\n", "after unmute() it writes again");
}

// A message that holds line ends of its own, on the two loggers that write lines
static void testLineEndsInMessages()
{
    printf("Line ends inside a log message\n");
    freshCard();
    SerialLogger serial;
    SDCardLogger sd;
    sd.begin();
    std::string &file = card.files["log.txt"];

    serial.info("a\nb");
    sd.info("a\nb");
    CHECK(Serial.out == "[INFO] a\r\nb\r\n", "SerialLogger writes a line feed inside a message as CR LF, as its print path does");
    CHECK(file == "[INFO] a\r\nb\r\n", "and so does SDCardLogger");

    Serial.out.clear();
    file.clear();
    const int opens = card.opens;
    serial.warnF(F("a\r\nb\n\nc\rd\n"));
    sd.warnF(F("a\r\nb\n\nc\rd\n"));
    CHECK(Serial.out == "[WARN] a\r\nb\r\n\r\nc\rd\r\n\r\n", "a CR LF in a message stays one, every line feed alone gets its carriage return, and a carriage return alone stays");
    CHECK(file == "[WARN] a\r\nb\r\n\r\nc\rd\r\n\r\n" && card.opens == opens + 1, "the same in the file, still with one open for the line");

    Serial.out.clear();
    file.clear();
    serial.print("x\r");
    serial.err("\ny");
    sd.print("x\r");
    sd.err("\ny");
    CHECK(Serial.out == "x\r[ERR ] \r\ny\r\n", "a carriage return printed in front of a line does not count for the line feed its message starts with");
    CHECK(file == "x\r[ERR ] \r\ny\r\n", "nor does it in the file");

    Serial.out.clear();
    file.clear();
    serial.debug("z\r");
    serial.print("\n");
    sd.debug("z\r");
    sd.print("\n");
    CHECK(Serial.out == "[DBUG] z\r\r\n\r\n" && file == "[DBUG] z\r\r\n\r\n", "a message that ends in a carriage return keeps it in front of its line end, and a line feed printed next is a line of its own");

    Serial.out.clear();
    file.clear();
    CompositeLogger composite;
    composite.addLogger(&serial);
    composite.addLogger(&sd);
    clockMs = 5000;
    serial.setTimestampEnabled(true);
    composite.infoF(F("%s\n%d"), "one", 2);
    serial.setTimestampEnabled(false);
    clockMs = 0;
    CHECK(Serial.out == "00:00:05 [INFO] one\r\n2\r\n" && file == "[INFO] one\r\n2\r\n", "a line that comes through a composite, with or without a timestamp, is written the same way");
}

static void testSDFailures()
{
    printf("SDCardLogger without its card\n");
    freshCard();
    SDCardLogger logger;
    logger.begin();
    logger.info("before");
    card.inserted = card.initialised = false;
    int opens = card.opens;
    logger.info("lost");
    CHECK(card.opens == opens + 1 && Serial.out == "[ERR ] SDCardLogger: cannot open log.txt for writing (8.3 names only, in a folder that exists); no more lines are written until begin() succeeds\r\n", "the first line after the card went tries the card and reports the failure");
    for (int i = 0; i < 5; i++)
    {
        logger.info("lost %d", i);
        logger.print(F("lost\n"));
    }
    CHECK(logger.println("lost") == 0, "from then on the print path reports nothing written");
    CHECK(card.opens == opens + 1 && card.begins == 1 && Serial.out == "[ERR ] SDCardLogger: cannot open log.txt for writing (8.3 names only, in a folder that exists); no more lines are written until begin() succeeds\r\n", "later lines do not touch the card and say nothing more");
    card.inserted = true;
    logger.info("still lost");
    CHECK(card.opens == opens + 1, "the card being back changes nothing by itself");
    CHECK(logger.begin(), "begin() succeeds on the card that is back");
    logger.info("after");
    CHECK(card.files["log.txt"] == "[INFO] before\r\n[INFO] after\r\n", "and lines are written again, without the lost ones");
    Serial.out.clear();
    card.full = true;
    logger.info("lost");
    opens = card.opens;
    logger.info("lost");
    CHECK(Serial.out == "[ERR ] SDCardLogger: write to log.txt failed; no more lines are written until begin() succeeds\r\n" && card.opens == opens && card.openPath.empty(), "a write the card refuses is reported once, the file is closed and the card is left alone");

    freshCard();
    SDCardLogger midway;
    midway.begin();
    card.full = true;
    CHECK(midway.write(reinterpret_cast<const uint8_t *>("ab\ncd"), 5) == 4, "a line the card refuses in the middle of a write() ends the call: it returns the a, b, CR and LF taken up to there");
    card.full = false;
    midway.begin();
    midway.info("x");
    CHECK(card.files["log.txt"] == "[INFO] x\r\n", "the text behind the failure is dropped, not written in front of the first line after the next begin()");
    card.full = true;
    CHECK(midway.print(std::string(70, 'l').c_str()) == 64, "so is the text behind 64 held characters whose write the card refuses: the 65th is neither kept nor counted");
    card.full = false;
    midway.begin();
    midway.info("y");
    CHECK(card.files["log.txt"] == "[INFO] x\r\n[INFO] y\r\n", "and nothing of it reaches the file after the next begin()");
    Serial.out.clear();
}

// isFailed(): how a sketch learns that its log has stopped
static void testSDIsFailed()
{
    printf("SDCardLogger::isFailed()\n");
    freshCard();
    SDCardLogger logger;
    const SDCardLogger &asked = logger;
    CHECK(!asked.isFailed(), "a logger whose begin() was never called has not failed");
    CHECK(logger.begin() && !asked.isFailed(), "nor has one whose begin() succeeded");
    logger.info("kept");
    CHECK(!asked.isFailed() && card.files["log.txt"] == "[INFO] kept\r\n", "nor one that writes its lines");

    card.full = true;
    logger.info("lost");
    CHECK(asked.isFailed(), "it has failed once the card refuses a write");
    card.full = false;
    logger.info("lost");
    logger.println("lost");
    CHECK(asked.isFailed() && card.files["log.txt"] == "[INFO] kept\r\n", "and stays failed while it drops its lines, also when the card would take them again");
    CHECK(logger.begin() && !asked.isFailed(), "a begin() that succeeds ends that");
    logger.info("again");
    CHECK(!asked.isFailed() && card.files["log.txt"] == "[INFO] kept\r\n[INFO] again\r\n", "and the logger writes again");

    card.inserted = card.initialised = false;
    logger.print("text\n");
    CHECK(asked.isFailed(), "printed text whose file cannot be opened makes it failed as well");
    CHECK(!logger.begin() && asked.isFailed(), "a begin() that fails leaves it failed");
    card.inserted = true;
    CHECK(logger.begin() && !asked.isFailed(), "until one succeeds on the card that is back");

    card.full = true;
    logger.mute();
    logger.info("muted");
    logger.println("muted");
    CHECK(!asked.isFailed(), "a muted logger leaves the card alone and so does not fail on it");
    logger.unmute();
    card.full = false;

    SDCardLogger noName(""), tooLong("/LOGS/2024/NOVEMBER/SESSIONS.TXT"), unopenable("system_log.txt");
    CHECK(noName.isFailed() && tooLong.isFailed(), "a logger without a name it can keep has failed from the start");
    CHECK(!unopenable.isFailed() && !unopenable.begin() && unopenable.isFailed(), "one whose name the card does not open fails with its begin()");

    // Where nothing is reported, isFailed() is all a sketch has
    Serial.end();
    freshCard();
    card.inserted = false;
    SDCardLogger silent;
    CHECK(!silent.begin() && silent.isFailed() && Serial.kept.empty() && !Serial.blocked, "in a sketch that has not started Serial a failed begin() is not reported, and isFailed() tells");
    card.inserted = true;
    const bool begun = silent.begin();
    card.full = true;
    silent.info("lost");
    CHECK(begun && silent.isFailed() && Serial.kept.empty() && !Serial.blocked, "and so it does for a write that fails later");
    Serial.begin(115200);
    Serial.out.clear();
}

// The failure report in a sketch that has not started Serial, where the port keeps 64 bytes and sends none
static void testSDWithoutSerial()
{
    printf("SDCardLogger while Serial does not transmit\n");
    freshCard();
    Serial.end();
    card.inserted = false;
    SDCardLogger logger;
    CHECK(!logger.begin(), "begin() without a card fails as it does with Serial started");
    CHECK(!Serial.blocked, "and returns: the 66 bytes of its report are more than the port keeps, and the write behind the 64th would never return");
    CHECK(Serial.kept.empty() && Serial.out.empty(), "it writes nothing to a port whose transmitter is off");

    Serial.kept.clear();
    Serial.blocked = false;
    freshCard();
    SDCardLogger unopenable("system_log.txt"), unnamed("");
    CHECK(!unopenable.begin() && !unnamed.begin() && Serial.kept.empty() && !Serial.blocked, "the name and file checks of begin() fail without a word as well");

    // Reports that fit the port one by one and fill it together
    Serial.kept.clear();
    Serial.blocked = false;
    freshCard();
    bool begun = true;
    int opens = 0;
    for (int run = 0; run < 3; run++)
    {
        card.full = false;
        begun = begun && logger.begin();
        card.full = true;
        logger.info("lost");
        opens = card.opens;
        logger.info("lost");
    }
    CHECK(begun && card.opens == opens && card.files["log.txt"].empty(), "a write the card refuses still stops the logger, which leaves the card alone from then on");
    CHECK(Serial.kept.empty() && !Serial.blocked, "and three such failures in a row say nothing and return, where their reports of 46 bytes each would have filled the port");
    card.full = false;
    begun = logger.begin();
    card.inserted = card.initialised = false;
    opens = card.opens;
    logger.info("lost");
    CHECK(begun && card.opens == opens + 1 && Serial.kept.empty() && !Serial.blocked, "a file that cannot be opened because the card has gone is not reported either");

    Serial.kept.clear();
    Serial.blocked = false;
    Serial.begin(115200);
    CHECK(!logger.begin() && Serial.out == "[ERR ] SDCardLogger: begin(): cannot mount the SD card (no card)\r\n", "once the sketch has started Serial, begin() reports again");
    Serial.out.clear();
    card.inserted = true;
    logger.begin();
    card.full = true;
    logger.info("lost");
    CHECK(Serial.out == "[ERR ] SDCardLogger: write to log.txt failed; no more lines are written until begin() succeeds\r\n" && Serial.kept.empty(), "and so does a write that fails");
    Serial.end();
    logger.begin();
    logger.info("lost");
    CHECK(Serial.out == "[ERR ] SDCardLogger: write to log.txt failed; no more lines are written until begin() succeeds\r\n" && Serial.kept.empty() && !Serial.blocked, "after Serial.end() the port is left alone again");
    Serial.begin(115200);
    Serial.out.clear();
}

static int cardProbes = 0; // Times the card was asked below the file system

// A card that answers the first command and gives up after it
static uint8_t faultyCard(uint8_t)
{
    cardProbes++;
    return 0x08;
}

// A card that answers as a card has to
static uint8_t workingCard(uint8_t)
{
    cardProbes++;
    return 0;
}

static void testSDStatus()
{
    printf("SDCardLogger and the status of the card\n");
    const auto text = [](SDCardStatus status) { return std::string(reinterpret_cast<const char *>(SDCard.getStatusText(status))); };
    CHECK(text(SD_CARD_STATUS_OK) == "card mounted" && text(SD_CARD_STATUS_NO_CARD) == "no card" && text(SD_CARD_STATUS_CARD_ERROR) == "card error" && text(SD_CARD_STATUS_NO_FAT_VOLUME) == "no FAT volume",
          "the four states of the card have a text each");

    SDCardLogger logger;
    freshCard();
    card.inserted = false;
    cardProbes = 0;
    sd2CardAnswer() = faultyCard;
    CHECK(!logger.begin() && Serial.out == "[ERR ] SDCardLogger: begin(): cannot mount the SD card (card error)\r\n" && cardProbes == 1, "begin() on a card that gives up asks the card once and says card error");
    Serial.out.clear();
    cardProbes = 0;
    sd2CardAnswer() = workingCard;
    CHECK(!logger.begin() && Serial.out == "[ERR ] SDCardLogger: begin(): cannot mount the SD card (no FAT volume)\r\n" && cardProbes == 1, "on a card that answers and holds no volume it says no FAT volume");

    // A card that is mounted at the second attempt, which is the one the question for the status makes
    freshCard();
    card.refusedMounts = 1;
    cardProbes = 0;
    CHECK(logger.begin(), "begin() succeeds on a card that the question why the first mount failed has mounted");
    CHECK(Serial.out.empty() && card.begins == 2 && cardProbes == 1 && card.files.count("log.txt") == 1, "it says nothing, has asked the card once and has opened the file after the second mount");
    logger.info("kept");
    CHECK(card.files["log.txt"] == "[INFO] kept\r\n", "and the logger writes to it");
    freshCard();
    card.refusedMounts = 1;
    SDCardLogger unopenable("system_log.txt"), unnamed("");
    const bool unopenableRefused = !unopenable.begin();
    card.refusedMounts = 1;
    CHECK(unopenableRefused && !unnamed.begin() && card.begins == 4 && card.files.empty(), "the file checks follow such a mount: a name the card does not open and a missing name are refused");
    CHECK(Serial.out == "[ERR ] SDCardLogger: begin(): cannot open system_log.txt for writing (8.3 names only, in a folder that exists)\r\n"
                        "[ERR ] SDCardLogger: begin(): the file name is missing or longer than 31 characters\r\n",
          "each with the line of its own check, and none says that the card cannot be mounted");
    freshCard();
    card.refusedMounts = 3;
    cardProbes = 0;
    CHECK(!logger.begin() && Serial.out == "[ERR ] SDCardLogger: begin(): cannot mount the SD card (no FAT volume)\r\n" && card.begins == 3 && cardProbes == 1, "a card that is not mounted at the third attempt either, made after the block cache was emptied, fails begin() as before, with the reason");
    logger.info("dropped");
    CHECK(card.files.empty() && card.begins == 3, "and the logger drops its lines without trying the card again");

    freshCard();
    cardProbes = 0;
    CHECK(logger.begin() && cardProbes == 0 && Serial.out.empty(), "a begin() that succeeds does not ask the card and says nothing");
    card.inserted = card.initialised = false;
    logger.info("lost");
    logger.println("lost");
    logger.info("lost");
    CHECK(cardProbes == 0 && Serial.out == "[ERR ] SDCardLogger: cannot open log.txt for writing (8.3 names only, in a folder that exists); no more lines are written until begin() succeeds\r\n", "a line that fails is reported without asking the card, which could hold every line up");
    card.full = true;
    card.inserted = true;
    logger.begin();
    Serial.out.clear();
    logger.info("lost");
    CHECK(cardProbes == 0 && Serial.out == "[ERR ] SDCardLogger: write to log.txt failed; no more lines are written until begin() succeeds\r\n", "and so is a write the card refuses");
    sd2CardAnswer() = nullptr;
}

// One message at every level, through the format, the flash and the String form of each
static void logEveryLevel(ILogger &logger)
{
    logger.debug("m");
    logger.info("m");
    logger.warn("m");
    logger.err("m");
    logger.debugF(F("m"));
    logger.infoF(F("m"));
    logger.warnF(F("m"));
    logger.errF(F("m"));
    logger.debug(String("m"));
    logger.info(String("m"));
    logger.warn(String("m"));
    logger.err(String("m"));
}

// What logEveryLevel() leaves in a logger that drops the levels below `minimum`: each line is `prefix` of its level, "m" and `lineEnd`
static std::string linesFrom(int minimum, const char *const prefix[4], const char *lineEnd)
{
    std::string lines;
    for (int form = 0; form < 3; form++)
    {
        for (int level = minimum; level < 4; level++)
        {
            lines += std::string(prefix[level]) + "m" + lineEnd;
        }
    }
    return lines;
}

static const char *const LIBRARY_PREFIX[4] = {"[DBUG] ", "[INFO] ", "[WARN] ", "[ERR ] "}; // Prefixes of the serial and SD card loggers, from the lowest level up
static const char *const SKETCH_PREFIX[4] = {"D:", "I:", "W:", "E:"};                      // Prefixes of SketchLogger

static void testMinimumLevel()
{
    printf("Minimum level\n");
    CHECK(ILogger::LOGGER_LEVEL_DEBUG < ILogger::LOGGER_LEVEL_INFO && ILogger::LOGGER_LEVEL_INFO < ILogger::LOGGER_LEVEL_WARN && ILogger::LOGGER_LEVEL_WARN < ILogger::LOGGER_LEVEL_ERROR, "the levels are public and ordered: debug, info, warning, error");

    freshCard();
    SerialLogger serial;
    SDCardLogger sd;
    sd.begin();
    std::string &file = card.files["log.txt"];
    SketchLogger sketch;
    CompositeLogger composite;
    composite.addLogger(&sketch);
    ILogger *const loggers[] = {&serial, &sd, &composite, &sketch};
    bool allStartOpen = true;
    for (ILogger *logger : loggers)
    {
        allStartOpen = allStartOpen && logger->getMinimumLevel() == ILogger::LOGGER_LEVEL_DEBUG && !logger->isMuted();
    }
    CHECK(allStartOpen, "every logger starts with debug as its minimum level, and not muted");

    bool serialRight = true, sdRight = true, compositeRight = true, sinkRight = true;
    for (int minimum = 0; minimum < 4; minimum++)
    {
        const ILogger::Level level = static_cast<ILogger::Level>(minimum);
        Serial.out.clear();
        serial.setMinimumLevel(level);
        logEveryLevel(serial);
        serialRight = serialRight && serial.getMinimumLevel() == level && Serial.out == linesFrom(minimum, LIBRARY_PREFIX, "\r\n");

        file.clear();
        sd.setMinimumLevel(level);
        logEveryLevel(sd);
        sdRight = sdRight && file == linesFrom(minimum, LIBRARY_PREFIX, "\r\n");

        sketch.out.clear();
        composite.setMinimumLevel(level);
        logEveryLevel(composite);
        compositeRight = compositeRight && sketch.out == linesFrom(minimum, SKETCH_PREFIX, "\n");

        // The same through a sink that has the minimum level, in a composite that has none
        sketch.out.clear();
        composite.setMinimumLevel(ILogger::LOGGER_LEVEL_DEBUG);
        sketch.setMinimumLevel(level);
        logEveryLevel(composite);
        sinkRight = sinkRight && sketch.out == linesFrom(minimum, SKETCH_PREFIX, "\n");
        sketch.setMinimumLevel(ILogger::LOGGER_LEVEL_DEBUG);
    }
    CHECK(serialRight, "SerialLogger drops the lines below its minimum level and writes the ones from it up, in the format, flash and String form");
    CHECK(sdRight, "SDCardLogger does the same");
    CHECK(compositeRight, "a CompositeLogger with a minimum level forwards only the lines from it up");
    CHECK(sinkRight, "a logger with a minimum level takes only those lines from a composite, also a logger a sketch wrote");

    Serial.out.clear();
    file.clear();
    CHECK(serial.println("raw") == 5 && sd.println("raw") == 5 && Serial.out == "raw\r\n" && file == "raw\r\n", "the print path has no level: it is written whatever the minimum level");

    composite.clearLoggers();
    composite.addLogger(&serial);
    composite.addLogger(&sketch);
    sketch.out.clear();
    Serial.out.clear();
    serial.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);
    logEveryLevel(composite);
    CHECK(Serial.out == linesFrom(2, LIBRARY_PREFIX, "\r\n") && sketch.out == linesFrom(0, SKETCH_PREFIX, "\n"), "the minimum level of one logger in a composite leaves the other loggers their lines");
}

static void testMute()
{
    printf("mute() on every logger\n");
    freshCard();
    SerialLogger serial;
    SDCardLogger sd;
    sd.begin();
    std::string &file = card.files["log.txt"];
    SketchLogger sketch;
    CompositeLogger composite;
    composite.addLogger(&serial);
    composite.addLogger(&sd);
    composite.addLogger(&sketch);

    ILogger &any = composite;
    any.setMinimumLevel(ILogger::LOGGER_LEVEL_INFO);
    any.mute();
    CHECK(any.isMuted() && any.getMinimumLevel() == ILogger::LOGGER_LEVEL_INFO, "a logger held as an ILogger can be muted and asked, and keeps its minimum level");
    logEveryLevel(composite);
    CHECK(composite.println("text") == 0 && composite.write(static_cast<uint8_t>('x')) == 0, "the print path of a muted composite reports nothing written");
    composite.flush();
    CHECK(Serial.out.empty() && file.empty() && sketch.out.empty(), "a muted composite forwards nothing to any of its loggers");
    any.unmute();
    composite.debug("below");
    composite.info("back");
    CHECK(!any.isMuted() && Serial.out == "[INFO] back\r\n" && file == "[INFO] back\r\n" && sketch.out == "I:back\n", "after unmute() it forwards again, from its minimum level up");
    composite.setMinimumLevel(ILogger::LOGGER_LEVEL_DEBUG);

    ILogger *const sinks[] = {&serial, &sd, &sketch};
    const std::string *const outputs[] = {&Serial.out, &file, &sketch.out};
    const char *const names[] = {"a muted SerialLogger in a composite takes no line and no printed text, and the other loggers take theirs",
                                 "a muted SDCardLogger in a composite takes none either",
                                 "nor does a muted logger a sketch wrote"};
    for (int muted = 0; muted < 3; muted++)
    {
        Serial.out.clear();
        file.clear();
        sketch.out.clear();
        sinks[muted]->mute();
        logEveryLevel(composite);
        composite.println("text");
        bool right = sinks[muted]->isMuted();
        for (int i = 0; i < 3; i++)
        {
            const std::string expected = (i == muted) ? "" : linesFrom(0, i == 2 ? SKETCH_PREFIX : LIBRARY_PREFIX, i == 2 ? "\n" : "\r\n") + "text\r\n";
            right = right && *outputs[i] == expected;
        }
        CHECK(right, names[muted]);
        sinks[muted]->unmute();
    }

    Serial.out.clear();
    sketch.out.clear();
    sketch.mute();
    ILogger &plain = sketch;
    plain.infoF(F("flash"));
    plain.info(String("string"));
    CHECK(sketch.out.empty(), "a muted logger of a sketch drops flash and String lines by itself");
    plain.info("own");
    CHECK(sketch.out == "I:own\n", "its own level methods and write() are its own business");
    sketch.unmute();

    const unsigned formatted = flashFormatCount();
    serial.mute();
    serial.infoF(F("muted %d"), 1);
    composite.mute();
    composite.errF(F("muted %d"), 2);
    composite.unmute();
    serial.unmute();
    serial.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);
    serial.infoF(F("below %d"), 3);
    CHECK(flashFormatCount() == formatted && Serial.out.empty(), "a flash line that is muted or below the minimum level is dropped before it is formatted");
    serial.warnF(F("at %d"), 4);
    CHECK(flashFormatCount() == formatted + 1 && Serial.out == "[WARN] at 4\r\n", "one that passes is formatted once");
}

static void testTimestamps()
{
    printf("Timestamps on SerialLogger and SDCardLogger\n");
    freshCard();
    clockMs = 3723004;
    SerialLogger serial;
    SDCardLogger sd;
    CompositeLogger composite;
    composite.addLogger(&serial);
    composite.addLogger(&sd);
    CHECK(!serial.isTimestampEnabled() && !sd.isTimestampEnabled(), "timestamps are off unless asked for");
    sd.begin();
    std::string &file = card.files["log.txt"];
    composite.info("plain");
    CHECK(Serial.out == "[INFO] plain\r\n" && file == "[INFO] plain\r\n", "without them a line is what it was, and the file gets no session marker");

    Serial.out.clear();
    serial.setTimestampEnabled(true);
    serial.info("value %d", 7);
    serial.errF(F("flash"));
    clockMs += 1000;
    composite.warn("through");
    serial.println("raw");
    CHECK(serial.isTimestampEnabled() && Serial.out == "01:02:03 [INFO] value 7\r\n01:02:03 [ERR ] flash\r\n01:02:04 [WARN] through\r\nraw\r\n", "with them each log line of SerialLogger starts with the time since the start and a space; printed text has none");
    Serial.out.clear();
    serial.setTimestampEnabled(false);
    serial.info("off");
    CHECK(Serial.out == "[INFO] off\r\n", "switched off again, the lines are bare again");

    file.clear();
    int opens = card.opens;
    sd.setTimestampEnabled(true);
    clockMs = 5000;
    sd.info("first");
    CHECK(file == "00:00:05 [----] Logging started\r\n00:00:05 [INFO] first\r\n" && card.opens == opens + 1, "the first line SDCardLogger writes with timestamps comes behind one session marker, with one open for both");
    file.clear();
    clockMs = 65000;
    sd.warnF(F("second"));
    sd.print("held ");
    sd.err("third");
    sd.println("raw");
    CHECK(file == "00:01:05 [WARN] second\r\nheld 00:01:05 [ERR ] third\r\nraw\r\n", "the lines after it have their time and no marker; printed text is written as it is");

    file.clear();
    clockMs = 100 * 3600000ul + 2000;
    CHECK(sd.begin(), "begin() succeeds again on the card that is still there");
    sd.println("raw first");
    sd.info("after");
    CHECK(file == "00:00:02 [----] Logging started\r\nraw first\r\n00:00:02 [INFO] after\r\n", "after another begin() the marker is written once more, in front of whatever comes first");

    file.clear();
    sd.setTimestampEnabled(false);
    sd.begin();
    sd.info("bare");
    sd.setTimestampEnabled(true);
    sd.info("stamped");
    CHECK(file == "[INFO] bare\r\n00:00:02 [----] Logging started\r\n00:00:02 [INFO] stamped\r\n", "timestamps switched on later bring the marker with their first line");
    clockMs = 0;
}

static void testFlushForwarding()
{
    printf("CompositeLogger::flush()\n");
    freshCard();
    SDCardLogger sd;
    sd.begin();
    std::string &file = card.files["log.txt"];
    CompositeLogger outer, inner;
    inner.addLogger(&sd);
    inner.addLogger(&outer);
    outer.addLogger(&inner);
    outer.print("partial");
    CHECK(file.empty(), "an SD card logger in a composite holds a line back that has not ended");
    outer.flush();
    CHECK(file == "partial", "flush() on the composite reaches it, also through a second composite that holds the first");
    outer.mute();
    outer.flush();
    CHECK(file == "partial", "flushed twice, the text is written once");
}

// A logger whose two forms of write() leave different marks, so that the form a caller used shows
struct TwoFormsLogger : public SketchLogger
{
    size_t write(uint8_t c) override
    {
        out += "c(" + std::string(1, (char)c) + ")";
        return 1;
    }
    size_t write(const uint8_t *buffer, size_t size) override
    {
        out += "b(" + std::string(reinterpret_cast<const char *>(buffer), size) + ")";
        return size;
    }
};

// write() of one character on a composite, which hands it on as a buffer of one
static void testCompositeWriteForm()
{
    printf("CompositeLogger::write() of one character\n");
    CompositeLogger composite;
    TwoFormsLogger sink;
    composite.addLogger(&sink);
    CHECK(composite.write(static_cast<uint8_t>('x')) == 1 && sink.out == "b(x)", "one character reaches a logger through its buffer form, as a buffer of one byte");
    sink.out.clear();
    CHECK(composite.write(reinterpret_cast<const uint8_t *>("yz"), 2) == 2 && sink.out == "b(yz)", "a buffer reaches it through the same form, whole");
    sink.out.clear();
    composite.print('p');
    CHECK(sink.out == "b(p)", "and so does a character printed with print()");

    // The loggers of the library write a character and a buffer of one alike
    freshCard();
    Serial.out.clear();
    SerialLogger serial;
    SDCardLogger sd;
    sd.begin();
    std::string &file = card.files["log.txt"];
    CompositeLogger both;
    both.addLogger(&serial);
    both.addLogger(&sd);
    CHECK(both.write(static_cast<uint8_t>('a')) == 1 && both.write(static_cast<uint8_t>('\n')) == 1, "a composite of a SerialLogger and an SDCardLogger takes a character and a line feed");
    CHECK(Serial.out == "a\r\n" && file == "a\r\n", "and both write them as they write a character: the line feed with its carriage return");
}

// A logger of a sketch that formats its lines with the formatter of ILogger
// and keeps what reaches _logFormatted()
struct FormattingLogger : public ILogger
{
    std::string out; // Every message formatted, with the letter of its level

    void info(const char *fmt, ...) override { va_list a; va_start(a, fmt); _format(LOGGER_LEVEL_INFO, fmt, a, false); va_end(a); }
    void warn(const char *fmt, ...) override { va_list a; va_start(a, fmt); _format(LOGGER_LEVEL_WARN, fmt, a, false); va_end(a); }
    void err(const char *fmt, ...) override { va_list a; va_start(a, fmt); _format(LOGGER_LEVEL_ERROR, fmt, a, false); va_end(a); }
    void debug(const char *fmt, ...) override { va_list a; va_start(a, fmt); _format(LOGGER_LEVEL_DEBUG, fmt, a, false); va_end(a); }
    using ILogger::info;

    // A format held in flash, as the F() forms hand it over
    void errInFlash(const __FlashStringHelper *fmt, ...) { va_list a; va_start(a, fmt); _format(LOGGER_LEVEL_ERROR, (const char *)fmt, a, true); va_end(a); }

    size_t write(uint8_t c) override { return write(&c, 1); }
    size_t write(const uint8_t *buffer, size_t size) override
    {
        out.append(reinterpret_cast<const char *>(buffer), size);
        return size;
    }

protected:
    void _logFormatted(Level level, const char *message) override { out += std::string(1, "DIWE"[level]) + ":" + message + "\n"; }
};

// ILogger::_format(), the one formatter behind the level methods of the loggers
static void testFormatter()
{
    printf("ILogger::_format()\n");
    const char *noFormat = nullptr;

    FormattingLogger logger;
    logger.info("a %d", 1);
    logger.warn("%s", "b");
    logger.err("c%c", 'd');
    logger.debug("e");
    CHECK(logger.out == "I:a 1\nW:b\nE:cd\nD:e\n", "it formats a line of each level once and hands it to _logFormatted()");
    logger.out.clear();
    logger.errInFlash(F("flash %u%%"), 50u);
    CHECK(logger.out == "E:flash 50%\n", "a format held in flash is read from there");
    logger.out.clear();
    logger.info(noFormat, 0);
    logger.errInFlash(nullptr, 0);
    CHECK(logger.out.empty(), "a null format logs nothing, from RAM or from flash");
    logger.err("%s", (LONGEST + "cut").c_str());
    CHECK(logger.out == "E:" + LONGEST + "\n", "a message is cut to LOG_MESSAGE_SIZE - 1 characters, and ends there");
    logger.out.clear();
    logger.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);
    logger.info("dropped");
    logger.warn("kept");
    logger.mute();
    logger.err("muted");
    CHECK(logger.out == "W:kept\n", "a line below the minimum level, or of a muted logger, does not reach _logFormatted()");
}

// A logger with a _format() of its own, which notes each line it is handed:
// the letter of its level, F for a format held in flash, and the message
struct OverridingLogger : public ILogger
{
    std::string out; // One line per call of _format()

    void info(const char *, ...) override {}
    void warn(const char *, ...) override {}
    void err(const char *, ...) override {}
    void debug(const char *, ...) override {}
    using ILogger::info;

    size_t write(uint8_t) override { return 1; }
    size_t write(const uint8_t *, size_t size) override { return size; }

protected:
    void _format(Level level, const char *fmt, va_list args, bool inFlash) override
    {
        char buffer[64];
        vsnprintf(buffer, sizeof(buffer), fmt, args);
        out += std::string(1, "DIWE"[level]) + (inFlash ? "F:" : ":") + buffer + "\n";
    }
};

// ILogger::_format() is virtual: the F() forms reach the _format() of the logger object
static void testFormatterOverride()
{
    printf("ILogger::_format() of a logger of its own\n");
    OverridingLogger logger;
    logger.infoF(F("i %d"), 1);
    logger.warnF(F("w"));
    logger.errF(F("e %s"), "x");
    logger.debugF(F("d"));
    CHECK(logger.out == "IF:i 1\nWF:w\nEF:e x\nDF:d\n", "infoF(), warnF(), errF() and debugF() hand their line to the logger's own _format(), with the format in flash");
    logger.out.clear();
    ILogger *base = &logger;
    ILogger::logErrF(base, F("via %d"), 2);
    CHECK(logger.out == "EF:via 2\n", "and so does a helper that holds the logger as an ILogger");
}

// A logger of a sketch built on FormatLogger: it writes _logFormatted() and the two forms of write() alone
struct ShortLogger : public FormatLogger
{
    std::string out; // Every message taken, with the letter of its level, and everything written

    size_t write(uint8_t c) override { return write(&c, 1); }
    size_t write(const uint8_t *buffer, size_t size) override
    {
        out.append(reinterpret_cast<const char *>(buffer), size);
        return size;
    }

protected:
    void _logFormatted(Level level, const char *message) override { out += std::string(1, "DIWE"[level]) + ":" + message + "\n"; }
};

// Built on FormatLogger without a _logFormatted() of its own, which leaves it abstract
struct HookLessLogger : public FormatLogger
{
    size_t write(uint8_t) override { return 1; }
    size_t write(const uint8_t *, size_t size) override { return size; }
};

// FormatLogger, the base whose level methods format a line with _format() and hand it to _logFormatted()
static void testFormatLogger()
{
    printf("FormatLogger\n");
    const char *noFormat = nullptr;
    CHECK((std::is_abstract<FormatLogger>::value && std::is_base_of<ILogger, FormatLogger>::value), "FormatLogger is an abstract ILogger");
    CHECK(sizeof(FormatLogger) == sizeof(ILogger), "it adds nothing to the size of a logger");
    CHECK(std::is_abstract<HookLessLogger>::value, "a logger built on it that does not override _logFormatted() cannot be made, where its lines would go round in a loop");
    CHECK((std::is_base_of<FormatLogger, SerialLogger>::value && std::is_base_of<FormatLogger, SDCardLogger>::value && std::is_base_of<FormatLogger, CompositeLogger>::value), "SerialLogger, SDCardLogger and CompositeLogger are built on it");

    ShortLogger logger;
    logger.info("a %d", 1);
    logger.warn("%s", "b");
    logger.err("c%c", 'd');
    logger.debug("e");
    logger.infoF(F("flash %u%%"), 50u);
    logger.err(String("100% plain"));
    logger.info(noFormat, 0);
    CHECK(logger.out == "I:a 1\nW:b\nE:cd\nD:e\nI:flash 50%\nE:100% plain\n", "a logger that implements _logFormatted() and write() alone gets format, F() and String lines at their level, and nothing for a null format");
    logger.out.clear();
    logger.warn("%s", (LONGEST + "cut").c_str());
    CHECK(logger.out == "W:" + LONGEST + "\n", "a message is cut to LOG_MESSAGE_SIZE - 1 characters");
    logger.out.clear();
    logger.setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);
    logger.info("dropped");
    logger.debug(String("dropped"));
    logger.warn("kept");
    logger.mute();
    logger.err("muted");
    logger.errF(F("muted"));
    CHECK(logger.out == "W:kept\n", "a line below the minimum level, or of a muted logger, does not reach _logFormatted()");
    logger.unmute();
    logger.setMinimumLevel(ILogger::LOGGER_LEVEL_DEBUG);
    logger.out.clear();
    CompositeLogger composite;
    composite.addLogger(logger);
    composite.info("via %s", "composite");
    composite.print("text\n");
    CHECK(logger.out == "I:via composite\ntext\n", "through a composite it takes the line once, and the printed text");
}

// flush() on a SerialLogger: Serial sends what it holds before the call returns, unless its transmitter is off
static void testSerialFlush()
{
    printf("SerialLogger::flush()\n");
    Serial.out.clear();
    Serial.flushes = 0;
    SerialLogger serial;
    CompositeLogger composite, outer;
    composite.addLogger(&serial);
    outer.addLogger(&composite);

    serial.info("line");
    serial.flush();
    CHECK(Serial.flushes == 1, "flush() on a SerialLogger flushes Serial");
    composite.flush();
    CHECK(Serial.flushes == 2, "flush() on a CompositeLogger reaches Serial through its SerialLogger");
    outer.flush();
    CHECK(Serial.flushes == 3, "also through a second composite that holds the first");
    ILogger &asLogger = serial;
    Print &asPrint = serial;
    asLogger.flush();
    asPrint.flush();
    CHECK(Serial.flushes == 5, "it is the flush() of Print: code that holds the logger as an ILogger or as a Print reaches Serial too");
    serial.mute();
    serial.flush();
    composite.flush();
    CHECK(Serial.flushes == 7, "a muted logger flushes as well: what Serial holds was written before");
    serial.unmute();
    CHECK(Serial.out == "[INFO] line\r\n", "and flush() itself writes nothing");

    Serial.end();
    serial.flush();
    CHECK(Serial.flushes == 7 && !Serial.blocked, "while Serial does not transmit, flush() leaves it alone");
    serial.print("kept");
    serial.flush();
    composite.flush();
    CHECK(Serial.flushes == 7 && !Serial.blocked && Serial.kept == "kept", "also when bytes wait in a port that is off, where the core would wait without end for them to be sent");
    Serial.kept.clear();
    Serial.begin(115200);
    serial.flush();
    CHECK(Serial.flushes == 8, "after Serial.begin() it flushes Serial again");
    Serial.out.clear();
}

static void testSerialWithoutBegin()
{
    printf("SerialLogger while Serial does not transmit\n");
    const std::string line80(80, 'x');
    Serial.end();
    Serial.out.clear();
    SerialLogger logger;
    CHECK(Serial.availableForWrite() == 63, "a port that keeps nothing tells 63 bytes of room, those of its ring");

    logger.info("early");
    CHECK(Serial.kept == "[INFO] early\r\n" && !Serial.blocked, "a short line logged before Serial.begin() waits in the port, as the core keeps it");
    logger.info("%s", line80.c_str());
    logger.infoF(F("%s"), line80.c_str());
    logger.warn(String(line80.c_str()));
    CHECK(!Serial.blocked, "three lines of 80 characters return, where the write behind the 64th byte would never return");
    CHECK(Serial.kept == "[INFO] early\r\n", "each of them is dropped whole: no part of a line waits in the port");

    // 50 bytes are left for the prefix of 7, the message and CR LF
    logger.info("%s", (std::string(20, 'a') + "\n" + std::string(20, 'b')).c_str());
    CHECK(Serial.kept == "[INFO] early\r\n" && !Serial.blocked, "a line feed in the message counts with its carriage return: 41 characters with one take 51 bytes and are dropped");
    logger.info("%s", std::string(41, 'c').c_str());
    CHECK(Serial.kept == "[INFO] early\r\n[INFO] " + std::string(41, 'c') + "\r\n" && !Serial.blocked, "41 characters without one take the 50 bytes left");

    Serial.kept.clear();
    clockMs = 3723004;
    logger.setTimestampEnabled(true);
    logger.info("%s", std::string(46, 'd').c_str());
    CHECK(Serial.kept.empty() && !Serial.blocked, "a timestamp adds 9 bytes: 46 characters take 64, one more than the port tells");
    logger.info("%s", std::string(45, 'e').c_str());
    CHECK(Serial.kept == "01:02:03 [INFO] " + std::string(45, 'e') + "\r\n", "45 characters take the 63 it tells");
    logger.setTimestampEnabled(false);
    clockMs = 0;

    CHECK(logger.print("\n") == 0 && Serial.kept.size() == 63 && !Serial.blocked, "a printed line feed that needs its carriage return does not go into the one byte left");
    CHECK(logger.write(static_cast<uint8_t>('f')) == 1 && Serial.kept.size() == 64, "a character does");
    CHECK(logger.write(static_cast<uint8_t>('g')) == 0 && logger.print(line80.c_str()) == 0 && logger.write(reinterpret_cast<const uint8_t *>("xy"), 2) == 0, "then the port is full, and write() and print() take nothing");
    CHECK(!Serial.blocked && Serial.kept.size() == 64, "and return");
    Serial.kept.clear();
    CHECK(logger.print(line80.c_str()) == 64 && Serial.kept == line80.substr(0, 64) && !Serial.blocked, "80 printed characters into a port that keeps nothing: the 64 it keeps are taken and the rest is dropped");

    Serial.kept.clear();
    Serial.blocked = false;
    Serial.begin(115200);
    logger.info("on");
    logger.print(line80.c_str());
    CHECK(Serial.out == "[INFO] on\r\n" + line80 && Serial.kept.empty(), "after Serial.begin() lines and printed text go out whole again");
    Serial.out.clear();
    Serial.kept.assign(Serial.KEPT_SIZE, 'k');
    logger.info("%s", line80.c_str());
    CHECK(Serial.out == "[INFO] " + line80 + "\r\n", "while the port transmits, the room it tells is not asked: the core waits for room, which comes");
    Serial.kept.clear();
    Serial.out.clear();
}

// formatElapsedTime() of a time span, with bytes behind the buffer it may use to show what it leaves alone
static std::string elapsed(uint32_t milliseconds)
{
    char buffer[ELAPSED_TIME_SIZE + 4];
    memset(buffer, '#', sizeof(buffer));
    formatElapsedTime(milliseconds, buffer);
    return std::string(buffer, sizeof(buffer));
}

// What elapsed() returns for a time that is formatted as text
static std::string stamp(const char *text)
{
    return std::string(text) + std::string(1, '\0') + "####";
}

static void testLogLineHelpers()
{
    printf("formatElapsedTime, logLineIndent and logRowLength\n");
    const uint32_t SECOND = 1000, MINUTE = 60 * SECOND, HOUR = 60 * MINUTE;
    CHECK(ELAPSED_TIME_SIZE == 9, "a time is 8 characters and the terminating zero");
    CHECK(elapsed(0) == stamp("00:00:00") && elapsed(1999) == stamp("00:00:01"), "a time starts at 00:00:00 and counts whole seconds");
    CHECK(elapsed(59 * SECOND + 999) == stamp("00:00:59") && elapsed(MINUTE) == stamp("00:01:00"), "60 seconds are a minute");
    CHECK(elapsed(HOUR - 1) == stamp("00:59:59") && elapsed(HOUR) == stamp("01:00:00"), "the width is the same before and after the first hour");
    CHECK(elapsed(24 * HOUR) == stamp("24:00:00") && elapsed(25 * HOUR + MINUTE + SECOND) == stamp("25:01:01"), "the hours count on past 24");
    CHECK(elapsed(100 * HOUR - 1) == stamp("99:59:59") && elapsed(100 * HOUR) == stamp("00:00:00"), "they start again at 00 after 99");
    CHECK(elapsed(123 * HOUR + 45 * MINUTE + 6 * SECOND) == stamp("23:45:06"), "and keep their last two digits from then on");
    CHECK(elapsed(0xFFFFFFFFul) == stamp("93:02:47"), "the longest time millis() can tell, 1193:02:47, has the same width");
    formatElapsedTime(0, nullptr);

    CHECK(logLineIndent(53, 16) == 16 && logLineIndent(39, 16) == 16, "on a 320 and a 240 pixel panel the rows of a wrapped line go under the message, behind timestamp and level");
    CHECK(logLineIndent(21, 4) == 4, "and so they do on a 128 pixel panel without timestamps");
    CHECK(logLineIndent(21, 13) == 2, "with timestamps that would leave 8 of its 21 columns: the rows are indented by 2");
    CHECK(logLineIndent(32, 16) == 16 && logLineIndent(31, 16) == 2, "the message keeps half a row or more, or the indent is 2");
    CHECK(logLineIndent(17, 16) == 2 && logLineIndent(16, 16) == 0 && logLineIndent(10, 16) == 0 && logLineIndent(0, 7) == 0, "a row with no room behind the prefix, or of no width, gets no indent");
    CHECK(logLineIndent(3, 2) == 2 && logLineIndent(2, 1) == 1 && logLineIndent(5, 0) == 0, "an indent always leaves a column for the text");

    CHECK(logRowLength("hello", 10) == 5 && logRowLength("", 10) == 0 && logRowLength(nullptr, 10) == 0, "a text that fits its row is taken whole");
    CHECK(logRowLength("hello world", 5) == 5 && logRowLength("hello world", 6) == 6, "a longer one up to the last character that fits");
    CHECK(logRowLength("hello\nworld", 10) == 6, "a row ends behind a line feed, which is counted in");
    CHECK(logRowLength("hello\nworld", 5) == 6 && logRowLength("hello\n", 5) == 6, "also when the row is full in front of it, so that no empty row follows");
    CHECK(logRowLength("\nworld", 5) == 1, "a line feed alone is an empty row");
    CHECK(logRowLength("\r\x01" "ab", 1) == 3 && logRowLength("ab\rc", 2) == 3 && logRowLength("\xC3\xA4" "bc", 1) == 3, "characters a console does not show take no column");
    CHECK(logRowLength("abc", 0) == 1, "a row takes one character at least");
}

// A value that turns into a string in flash and into nothing else: an
// SDCardLogger is made from it only by a constructor that takes the flash
// string itself, not by one that takes a String made from it on the heap
struct FlashName
{
    operator const __FlashStringHelper *() const { return F("flash.txt"); }
};

// The file name in flash, F("..."), with the rules of the C-string form
static void testSDFlashName()
{
    printf("SDCardLogger with its file name in flash\n");
    CHECK((std::is_constructible<SDCardLogger, FlashName>::value), "an F() name has a constructor of its own, which copies it from flash");
    CHECK((std::is_constructible<SDCardLogger, std::nullptr_t>::value), "SDCardLogger(nullptr) still compiles beside it, where a third pointer form would make it ambiguous");

    freshCard();
    SDCardLogger flash(F("run2.txt"));
    CHECK(!flash.isFailed() && flash.begin() && card.files.count("run2.txt") == 1, "an F() name of 8.3 form begins and creates its file");
    flash.info("kept");
    CHECK(card.files["run2.txt"] == "[INFO] kept\r\n", "and the lines go to it");

    SDCardLogger longest(F("/LOGS/2024/NOVEMBER/SESSION.TXT")), tooLong(F("/LOGS/2024/NOVEMBER/SESSIONS.TXT"));
    CHECK(!longest.isFailed() && longest.begin() && card.files.count("/LOGS/2024/NOVEMBER/SESSION.TXT") == 1, "a path of 31 characters is kept and opened");
    Serial.out.clear();
    CHECK(tooLong.isFailed() && !tooLong.begin() && Serial.out == "[ERR ] SDCardLogger: begin(): the file name is missing or longer than 31 characters\r\n", "one of 32 characters leaves the logger failed from the start, and begin() says that the name is too long");

    Serial.out.clear();
    SDCardLogger nullFlash(static_cast<const __FlashStringHelper *>(nullptr)), nullName(nullptr);
    CHECK(nullFlash.isFailed() && nullName.isFailed(), "a null flash name, and nullptr itself, leave the logger without a file");
    CHECK(!nullFlash.begin() && !nullName.begin() && card.files.size() == 2, "begin() fails for both and creates nothing");
    CHECK(Serial.out == "[ERR ] SDCardLogger: begin(): the file name is missing or longer than 31 characters\r\n"
                        "[ERR ] SDCardLogger: begin(): the file name is missing or longer than 31 characters\r\n",
          "each says that the name is missing");
    Serial.out.clear();
}

// getFilename() and getFailure(): the name a logger keeps and why it stopped
static void testSDFilenameAndFailure()
{
    printf("SDCardLogger::getFilename() and getFailure()\n");
    freshCard();
    char name[13] = "first.txt";
    SDCardLogger standard, named(name), fromFlash(F("run3.txt")), fromString(String("run4.txt"));
    strcpy(name, "other.txt");
    CHECK(strcmp(standard.getFilename(), "log.txt") == 0 && strcmp(named.getFilename(), "first.txt") == 0, "getFilename() returns the name kept: log.txt without an argument, and the copy of a name given, whatever the caller's buffer holds later");
    CHECK(strcmp(fromFlash.getFilename(), "run3.txt") == 0 && strcmp(fromString.getFilename(), "run4.txt") == 0, "and a name given in flash or as a String");
    SDCardLogger noName(""), nullName(nullptr), tooLong("/LOGS/2024/NOVEMBER/SESSIONS.TXT"), tooLongFlash(F("/LOGS/2024/NOVEMBER/SESSIONS.TXT"));
    CHECK(strcmp(noName.getFilename(), "") == 0 && strcmp(nullName.getFilename(), "") == 0 && strcmp(tooLong.getFilename(), "") == 0 && strcmp(tooLongFlash.getFilename(), "") == 0, "it returns an empty name for an empty, a missing and a too long one, never nullptr");

    const SDCardLogger &asked = standard;
    CHECK(asked.getFailure() == SD_LOGGER_OK && named.getFailure() == SD_LOGGER_OK, "a logger with a name it keeps has no failure before its first begin()");
    CHECK(noName.getFailure() == SD_LOGGER_NO_NAME && nullName.getFailure() == SD_LOGGER_NO_NAME && tooLong.getFailure() == SD_LOGGER_NO_NAME && tooLongFlash.getFailure() == SD_LOGGER_NO_NAME, "one without such a name has SD_LOGGER_NO_NAME from the start");

    card.inserted = false;
    CHECK(!standard.begin() && asked.getFailure() == SD_LOGGER_NO_CARD && asked.isFailed(), "a begin() without a card gives SD_LOGGER_NO_CARD");
    CHECK(!noName.begin() && noName.getFailure() == SD_LOGGER_NO_CARD, "also for a logger without a name: the card is looked at first, as begin() does");
    card.inserted = true;
    CHECK(!noName.begin() && noName.getFailure() == SD_LOGGER_NO_NAME, "with the card back, that logger fails on its name again");
    SDCardLogger unopenable("system_log.txt"), root("/");
    CHECK(!unopenable.begin() && unopenable.getFailure() == SD_LOGGER_NO_OPEN && !root.begin() && root.getFailure() == SD_LOGGER_NO_OPEN, "a name the card does not open, and a directory, give SD_LOGGER_NO_OPEN");
    CHECK(standard.begin() && asked.getFailure() == SD_LOGGER_OK && !asked.isFailed(), "a begin() that succeeds sets SD_LOGGER_OK");

    card.full = true;
    standard.info("lost");
    CHECK(asked.getFailure() == SD_LOGGER_NO_WRITE && asked.isFailed(), "a write the card refuses gives SD_LOGGER_NO_WRITE");
    card.full = false;
    standard.info("lost");
    CHECK(asked.getFailure() == SD_LOGGER_NO_WRITE, "and it stays while the logger drops its lines");
    CHECK(standard.begin() && asked.getFailure() == SD_LOGGER_OK, "until a begin() succeeds");

    card.inserted = card.initialised = false;
    standard.info("lost");
    CHECK(asked.getFailure() == SD_LOGGER_NO_OPEN && asked.isFailed(), "a line whose file does not open, as the card has gone, gives SD_LOGGER_NO_OPEN");
    card.inserted = true;
    standard.begin();
    card.inserted = card.initialised = false;
    standard.print("text\n");
    CHECK(asked.getFailure() == SD_LOGGER_NO_OPEN, "and so does printed text");
    card.inserted = true;
    standard.begin();
    card.full = true;
    standard.mute();
    standard.info("muted");
    standard.println("muted");
    CHECK(asked.getFailure() == SD_LOGGER_OK, "a muted logger leaves the card alone and keeps SD_LOGGER_OK");
    standard.unmute();
    card.full = false;

    Serial.end();
    card.inserted = false;
    CHECK(!standard.begin() && asked.getFailure() == SD_LOGGER_NO_CARD && Serial.kept.empty() && !Serial.blocked, "in a sketch that has not started Serial, where nothing is reported, getFailure() tells why");
    Serial.begin(115200);
    Serial.out.clear();

    // A logger whose name was refused, used without begin() on a card that
    // something else has mounted
    card.inserted = true;
    const std::string refused = "[ERR ] SDCardLogger: the file name is missing or longer than 31 characters; no line is written\r\n";
    SDCardLogger unbegun("/LOGS/2024/NOVEMBER/SESSIONS.TXT");
    unbegun.info("x");
    unbegun.info("y");
    CHECK(Serial.out == refused, "a logger whose name is too long and that never began says so once on Serial, at its first line");
    Serial.out.clear();
    SDCardLogger printed(nullptr);
    printed.print("text\n");
    printed.println("more");
    CHECK(Serial.out == refused, "so does one without a name that only prints");
    Serial.out.clear();
    SDCardLogger begun(nullptr);
    begun.begin();
    Serial.out.clear();
    begun.info("dropped");
    CHECK(Serial.out.empty(), "one whose begin() said it already says nothing more");
    SDCardLogger muted("");
    muted.mute();
    muted.info("muted");
    CHECK(Serial.out.empty(), "and a muted one says nothing");
    Serial.out.clear();
}

int main()
{
    Serial.begin(115200); // As a sketch does in setup(); testSDWithoutSerial() has the port without it
    testSerial();
    testComposite();
    testCompositeFormattedLine();
    testCompositeByReference();
    testCompositeRegistry();
    testMissingBuffer();
    testWriteResults();
    testWriteForms();
    testSerialLongBuffer();
    testLoggerInUse();
    testNullSafeLogging();
    testAccepts();
    testNullTexts();
    testSDBegin();
    testSDLines();
    testLineEndsInMessages();
    testSDFailures();
    testSDIsFailed();
    testSDWithoutSerial();
    testSDStatus();
    testLogLineHelpers();
    testLogLineLimits();
    testLogLineRows();
    testMinimumLevel();
    testMute();
    testTimestamps();
    testFlushForwarding();
    testCompositeWriteForm();
    testFormatter();
    testFormatterOverride();
    testFormatLogger();
    testSerialFlush();
    testSerialWithoutBegin();
    testSDFlashName();
    testSDFilenameAndFailure();
    return checkSummary();
}
