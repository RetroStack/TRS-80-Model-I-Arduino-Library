/*
 * test_loggers.cpp - Native tests for the loggers
 *
 * SerialLogger.cpp, SDCardLogger.cpp and CompositeLogger.cpp are compiled as
 * they are, against stub/Print.h and stub/SD.h. The serial port keeps every
 * byte it is sent. The card answers nothing until begin() has initialised it,
 * opens only 8.3 names, creates a file opened for writing and opens the root
 * directory for an empty path, as the SD library does.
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

struct SerialPort : public Print
{
    std::string out; // Everything sent since the last clear

    size_t write(uint8_t c) override
    {
        out += static_cast<char>(c);
        return 1;
    }
};

static SerialPort Serial;

// The two loggers that write to Serial are compiled into this file, below it
#include "SerialLogger.cpp"
#include "SDCardLogger.cpp"
#include "CompositeLogger.h"
#include "utils.h"

struct FakeCard
{
    bool inserted;                            // A card is in the slot
    bool initialised;                         // begin() has run since the card went in
    bool full;                                // The card takes no more data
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
    card.initialised = card.inserted;
    return card.initialised;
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

static void testLoggerInUse()
{
    printf("The logger an object of the hardware layer logs to\n");
    SketchLogger own, shared;
    CHECK(loggerInUse(&own, &shared) == &own, "its own logger wins over the one of Model1");
    CHECK(loggerInUse(nullptr, &shared) == &shared, "without its own it logs to the one of Model1");
    CHECK(loggerInUse(&own, nullptr) == &own, "its own logger is used when Model1 has none");
    CHECK(loggerInUse(nullptr, nullptr) == nullptr, "with neither there is no logger");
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
    CHECK(!standard.begin() && Serial.out.empty(), "begin() fails without a card, and says nothing");
    freshCard();
    SDCardLogger longName("system_log.txt"), noName(""), nullName(nullptr), root("/");
    CHECK(!longName.begin(), "begin() fails for a name the SD library cannot open");
    CHECK(!noName.begin() && !nullName.begin() && !root.begin(), "and for an empty or missing name and for a directory, which the SD library does open");
    nullName.info("dropped");
    CHECK(card.files.empty() && Serial.out.empty(), "nothing is created and nothing is said");
    SDCardLogger inFolders("/LOGS/2024/NOVEMBER/SESSION.TXT"), tooLong("/LOGS/2024/NOVEMBER/SESSIONS.TXT");
    CHECK(inFolders.begin() && card.files.count("/LOGS/2024/NOVEMBER/SESSION.TXT") == 1, "a path of 31 characters is opened");
    CHECK(!tooLong.begin() && card.files.size() == 1, "one of 32 characters is more than the logger keeps: begin() fails and creates nothing");
    freshCard();
    char name[13] = "first.txt";
    SDCardLogger owner(name);
    strcpy(name, "other.txt");
    owner.begin();
    owner.info("kept");
    CHECK(card.files["first.txt"] == "[INFO] kept\r\n" && card.files.count("other.txt") == 0, "the logger writes to the file named at construction, whatever the caller's buffer holds later");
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
    CHECK(card.opens == opens + 1 && Serial.out == "SDCardLogger: cannot open log.txt\r\n", "the first line after the card went tries the card and reports the failure");
    for (int i = 0; i < 5; i++)
    {
        logger.info("lost %d", i);
        logger.print(F("lost\n"));
    }
    CHECK(logger.println("lost") == 0, "from then on the print path reports nothing written");
    CHECK(card.opens == opens + 1 && card.begins == 1 && Serial.out == "SDCardLogger: cannot open log.txt\r\n", "later lines do not touch the card and say nothing more");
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
    CHECK(Serial.out == "SDCardLogger: cannot write log.txt\r\n" && card.opens == opens && card.openPath.empty(), "a write the card refuses is reported once, the file is closed and the card is left alone");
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

int main()
{
    testSerial();
    testComposite();
    testCompositeByReference();
    testLoggerInUse();
    testSDBegin();
    testSDLines();
    testSDFailures();
    testLogLineHelpers();
    return checkSummary();
}
