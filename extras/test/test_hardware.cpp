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

// What the headers below use of the Arduino core beyond stub/Arduino.h. On the
// host flash and RAM are one address space.
inline void *memcpy_P(void *destination, const void *source, size_t length) { return std::memcpy(destination, source, length); }

#include "ROMSignatures.h"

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

static void testClampIndex()
{
    printf("clampIndex\n");

    CHECK(clampIndex(0, 16) == 0, "the first index of a range stays");
    CHECK(clampIndex(15, 16) == 15, "the last index of a range stays");
    CHECK(clampIndex(16, 16) == 15, "the index after the last comes back to the last");
    CHECK(clampIndex(12, 8) == 7, "row 12 comes back to row 7 of an 8-row viewport");
    CHECK(clampIndex(20, 1) == 0, "a range of one has index 0 only");
    CHECK(clampIndex(255, 64) == 63, "index 255 comes back to the last of 64");
    CHECK(clampIndex(5, 0) == 0, "an empty range gives 0, not 255");
    CHECK(clampIndex(0, 0) == 0, "index 0 of an empty range stays 0");

    bool allInside = true;
    for (uint16_t count = 1; count <= 255; count++)
    {
        for (uint16_t index = 0; index <= 255; index++)
        {
            uint8_t clamped = clampIndex((uint8_t)index, (uint8_t)count);
            uint8_t expected = (index < count) ? (uint8_t)index : (uint8_t)(count - 1);
            allInside = allInside && clamped == expected;
        }
    }
    CHECK(allInside, "every index is kept or brought to the last one, for every range of 1 to 255");
}

// Whether a cursor that starts at the top left of a viewport passes every cell
// once, row by row, and has no cell to move to after the last
static bool cursorWalksViewport(uint8_t width, uint8_t height)
{
    uint8_t x = 0;
    uint8_t y = 0;

    for (uint16_t cell = 0; cell + 1 < (uint16_t)(width * height); cell++)
    {
        if (x != cell % width || y != cell / width || !advanceCursor(x, y, width, height))
        {
            return false;
        }
    }

    return x == width - 1 && y == height - 1 && !advanceCursor(x, y, width, height) && x == 0 && y == height - 1;
}

static void testCursor()
{
    printf("nextCursorRow\n");

    uint8_t y = 0;
    CHECK(nextCursorRow(y, 16) && y == 1, "the first row moves down to the second");
    y = 14;
    CHECK(nextCursorRow(y, 16) && y == 15, "row 14 of 16 moves down to the last row");
    y = 15;
    CHECK(!nextCursorRow(y, 16), "the last row has no row below it");
    CHECK(y == 15, "and the row stays the last row, inside the viewport");
    y = 0;
    CHECK(!nextCursorRow(y, 1) && y == 0, "the row of a one-row viewport is its last");
    y = 12;
    CHECK(!nextCursorRow(y, 8) && y == 7, "a row left past an 8-row viewport comes back to row 7");
    y = 255;
    CHECK(!nextCursorRow(y, 16) && y == 15, "row 255 comes back to the last row and does not wrap to row 0");
    y = 3;
    CHECK(!nextCursorRow(y, 0) && y == 0, "with no rows the row rests at 0");

    printf("advanceCursor\n");

    uint8_t x = 0;
    y = 0;
    CHECK(advanceCursor(x, y, 64, 16) && x == 1 && y == 0, "a cell inside a row is followed by the next column");
    x = 63;
    y = 0;
    CHECK(advanceCursor(x, y, 64, 16) && x == 0 && y == 1, "the end of a row is followed by the start of the next row");
    x = 62;
    y = 15;
    CHECK(advanceCursor(x, y, 64, 16) && x == 63 && y == 15, "the cell before the last is followed by the last cell");
    x = 63;
    y = 15;
    bool moved = advanceCursor(x, y, 64, 16);
    CHECK(!moved, "the last cell of the screen has no next cell");
    CHECK(x == 0 && y == 15, "and the cursor rests at the start of the last row, inside the viewport");
    x = 0;
    y = 0;
    moved = advanceCursor(x, y, 1, 1);
    CHECK(!moved && x == 0 && y == 0, "the one cell of a 1x1 viewport is its last");
    x = 255;
    y = 0;
    CHECK(advanceCursor(x, y, 64, 16) && x == 0 && y == 1, "a column left past the viewport is followed by the next row, not by column 0 of the same row");
    x = 20;
    y = 12;
    moved = advanceCursor(x, y, 64, 8);
    CHECK(moved && x == 21 && y == 7, "a row left past the viewport comes back to the last row inside a row as well");
    x = 63;
    y = 12;
    moved = advanceCursor(x, y, 64, 8);
    CHECK(!moved && x == 0 && y == 7, "a row left past the viewport comes back to the last row at the end of its row");
    x = 5;
    y = 5;
    moved = advanceCursor(x, y, 0, 0);
    CHECK(!moved && x == 0 && y == 0, "with no cells the cursor rests at 0, 0");

    // Whatever the cursor was, the position after a step is a cell of the viewport
    bool alwaysInside = true;
    bool walksEveryCell = true;
    for (uint8_t width = 1; width <= 64; width++)
    {
        for (uint8_t height = 1; height <= 16; height++)
        {
            for (uint16_t startX = 0; startX <= 255; startX += (startX < 66 ? 1 : 63))
            {
                for (uint16_t startY = 0; startY <= 255; startY += (startY < 18 ? 1 : 79))
                {
                    x = (uint8_t)startX;
                    y = (uint8_t)startY;
                    advanceCursor(x, y, width, height);
                    alwaysInside = alwaysInside && x < width && y < height;

                    y = (uint8_t)startY;
                    nextCursorRow(y, height);
                    alwaysInside = alwaysInside && y < height;
                }
            }
            walksEveryCell = walksEveryCell && cursorWalksViewport(width, height);
        }
    }
    CHECK(alwaysInside, "from any cursor, inside the viewport or not, the next position is inside it, for every viewport up to 64x16");
    CHECK(walksEveryCell, "a cursor passes every cell of every viewport up to 64x16 once, row by row, and rests on the last row after the last cell");
}

