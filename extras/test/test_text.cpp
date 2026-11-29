/*
 * test_text.cpp - Native tests for the helpers in utils that write or carry text
 *
 * The state texts of the bus classes are built from binary strings and status
 * characters, the loggers end their lines with the help of a one-bit state
 * machine, and the screens copy their flash strings into RAM through
 * FlashBuffer. All of it is plain C++ and runs on the host as it is.
 * The smallest buffers normalizePath() can be handed are here as well, and
 * with them the paths that are longer on the way than they are in the end.
 *
 * Run with: make -C extras/test
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "utils.h"
#include "check.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

// The string of a value in 8 or 16 binary digits, written into a buffer with
// marked bytes behind the digits and the terminating zero it may use
static std::string binaryOf(uint16_t value, uint8_t digits, bool &keptToItsBytes)
{
    char buffer[20];
    memset(buffer, '#', sizeof(buffer));

    char *result = (digits == 8) ? uint8ToBinary((uint8_t)value, buffer) : uint16ToBinary(value, buffer);
    keptToItsBytes = result == buffer && buffer[digits] == '\0' && buffer[digits + 1] == '#' && buffer[digits + 2] == '#';
    buffer[sizeof(buffer) - 1] = '\0';
    return std::string(buffer);
}

static std::string binary8(uint8_t value, bool &keptToItsBytes) { return binaryOf(value, 8, keptToItsBytes); }
static std::string binary16(uint16_t value, bool &keptToItsBytes) { return binaryOf(value, 16, keptToItsBytes); }

// Whether a text is `digits` characters of '0' and '1' that read as `value`, most significant bit first
static bool readsAs(const std::string &text, size_t digits, uint32_t value)
{
    if (text.size() != digits || text.find_first_not_of("01") != std::string::npos)
    {
        return false;
    }
    return strtoul(text.c_str(), nullptr, 2) == value;
}

static void testBinaryStrings()
{
    bool kept = false;

    printf("uint8ToBinary\n");

    CHECK(binary8(0x00, kept) == "00000000" && kept, "0 is eight zeros");
    CHECK(binary8(0xFF, kept) == "11111111" && kept, "255 is eight ones");
    CHECK(binary8(0x80, kept) == "10000000", "bit 7 is the first character");
    CHECK(binary8(0x01, kept) == "00000001", "bit 0 is the last character");
    CHECK(binary8(0xA5, kept) == "10100101" && binary8(0x5A, kept) == "01011010", "0xA5 and 0x5A read as they are written in binary");
    CHECK(uint8ToBinary(0xA5, nullptr) == nullptr, "without a buffer there is no string");

    bool allRead = true;
    bool allKept = true;
    for (uint16_t value = 0; value <= 0xFF; value++)
    {
        allRead = allRead && readsAs(binary8((uint8_t)value, kept), 8, value);
        allKept = allKept && kept;
    }
    CHECK(allRead, "each of the 256 values is eight binary digits that read as the value");
    CHECK(allKept, "the buffer is returned, ends after the eighth digit and is not written behind its 9 bytes");

    printf("uint16ToBinary\n");

    CHECK(binary16(0x0000, kept) == "0000000000000000" && kept, "0 is sixteen zeros");
    CHECK(binary16(0xFFFF, kept) == "1111111111111111" && kept, "65535 is sixteen ones");
    CHECK(binary16(0x8000, kept) == "1000000000000000", "bit 15 is the first character");
    CHECK(binary16(0x0001, kept) == "0000000000000001", "bit 0 is the last character");
    CHECK(binary16(0x00FF, kept) == "0000000011111111" && binary16(0xFF00, kept) == "1111111100000000", "the high byte comes first");
    CHECK(binary16(0x3C00, kept) == "0011110000000000", "0x3C00, the first address of video memory, reads as it is written in binary");
    CHECK(binary16(0xC3A5, kept) == "1100001110100101", "0xC3A5 is 1100001110100101, bit 15 first");
    CHECK(uint16ToBinary(0x3C00, nullptr) == nullptr, "without a buffer there is no string");

    allRead = true;
    allKept = true;
    bool bytesInOrder = true;
    for (uint32_t value = 0; value <= 0xFFFF; value++)
    {
        bool unused = false;
        std::string text = binary16((uint16_t)value, kept);

        allRead = allRead && readsAs(text, 16, value);
        allKept = allKept && kept;
        bytesInOrder = bytesInOrder && text == binary8((uint8_t)(value >> 8), unused) + binary8((uint8_t)(value & 0xFF), unused);
    }
    CHECK(allRead, "each of the 65536 values is sixteen binary digits that read as the value");
    CHECK(allKept, "the buffer is returned, ends after the sixteenth digit and is not written behind its 17 bytes");
    CHECK(bytesInOrder, "and is the string of its high byte followed by that of its low byte");
}

// The string of a value in 2 or 4 hex digits, written into a buffer with
// marked bytes behind the digits and the terminating zero it may use
static std::string hexOf(uint16_t value, uint8_t digits, bool &keptToItsBytes)
{
    char buffer[12];
    memset(buffer, '#', sizeof(buffer));

    char *result = (digits == 2) ? uint8ToHex((uint8_t)value, buffer) : uint16ToHex(value, buffer);
    keptToItsBytes = result == buffer && buffer[digits] == '\0' && buffer[digits + 1] == '#' && buffer[digits + 2] == '#';
    buffer[sizeof(buffer) - 1] = '\0';
    return std::string(buffer);
}

static std::string hex8(uint8_t value, bool &keptToItsBytes) { return hexOf(value, 2, keptToItsBytes); }
static std::string hex16(uint16_t value, bool &keptToItsBytes) { return hexOf(value, 4, keptToItsBytes); }

// The upper-case digits Serial.print(value, HEX) writes, with zeros in front up to `digits`
static std::string paddedHex(uint32_t value, int digits)
{
    char text[12];
    snprintf(text, sizeof(text), "%0*X", digits, (unsigned)value);
    return std::string(text);
}

static void testHexStrings()
{
    bool kept = false;

    printf("uint8ToHex\n");

    CHECK(hex8(0x00, kept) == "00" && kept, "0 is two zeros");
    CHECK(hex8(0xFF, kept) == "FF" && kept, "255 is FF, in upper case as Serial.print(value, HEX) writes it");
    CHECK(hex8(0x0A, kept) == "0A" && hex8(0x01, kept) == "01", "a value below 0x10 has a leading zero");
    CHECK(hex8(0xB0, kept) == "B0" && hex8(0x5C, kept) == "5C", "the high nibble is the first digit");
    CHECK(uint8ToHex(0xA5, nullptr) == nullptr, "without a buffer there is no string");

    bool allRead = true;
    bool allKept = true;
    for (uint16_t value = 0; value <= 0xFF; value++)
    {
        allRead = allRead && hex8((uint8_t)value, kept) == paddedHex(value, 2);
        allKept = allKept && kept;
    }
    CHECK(allRead, "each of the 256 values is two upper-case hex digits that read as the value");
    CHECK(allKept, "the buffer is returned, ends after the second digit and is not written behind its 3 bytes");

    printf("uint16ToHex\n");

    CHECK(hex16(0x0000, kept) == "0000" && kept, "0 is four zeros");
    CHECK(hex16(0xFFFF, kept) == "FFFF" && kept, "65535 is FFFF");
    CHECK(hex16(0x000F, kept) == "000F" && hex16(0x00F0, kept) == "00F0" && hex16(0x0F00, kept) == "0F00" && hex16(0xF000, kept) == "F000", "each nibble is a digit of its own, the highest first");
    CHECK(hex16(0x3C00, kept) == "3C00", "0x3C00, the first address of video memory, reads as it is written in hex");
    CHECK(hex16(0xB078, kept) == "B078", "the checksum of ROM A of Level II BASIC 1.3 reads as the ROM sketches print it");
    CHECK(uint16ToHex(0x3C00, nullptr) == nullptr, "without a buffer there is no string");

    allRead = true;
    allKept = true;
    bool bytesInOrder = true;
    for (uint32_t value = 0; value <= 0xFFFF; value++)
    {
        bool unused = false;
        std::string text = hex16((uint16_t)value, kept);

        allRead = allRead && text == paddedHex(value, 4);
        allKept = allKept && kept;
        bytesInOrder = bytesInOrder && text == hex8((uint8_t)(value >> 8), unused) + hex8((uint8_t)(value & 0xFF), unused);
    }
    CHECK(allRead, "each of the 65536 values is four upper-case hex digits that read as the value");
    CHECK(allKept, "the buffer is returned, ends after the fourth digit and is not written behind its 5 bytes");
    CHECK(bytesInOrder, "and is the string of its high byte followed by that of its low byte");
}

static void testStatusCharacters()
{
    printf("pinStatus and busStatus\n");

    CHECK(pinStatus(true) == 'o', "a pin that is an output is 'o'");
    CHECK(pinStatus(false) == 'i', "a pin that is an input is 'i'");

    CHECK(busStatus(0xFF) == 'o', "eight outputs are 'o'");
    CHECK(busStatus(0x00) == 'i', "eight inputs are 'i'");
    CHECK(busStatus(0xFE) == '?' && busStatus(0x7F) == '?', "one input among the outputs, at either end, is '?'");
    CHECK(busStatus(0x01) == '?' && busStatus(0x80) == '?', "one output among the inputs, at either end, is '?'");
    CHECK(busStatus(0xF0) == '?' && busStatus(0x0F) == '?', "half a bus each way is '?'");

    uint16_t outputs = 0;
    uint16_t inputs = 0;
    uint16_t mixed = 0;
    bool sameAsWideBus = true;
    for (uint16_t value = 0; value <= 0xFF; value++)
    {
        char status = busStatus((uint8_t)value);
        outputs += (status == 'o') ? 1 : 0;
        inputs += (status == 'i') ? 1 : 0;
        mixed += (status == '?') ? 1 : 0;

        // Sixteen pins whose two bytes are set alike are one way exactly when eight are
        sameAsWideBus = sameAsWideBus && busStatus16((uint16_t)(value * 0x0101u)) == status;
    }
    CHECK(outputs == 1 && inputs == 1 && mixed == 254, "of all 256 direction values one is 'o', one is 'i' and the other 254 are '?'");
    CHECK(sameAsWideBus, "a 16-bit bus with both bytes set alike has the status of one of them");
    CHECK(busStatus(0xFF) == pinStatus(true) && busStatus(0x00) == pinStatus(false), "a bus that is all one way has the character of a pin that way");
}

static void testBusStatus16()
{
    printf("busStatus16\n");

    CHECK(busStatus16(0xFFFF) == 'o', "all 16 pins as outputs are 'o'");
    CHECK(busStatus16(0x0000) == 'i', "all 16 pins as inputs are 'i'");
    CHECK(busStatus16(0x00FF) == '?', "A0-A7 as outputs and A8-A15 as inputs are '?', not 'o'");
    CHECK(busStatus16(0xFF00) == '?', "A8-A15 as outputs and A0-A7 as inputs are '?', not 'i'");
    CHECK(busStatus16(0x0100) == '?', "one output in the high byte is '?'");
    CHECK(busStatus16(0xFEFF) == '?', "one input in the high byte is '?'");

    bool onlyTwoAreKnown = true;
    for (uint32_t value = 0; value <= 0xFFFF; value++)
    {
        char expected = (value == 0xFFFF) ? 'o' : (value == 0 ? 'i' : '?');
        onlyTwoAreKnown = onlyTwoAreKnown && busStatus16((uint16_t)value) == expected;
    }
    CHECK(onlyTwoAreKnown, "of all 65536 direction values only 0xFFFF is 'o' and only 0 is 'i'");
}

// A text as a logger sends it: with a carriage return in front of every
// character needsCarriageReturn() asks for one. `afterCarriageReturn` is the
// state the logger keeps from one write to the next.
static std::string withLineEnds(const std::string &text, bool &afterCarriageReturn)
{
    std::string sent;
    for (char c : text)
    {
        if (needsCarriageReturn(c, afterCarriageReturn))
        {
            sent += '\r';
        }
        sent += c;
    }
    return sent;
}

// The same for a text that is sent in one piece by a logger that has sent nothing yet
static std::string withLineEnds(const std::string &text)
{
    bool afterCarriageReturn = false;
    return withLineEnds(text, afterCarriageReturn);
}

// A text with every line feed that does not follow a carriage return made a
// CR LF, written out with no state: the character before is looked at instead
static std::string lineEndsByLookingBack(const std::string &text)
{
    std::string sent;
    for (size_t i = 0; i < text.size(); i++)
    {
        if (text[i] == '\n' && (i == 0 || text[i - 1] != '\r'))
        {
            sent += '\r';
        }
        sent += text[i];
    }
    return sent;
}

static void testNeedsCarriageReturn()
{
    printf("needsCarriageReturn\n");

    CHECK(withLineEnds("a\nb") == "a\r\nb", "a line feed alone gets a carriage return in front of it");
    CHECK(withLineEnds("a\r\nb") == "a\r\nb", "a line feed that follows a carriage return gets none");
    CHECK(withLineEnds("\n") == "\r\n", "a line feed that is the first character sent gets one: the state starts out false");
    CHECK(withLineEnds("\n\n") == "\r\n\r\n", "each of two line feeds in a row gets its own");
    CHECK(withLineEnds("\r\n\n") == "\r\n\r\n", "the line feed of a CR LF does not count as a carriage return for the next one");
    CHECK(withLineEnds("\r\r\n") == "\r\r\n", "after two carriage returns the line feed still follows one");
    CHECK(withLineEnds("\ra\n") == "\ra\r\n", "a carriage return further back does not count");
    CHECK(withLineEnds("a\rb") == "a\rb" && withLineEnds("\r") == "\r", "a carriage return alone is left as it is");
    CHECK(withLineEnds("") == "" && withLineEnds("plain") == "plain", "no text and text without a line end are left as they are");

    // The state is all a logger keeps between two calls of write()
    bool state = false;
    std::string pieces = withLineEnds("a\r", state);
    CHECK(state, "after a carriage return the state is set");
    pieces += withLineEnds("\n", state);
    CHECK(pieces == "a\r\n" && !state, "CR and LF sent in separate pieces stay one CR LF, and the state is cleared");

    // Every character from either state: only a line feed can need a carriage
    // return, and only a carriage return leaves the state set
    bool onlyLineFeedNeeds = true;
    bool onlyReturnSets = true;
    for (int value = 0; value < 256; value++)
    {
        const char c = (char)value;
        for (int before = 0; before < 2; before++)
        {
            bool afterCarriageReturn = (before == 1);
            bool needed = needsCarriageReturn(c, afterCarriageReturn);

            onlyLineFeedNeeds = onlyLineFeedNeeds && needed == (c == '\n' && before == 0);
            onlyReturnSets = onlyReturnSets && afterCarriageReturn == (c == '\r');
        }
    }
    CHECK(onlyLineFeedNeeds, "of all 256 characters only a line feed needs a carriage return, and only when none came before it");
    CHECK(onlyReturnSets, "and only a carriage return leaves the state set, whatever it was");

    // Every text of up to 7 characters out of 'a', CR and LF, whole and cut
    // in two at every place
    static const char ALPHABET[] = {'a', '\r', '\n'};
    bool everyLineEndsInCRLF = true;
    bool nothingElseChanged = true;
    bool sameInTwoPieces = true;
    uint32_t texts = 0;
    for (uint8_t length = 0; length <= 7; length++)
    {
        uint32_t combinations = 1;
        for (uint8_t i = 0; i < length; i++)
        {
            combinations *= 3;
        }

        for (uint32_t number = 0; number < combinations; number++)
        {
            std::string text;
            for (uint32_t rest = number, i = 0; i < length; i++, rest /= 3)
            {
                text += ALPHABET[rest % 3];
            }
            texts++;

            const std::string sent = withLineEnds(text);
            for (size_t i = 0; i < sent.size(); i++)
            {
                everyLineEndsInCRLF = everyLineEndsInCRLF && (sent[i] != '\n' || (i > 0 && sent[i - 1] == '\r'));
            }
            nothingElseChanged = nothingElseChanged && sent == lineEndsByLookingBack(text);

            for (size_t cut = 0; cut <= text.size(); cut++)
            {
                bool afterCarriageReturn = false;
                std::string inPieces = withLineEnds(text.substr(0, cut), afterCarriageReturn);
                inPieces += withLineEnds(text.substr(cut), afterCarriageReturn);
                sameInTwoPieces = sameInTwoPieces && inPieces == sent;
            }
        }
    }
    CHECK(texts == 3280, "3280 texts of up to 7 characters are tried");
    CHECK(everyLineEndsInCRLF, "in every one of them each line feed that is sent follows a carriage return");
    CHECK(nothingElseChanged, "nothing is added but a carriage return in front of a line feed that had none");
    CHECK(sameInTwoPieces, "and a text sent in two pieces, cut at any place, comes out as the text sent whole");
}

static void testFlashBuffer()
{
    printf("FlashBuffer\n");

    static const char TITLE[] = "Hello, Model 1";
    {
        const __FlashStringHelper *inFlash = reinterpret_cast<const __FlashStringHelper *>(TITLE);
        FlashBuffer first(inFlash);
        FlashBuffer second(inFlash);
        CHECK(first.valid() && first.c_str() != nullptr, "a flash string is copied");
        CHECK(first.valid() && strcmp(first.c_str(), TITLE) == 0, "the copy holds the text, terminating zero included");
        CHECK(first.valid() && first.c_str() != TITLE, "and is not the flash string itself");
        CHECK(second.valid() && first.c_str() != second.c_str() && strcmp(second.c_str(), TITLE) == 0, "two buffers of one flash string each hold a copy of their own");
    }
    {
        FlashBuffer empty(F(""));
        CHECK(empty.valid() && empty.c_str() != nullptr && empty.c_str()[0] == '\0', "an empty flash string is copied as an empty string, which is not a failed copy");
    }
    {
        FlashBuffer none(nullptr);
        CHECK(!none.valid() && none.c_str() == nullptr, "no flash string gives no copy: not valid, and a null pointer for the text");
    }
    {
        // Longer than the 255 bytes a log message is formatted into
        const std::string longText(1000, 'x');
        FlashBuffer copy(reinterpret_cast<const __FlashStringHelper *>(longText.c_str()));
        CHECK(copy.valid() && longText == copy.c_str(), "a text of 1000 characters is copied whole");
    }

    // Each buffer frees its copy at the end of its scope. That is what the
    // SANITIZE=1 run looks at: it reports a copy that is written past its end
    // or, where the host has a leak check, one that is never freed.
    int held = 0;
    for (int i = 0; i < 1000; i++)
    {
        FlashBuffer copy(F("built and freed a thousand times"));
        held += (copy.valid() && strcmp(copy.c_str(), "built and freed a thousand times") == 0) ? 1 : 0;
    }
    CHECK(held == 1000, "a buffer built a thousand times in a loop holds its text every time");
}

// normalizePath() into the first `size` bytes of a buffer whose other bytes
// are marked; `untouched` says whether those are still as they were
static bool normalizesInto(const char *path, size_t size, const char *expected, bool &untouched)
{
    char buffer[16];
    memset(buffer, '#', sizeof(buffer));

    bool fits = normalizePath(path, buffer, size);

    untouched = true;
    for (size_t i = size; i < sizeof(buffer); i++)
    {
        untouched = untouched && buffer[i] == '#';
    }
    return fits && strcmp(buffer, expected) == 0;
}

static void testSmallestPathBuffers()
{
    bool untouched = false;

    printf("normalizePath into the smallest buffers\n");

    // "/" and its terminating zero are the least a result takes
    CHECK(normalizesInto("/", 2, "/", untouched) && untouched, "the top folder fits a buffer of 2 bytes");
    CHECK(normalizesInto("", 2, "/", untouched) && untouched, "so does the top folder an empty path becomes");
    CHECK(normalizesInto("/..", 2, "/", untouched) && untouched, "and the one a climb above it is held at");
    CHECK(normalizesInto("////", 2, "/", untouched) && normalizesInto("./././.", 2, "/", untouched), "separators alone and dot segments alone are the top folder");
    CHECK(!normalizesInto("/a", 2, "/a", untouched) && untouched, "a name of one character does not fit 2 bytes, and nothing is written behind them");
    CHECK(normalizesInto("/a", 3, "/a", untouched) && untouched, "it fits 3");

    char buffer[4] = {'#', '#', '#', '#'};
    CHECK(!normalizePath("/a", buffer, 0) && buffer[0] == '#', "a buffer of no size is refused and not written to");
    CHECK(!normalizePath("/", buffer, 1) && !normalizePath("", buffer, 1), "a buffer of 1 byte holds no path, not even the top folder");

    // A dot is a segment only when it is the whole segment
    CHECK(normalizesInto("/a/...", 16, "/a/...", untouched) && normalizesInto("/.h/..x/y../z.", 16, "/.h/..x/y../z.", untouched), "three dots, and names that begin or end with dots, are names");
    CHECK(normalizesInto("/a/b/c/../../..", 16, "/", untouched) && normalizesInto("/a/b/c/../../../..", 16, "/", untouched), "climbing back to the top, and one step further, is the top folder");
}

// What a path comes to, worked out on a list of names
static std::string resolvedPath(const std::string &path)
{
    std::vector<std::string> names;
    size_t at = 0;
    while (at < path.size())
    {
        size_t end = path.find('/', at);
        if (end == std::string::npos)
        {
            end = path.size();
        }
        const std::string name = path.substr(at, end - at);
        at = end + 1;

        if (name == "..")
        {
            if (!names.empty())
            {
                names.pop_back();
            }
        }
        else if (!name.empty() && name != ".")
        {
            names.push_back(name);
        }
    }

    std::string result;
    for (size_t i = 0; i < names.size(); i++)
    {
        result += "/" + names[i];
    }
    return result.empty() ? "/" : result;
}

// A path is refused only when what it comes to does not fit. Names that a
// later ".." takes away again take no room, however long they are.
static void testPathsThatShrink()
{
    bool untouched = false;

    printf("normalizePath with names that a parent segment removes\n");

    CHECK(normalizesInto("/a/..", 2, "/", untouched) && untouched, "a name and the step back out of it are the top folder, in the 2 bytes that takes");
    CHECK(normalizesInto("/a/bb/../c", 5, "/a/c", untouched) && untouched, "a name that is left again does not count against the 5 bytes of the result");
    CHECK(normalizesInto("/abcdefgh/../x", 3, "/x", untouched) && untouched, "nor does one that is longer than the whole buffer");
    CHECK(normalizesInto("/a/bbbb/cccc/../../d", 5, "/a/d", untouched) && untouched, "two names that did not fit are left by two steps back");
    CHECK(normalizesInto("/a/bbbb/c/../..", 5, "/a", untouched) && untouched, "a short name below one that did not fit is left with it");
    CHECK(normalizesInto("/a/bbbb/./..", 5, "/a", untouched) && normalizesInto("/a/bbbb//..//", 5, "/a", untouched), "dot segments and separators between the name and the step back change nothing");
    CHECK(normalizesInto("/bbbb/../..", 2, "/", untouched) && normalizesInto("/a/bbbb/../../..", 3, "/", untouched), "steps back past the names that did not fit go on to the top folder and stop there");

    // What is still there at the end has to fit
    CHECK(!normalizesInto("/a/bbbb/c", 5, "/a/bbbb/c", untouched) && untouched, "a short name below one that did not fit does not make the path fit");
    CHECK(!normalizesInto("/a/bbbb/c/..", 5, "/a/bbbb", untouched) && untouched, "one step back out of two names leaves the one that does not fit");
    CHECK(!normalizesInto("/a/bbbb/../cccc", 5, "/a/cccc", untouched) && untouched, "a name that does not fit behind one that was removed is refused");

    // Every path of up to six segments out of three names, "." and "..",
    // into every buffer from 2 to 14 bytes
    const char *const segments[5] = {"a", "bb", "cccc", ".", ".."};
    long tried = 0;
    bool refusedOnlyWhenTooLong = true;
    bool resultIsThePath = true;
    bool keptToTheBuffer = true;
    bool rootRefusesParents = true;
    bool rootIsThePath = true;
    for (int count = 1; count <= 6; count++)
    {
        int combinations = 1;
        for (int i = 0; i < count; i++)
        {
            combinations *= 5;
        }
        for (int combination = 0; combination < combinations; combination++)
        {
            std::string path;
            bool hasParent = false;
            int rest = combination;
            for (int i = 0; i < count; i++)
            {
                path += std::string("/") + segments[rest % 5];
                hasParent = hasParent || rest % 5 == 4;
                rest /= 5;
            }
            const std::string expected = resolvedPath(path);

            for (size_t size = 2; size <= 14; size++)
            {
                char buffer[16];
                const bool shouldFit = expected.size() + 1 <= size;

                memset(buffer, '#', sizeof(buffer));
                const bool fits = normalizePath(path.c_str(), buffer, size);
                refusedOnlyWhenTooLong = refusedOnlyWhenTooLong && fits == shouldFit;
                resultIsThePath = resultIsThePath && (!fits || expected == buffer);
                for (size_t i = size; i < sizeof(buffer); i++)
                {
                    keptToTheBuffer = keptToTheBuffer && buffer[i] == '#';
                }

                // The folder a browser is confined to is never one that a
                // parent segment leads to, whatever the buffer holds
                memset(buffer, '#', sizeof(buffer));
                const bool isRoot = normalizeRootPath(path.c_str(), buffer, size);
                if (hasParent)
                {
                    rootRefusesParents = rootRefusesParents && !isRoot && buffer[0] == '\0';
                }
                else
                {
                    rootIsThePath = rootIsThePath && isRoot == shouldFit && (isRoot ? expected == buffer : buffer[0] == '\0');
                }
                for (size_t i = size; i < sizeof(buffer); i++)
                {
                    keptToTheBuffer = keptToTheBuffer && buffer[i] == '#';
                }
                tried++;
            }
        }
    }
    CHECK(tried == 253890, "19530 paths of up to six segments are tried in 13 buffer sizes");
    CHECK(refusedOnlyWhenTooLong, "every one of them is refused when what it comes to does not fit, and only then");
    CHECK(resultIsThePath, "and comes out as the names that are left, in their order");
    CHECK(keptToTheBuffer, "nothing is written behind the buffer, by either function");

    printf("normalizeRootPath into the same buffers\n");

    char out[8];
    memset(out, '#', sizeof(out));
    CHECK(!normalizeRootPath("/a/..", out, 2) && out[0] == '\0' && out[2] == '#', "a root that steps back to the top folder is refused, not taken for the top folder, in 2 bytes as in any");
    memset(out, '#', sizeof(out));
    CHECK(!normalizeRootPath("/a/bb/../c", out, 5) && out[0] == '\0' && out[5] == '#', "and so is one whose result would fit the 5 bytes");
    CHECK(rootRefusesParents, "none of the paths with a parent segment is a root, in any buffer, and each leaves no path behind");
    CHECK(rootIsThePath, "a path without one is the root when it fits and leaves no path behind when it does not");
    memset(out, '#', sizeof(out));
    CHECK(normalizeRootPath("/a/./b", out, 5) && strcmp(out, "/a/b") == 0 && out[5] == '#', "a dot segment takes no room: /a/./b fills 5 bytes exactly");
    memset(out, '#', sizeof(out));
    CHECK(normalizeRootPath("//a//b//", out, 5) && strcmp(out, "/a/b") == 0 && out[5] == '#', "nor do separators");
    memset(out, '#', sizeof(out));
    CHECK(!normalizeRootPath("/a/./bc", out, 5) && out[0] == '\0' && out[5] == '#', "one character more is refused");
    memset(out, '#', sizeof(out));
    CHECK(normalizeRootPath("/.", out, 2) && strcmp(out, "/") == 0 && out[2] == '#', "the top folder written with a dot is the top folder, in 2 bytes");
}

int main()
{
    testBinaryStrings();
    testHexStrings();
    testStatusCharacters();
    testBusStatus16();
    testNeedsCarriageReturn();
    testFlashBuffer();
    testPathsThatShrink();
    testSmallestPathBuffers();

    return checkSummary();
}
