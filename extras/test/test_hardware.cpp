/*
 * test_hardware.cpp - Native tests for the pure helpers behind the hardware classes
 *
 * Model1 and the classes built on it reach AVR registers and cannot run on the
 * host. The arithmetic they depend on sits in utils as free functions on plain
 * types, and is tested here.
 *
 * Run with: make -C extras/test
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "utils.h"
#include "check.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// Walks a range the way Model1::dumpMemoryToSD() does and reports how many
// bytes and chunks it covered. Returns false if the walk did not terminate.
static bool walkRange(uint32_t total, uint16_t chunkSize, uint32_t &covered, uint32_t &chunks)
{
    covered = 0;
    chunks = 0;

    for (uint32_t offset = 0;; offset += chunkSize)
    {
        uint16_t length = chunkLength(offset, total, chunkSize);
        if (length == 0)
        {
            break;
        }

        covered += length;
        if (++chunks > 70000u)
        {
            return false;
        }
    }

    return true;
}

static void testChunkLengthFullAddressSpace()
{
    printf("chunkLength over the whole address space\n");

    // The Model 1 address space holds 65536 bytes, one more than a 16-bit
    // length can name.
    const uint32_t ADDRESS_SPACE = 65536;

    CHECK(chunkLength(0, ADDRESS_SPACE, 64) == 64, "65536 bytes start with a full chunk");
    CHECK(chunkLength(65472, ADDRESS_SPACE, 64) == 64, "the chunk that ends at 0xFFFF is full");
    CHECK(chunkLength(65535, ADDRESS_SPACE, 64) == 1, "byte 0xFFFF belongs to the range");
    CHECK(chunkLength(ADDRESS_SPACE, ADDRESS_SPACE, 64) == 0, "the range ends after 65536 bytes");

    uint32_t covered = 0;
    uint32_t chunks = 0;

    CHECK(walkRange(ADDRESS_SPACE, 64, covered, chunks), "64-byte walk of 65536 terminates");
    CHECK(covered == ADDRESS_SPACE, "64-byte walk covers all 65536 bytes");
    CHECK(chunks == 1024, "64-byte walk takes 1024 chunks");

    CHECK(walkRange(ADDRESS_SPACE, 60, covered, chunks), "60-byte walk of 65536 terminates");
    CHECK(covered == ADDRESS_SPACE, "60-byte walk covers all 65536 bytes");

    // A 16-bit total still walks as before
    CHECK(walkRange(65535, 64, covered, chunks), "64-byte walk of 65535 terminates");
    CHECK(covered == 65535, "64-byte walk of 65535 covers every byte");
    CHECK(chunkLength(65472, 65535, 64) == 63, "65535 bytes end with a 63-byte chunk");
}

// The 64 KB of a Model 1, with a different value in every byte of a short range
static std::vector<uint8_t> numberedMemory()
{
    std::vector<uint8_t> memory(65536);
    for (uint32_t i = 0; i < 65536; i++)
    {
        memory[i] = (uint8_t)(i * 31 + (i >> 8) * 7 + 1);
    }
    return memory;
}

// Copies as Model1::copyMemory() does: one byte at a time, in the order the
// helper asks for, with addresses that wrap at 64 KB. Returns false for the
// copy it refuses.
static bool copyAsModel1(std::vector<uint8_t> &memory, uint16_t source, uint16_t destination, uint16_t length)
{
    bool backward = copyOverlapsAhead(source, destination, length);
    if (backward && copyOverlapsAhead(destination, source, length))
    {
        return false;
    }

    for (uint16_t i = 0; i < length; i++)
    {
        uint16_t offset = backward ? (uint16_t)(length - 1 - i) : i;
        memory[(uint16_t)(destination + offset)] = memory[(uint16_t)(source + offset)];
    }
    return true;
}

// Whether a copy left the destination holding what the source held before it,
// and every byte outside the destination as it was
static bool copyIsExact(uint16_t source, uint16_t destination, uint16_t length)
{
    std::vector<uint8_t> before = numberedMemory();
    std::vector<uint8_t> memory = before;

    if (!copyAsModel1(memory, source, destination, length))
    {
        return false;
    }

    std::vector<uint8_t> expected = before;
    for (uint16_t i = 0; i < length; i++)
    {
        expected[(uint16_t)(destination + i)] = before[(uint16_t)(source + i)];
    }
    return memory == expected;
}

static void testCopyOverlap()
{
    printf("copyOverlapsAhead\n");

    CHECK(!copyOverlapsAhead(0x3C00, 0x3D00, 64), "ranges apart do not overlap");
    CHECK(!copyOverlapsAhead(0x3D00, 0x3C00, 64), "ranges apart do not overlap, destination below");
    CHECK(copyOverlapsAhead(0x3C00, 0x3C01, 63), "a destination one byte up overlaps ahead");
    CHECK(!copyOverlapsAhead(0x3C01, 0x3C00, 63), "a destination one byte down does not");
    CHECK(copyOverlapsAhead(0x3C00, 0x3C3F, 64), "a destination on the last source byte overlaps ahead");
    CHECK(!copyOverlapsAhead(0x3C00, 0x3C40, 64), "a destination right after the source does not");
    CHECK(!copyOverlapsAhead(0x3C00, 0x3C00, 64), "the same address is not ahead");
    CHECK(!copyOverlapsAhead(0x3C00, 0x3C01, 0), "nothing overlaps when nothing is copied");
    CHECK(!copyOverlapsAhead(0x3C00, 0x3C01, 1), "one byte never overlaps the next");

    // The sum of address and length wraps at 16 bits; the distance does not care
    CHECK(copyOverlapsAhead(0xFFF0, 0xFFF8, 0x20), "overlap is seen in a range that runs past 0xFFFF");
    CHECK(copyOverlapsAhead(0xFFF8, 0x0004, 0x20), "a destination past the wrap is ahead of a source before it");
    CHECK(!copyOverlapsAhead(0x0004, 0xFFF8, 0x20), "and that source is not ahead of that destination");
    CHECK(!copyOverlapsAhead(0xFFF8, 0x0018, 0x20), "a destination right after a wrapping source does not overlap");
    CHECK(copyOverlapsAhead(0x0000, 0xFFFF, 0xFFFF) == false, "65535 bytes back by one: the destination is the last byte before the source");
    CHECK(copyOverlapsAhead(0x0000, 0x0001, 0xFFFF), "65535 bytes up by one overlap ahead");

    printf("copies in the order copyOverlapsAhead asks for\n");

    CHECK(copyIsExact(0x3C00, 0x3C01, 63), "a line moved right by one keeps every character");
    CHECK(copyIsExact(0x3C01, 0x3C00, 63), "a line moved left by one keeps every character");
    CHECK(copyIsExact(0x3C40, 0x3C00, 960), "a screen scrolled up by a row is exact");
    CHECK(copyIsExact(0x3C00, 0x3C40, 960), "a screen scrolled down by a row is exact");
    CHECK(copyIsExact(0x4000, 0x4001, 0x1000), "4 KB moved up by one is exact");
    CHECK(copyIsExact(0x4000, 0x4FFF, 0x1000), "4 KB moved up onto its last byte is exact");
    CHECK(copyIsExact(0x4000, 0x5000, 0x1000), "4 KB moved to the range right after it is exact");
    CHECK(copyIsExact(0x4000, 0x8000, 0x1000), "4 KB moved to a range apart is exact");
    CHECK(copyIsExact(0xFFF0, 0xFFF8, 0x20), "an overlapping copy that runs past 0xFFFF is exact");
    CHECK(copyIsExact(0xFFF8, 0xFFF0, 0x20), "and so is the copy the other way");
    CHECK(copyIsExact(0xFFF8, 0x0004, 0x20), "a copy from before the wrap to after it is exact");
    CHECK(copyIsExact(0x0004, 0xFFF8, 0x20), "a copy from after the wrap to before it is exact");
    CHECK(copyIsExact(0x0000, 0x0001, 0x8000), "32 KB moved up by one is exact");

    // Every small geometry, in both directions and across the wrap
    bool allExact = true;
    for (uint16_t length = 1; length <= 12 && allExact; length++)
    {
        for (int distance = -14; distance <= 14 && allExact; distance++)
        {
            if (distance == 0)
            {
                continue;
            }
            allExact = copyIsExact(0x4000, (uint16_t)(0x4000 + distance), length) &&
                       copyIsExact(0xFFFA, (uint16_t)(0xFFFA + distance), length);
        }
    }
    CHECK(allExact, "every copy of 1 to 12 bytes over a distance of up to 14 is exact, also across the wrap");

    // A range longer than half the address space can wrap onto itself at both
    // ends. No single pass copies that, in either direction.
    CHECK(copyOverlapsAhead(0x0000, 0x8000, 0x9000) && copyOverlapsAhead(0x8000, 0x0000, 0x9000), "36 KB moved by 32 KB overlap at both ends");
    std::vector<uint8_t> memory = numberedMemory();
    CHECK(!copyAsModel1(memory, 0x0000, 0x8000, 0x9000), "and that copy is refused");
    CHECK(memory == numberedMemory(), "without a byte changed");
    CHECK(!(copyOverlapsAhead(0x0000, 0x8000, 0x8000) || copyOverlapsAhead(0x8000, 0x0000, 0x8000)), "exactly half the address space moved by half does not overlap");
}

// Cuts a text into parts as Model1::logState() does
static std::vector<std::string> partsOf(const char *text, uint16_t maxLength)
{
    std::vector<std::string> parts;
    const char *part = text;

    while (*part && parts.size() < 1000)
    {
        uint16_t length = textPartLength(part, maxLength);
        if (length == 0)
        {
            break;
        }

        parts.push_back(std::string(part, length));
        part += length;
        if (part[0] == ',' && part[1] == ' ')
        {
            part += 2;
        }
    }

    return parts;
}

static std::string joined(const std::vector<std::string> &parts)
{
    std::string text;
    for (size_t i = 0; i < parts.size(); i++)
    {
        text += (i ? ", " : "") + parts[i];
    }
    return text;
}

static void testTextPartLength()
{
    printf("textPartLength\n");

    CHECK(textPartLength("A<1>, B<2>", 100) == 10, "a text that fits is one part");
    CHECK(textPartLength("A<1>, B<2>", 10) == 10, "a text of exactly the limit is one part");
    CHECK(textPartLength("A<1>, B<2>", 9) == 4, "one character too long is cut before the separator");
    CHECK(textPartLength("A<1>, B<2>, C<3>", 10) == 10, "a separator right at the limit is a place to cut");
    CHECK(textPartLength("A<1>, B<2>, C<3>", 11) == 10, "the cut is the last separator in reach");
    CHECK(textPartLength("A<1>, B<2>, C<3>", 4) == 4, "the first field alone is a part");
    CHECK(textPartLength("ABCDEFGHIJ", 4) == 4, "a text with no separator is cut at the limit");
    CHECK(textPartLength(", A<1>, B<2>", 3) == 3, "a leading separator is not a place to cut");
    CHECK(textPartLength("", 100) == 0, "an empty text has no part");
    CHECK(textPartLength(nullptr, 100) == 0, "a missing text has no part");
    CHECK(textPartLength("A<1>, B<2>", 0) == 0, "a limit of 0 takes nothing");

    // What Model1::getState() builds: 220 characters, more than the 127 a log
    // line through the flash format path holds
    const char *state = "Mut<T>, RfshEn<F>, RfshRow<  0>, RD<o>(1), WR<o>(1), IN<o>(1), OUT<o>(1), "
                        "ADDR<o-w>(0011110000000000), DATA<i-r>(00100000), RAS<o>(1), CAS<o>(1), MUX<o>(0), "
                        "SYS_RES<i>(1), INT_ACK<i>(1), INT<o>(1), TEST<o>(0), WAIT<o>(1)";
    const uint16_t LIMIT = 100;

    std::vector<std::string> parts = partsOf(state, LIMIT);
    bool everyPartFits = !parts.empty();
    for (size_t i = 0; i < parts.size(); i++)
    {
        everyPartFits = everyPartFits && !parts[i].empty() && parts[i].size() <= LIMIT;
    }

    CHECK(strlen(state) == 220, "the state text is 220 characters");
    CHECK(everyPartFits, "every part of the state fits the limit");
    CHECK(parts.size() == 3, "the state takes three parts");
    CHECK(joined(parts) == state, "the parts put together are the state, nothing lost");
    CHECK(!parts.empty() && parts.back().find("WAIT<o>(1)") != std::string::npos, "the last part ends with the WAIT field");
    CHECK(!parts.empty() && parts.front() == "Mut<T>, RfshEn<F>, RfshRow<  0>, RD<o>(1), WR<o>(1), IN<o>(1), OUT<o>(1)", "the first part ends at a field, not inside one");

    // Any limit gives parts that fit and lose nothing
    bool anyLimitWorks = true;
    for (uint16_t limit = 1; limit <= 230 && anyLimitWorks; limit++)
    {
        std::vector<std::string> cut = partsOf(state, limit);
        size_t characters = 0;
        for (size_t i = 0; i < cut.size(); i++)
        {
            anyLimitWorks = anyLimitWorks && !cut[i].empty() && cut[i].size() <= limit;
            characters += cut[i].size();
        }
        // Only separators may be missing between the parts
        anyLimitWorks = anyLimitWorks && characters <= strlen(state) && characters + 2 * cut.size() >= strlen(state);
    }
    CHECK(anyLimitWorks, "with every limit from 1 to 230 the parts fit and only drop separators");
}

int main()
{
    testChunkLengthFullAddressSpace();
    testCopyOverlap();
    testTextPartLength();

    return checkSummary();
}