// The name findROMName() gives, as text; "" when it gives none
static std::string romName(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
    const char *name = findROMName(a, b, c, d);
    return name ? name : "";
}

static void testROMSignatures()
{
    printf("findROMName\n");

    // System-80 ROM-4 and ROM-5 share A, B and C; only ROM-4 names D
    CHECK(romName(0xA74E, 0xDA67, 0x40BA, 0xB4AD) == "System-80-ROM-4 Blue Label", "the checksums of System-80 ROM-4 are ROM-4, not the ROM-5 entry that leaves D open");
    CHECK(romName(0xA74E, 0xDA67, 0x40BA, 0x1234) == "System-80-ROM-5 Black Label", "with any other D they are ROM-5");
    CHECK(romName(0xA74E, 0xDA67, 0x40BA, 0x0000) == "System-80-ROM-5 Black Label", "with a D of 0 they are ROM-5");

    CHECK(romName(0xA94F, 0xDA67, 0x40BA, 0xB4AD) == "System-80-ROM-3 Blue Label", "System-80 ROM-3 is found by its D");
    CHECK(romName(0xA94F, 0xDA67, 0x40BA, 0x1234) == "System-80-ROM-2 Black Label", "System-80 ROM-2 and ROM-1 carry the same checksums: the answer is ROM-2");
    CHECK(romName(0xA1CA, 0xDA45, 0x3DC0, 0x75AA) == "LII v1.3 TEC Kana", "LII v1.3 TEC Kana is found by its D");
    CHECK(romName(0xA1CA, 0xDA45, 0x3DC0, 0x1234) == "LII v1.3 TEC", "LII v1.3 TEC is every other D");
    CHECK(romName(0xAE60, 0xDA45, 0x40BA, 0x1234) == "LII v1.2", "LII v1.2 is found by its C");
    CHECK(romName(0xAE60, 0xDA45, 0x3E3E, 0x1234) == "LII v1.1b", "LII v1.1b is found by its C");
    CHECK(romName(0xAE60, 0xDA45, 0x40E0, 0x1234) == "LII v1.1a", "LII v1.1a is found by its C");
    CHECK(romName(0xB078, 0xDA45, 0x4006, 0xF000) == "LII v1.3", "LII v1.3 is found whatever D reads");

    CHECK(romName(0x1111, 0x2222, 0x3333, 0x4444) == "", "unknown checksums have no name");
    CHECK(romName(0xB078, 0xDA46, 0x4006, 0x0000) == "", "a B that differs is no match");
    CHECK(romName(0xAE60, 0xDA45, 0x1234, 0x0000) == "", "a C that differs from every named C is no match");

    // Only C and D can be left open. A and B are compared as they are
    CHECK(romName(0x5D0C, 0x99C2, 0x1234, 0x5678) == "LI v1.2", "a C and D of 0 in the table stand for any checksum");
    CHECK(romName(0xF6CE, 0x0000, 0x1234, 0x5678) == "LI v1.0", "LI v1.0 is found when B reads 0");
    CHECK(romName(0xF6CE, 0xF000, 0x1234, 0x5678) == "", "a B of 0 in the table is not left open");

    // No entry hides another: each is found by its own checksums, with a value
    // no entry names where it leaves one open. The two that cannot be told
    // apart answer with the first of them.
    const size_t count = sizeof(ROM_SIGNATURES) / sizeof(ROM_SIGNATURES[0]);
    bool everyEntryFound = true;
    size_t twins = 0;
    for (size_t i = 0; i < count; i++)
    {
        const ROMSignature &entry = ROM_SIGNATURES[i];
        const char *exact = findROMName(entry.romA, entry.romB, entry.romC, entry.romD);
        const char *open = findROMName(entry.romA, entry.romB, entry.romC ? entry.romC : 0x0001, entry.romD ? entry.romD : 0x0001);

        if (entry.name == SYS80_ROM1)
        {
            twins += (exact == SYS80_ROM2 && open == SYS80_ROM2) ? 1 : 0;
            continue;
        }
        if (exact != entry.name || open != entry.name)
        {
            printf("    %s is answered as %s / %s\n", entry.name, exact ? exact : "(none)", open ? open : "(none)");
            everyEntryFound = false;
        }
    }
    CHECK(count == 22, "the table holds 22 ROM sets");
    CHECK(everyEntryFound, "every entry is found by its own checksums");
    CHECK(twins == 1, "but System-80 ROM-1, which is answered as ROM-2");
}

int main()
{
    testChunkLengthFullAddressSpace();
    testCopyOverlap();
    testTextPartLength();
    testClampIndex();
    testCursor();
    testROMSignatures();

    return checkSummary();
}
