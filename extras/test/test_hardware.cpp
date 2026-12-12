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
#include <limits>
#include <string>
#include <vector>

#include "ROMSignatures.h"
#include "M1MemoryMap.h"

// KeyboardChangeIterator needs no hardware. Its header expects the String in
// Arduino.h, where the stub has none, so it is compiled into this file, behind
// the String of the stub.
#include <WString.h>
#include "KeyboardChangeIterator.cpp"

// The name of the key an iterator stands on, as text the checks can compare
static std::string keyNameOf(const KeyboardChangeIterator &it)
{
    return it.keyName().c_str();
}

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

static void testChunkLength()
{
    printf("chunkLength\n");

    CHECK(chunkLength(0, 100, 64) == 64, "full chunk at the start");
    CHECK(chunkLength(64, 100, 64) == 36, "short final chunk");
    CHECK(chunkLength(100, 100, 64) == 0, "exhausted at exactly total");
    CHECK(chunkLength(200, 100, 64) == 0, "exhausted past total");
    CHECK(chunkLength(0, 0, 64) == 0, "empty range");
    CHECK(chunkLength(0, 100, 0) == 0, "zero chunk size does not spin");

    // The wrap that made dumpMemoryToSD(0x0000, 65535) restart the range: the
    // last full chunk starts at 65472, and a uint16_t offset stepping past it
    // returned to 0 instead of ending the walk.
    CHECK(chunkLength(65535, 65535, 64) == 0, "walk ends at 65535 rather than wrapping");

    uint32_t covered = 0;
    uint32_t chunks = 0;

    CHECK(walkRange(65535, 32, covered, chunks), "32-byte walk of 65535 terminates");
    CHECK(covered == 65535, "32-byte walk covers every byte exactly once");

    CHECK(walkRange(65472, 64, covered, chunks), "walk of an exact multiple terminates");
    CHECK(covered == 65472, "exact multiple covers every byte");
    CHECK(chunks == 1023, "exact multiple takes the expected iteration count");
}

// The bytes after which a dump of `length` bytes in chunks of 64 logs its
// progress, as "4096 8192 "
static std::string progressPoints(uint32_t length)
{
    std::string points;
    for (uint32_t offset = 0;; offset += 64)
    {
        uint16_t chunk = chunkLength(offset, length, 64);
        if (chunk == 0)
            break;
        if (dumpProgressDue(offset + chunk, length))
            points += std::to_string(offset + chunk) + " ";
    }
    return points;
}

static void testDumpProgress()
{
    printf("dumpProgressDue\n");

    std::string all;
    for (uint32_t written = 4096; written < 65536; written += 4096)
        all += std::to_string(written) + " ";
    CHECK(progressPoints(65536) == all, "a dump of 64 KB logs its progress after every 4096 bytes, 15 times, and not at its end");
    CHECK(progressPoints(13312) == "4096 8192 12288 ", "a dump of the four ROMs, 13312 bytes, logs it three times");
    CHECK(progressPoints(4096).empty(), "a dump of one ROM, 4096 bytes, logs none");
    CHECK(progressPoints(1024).empty(), "nor does a dump of 1024 bytes");
    CHECK(progressPoints(65535).size() == all.size(), "a dump of 65535 bytes, whose last chunk is short, logs as one of 64 KB");
    CHECK(dumpProgressDue(4096, 4097), "a dump of 4097 bytes logs after 4096");
    CHECK(!dumpProgressDue(0, 65536), "nothing before the first byte");
    CHECK(!dumpProgressDue(8192, 8192), "nothing at the end of a dump");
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

// Copies as Model1::copyMemory() does: one byte at a time, in the direction
// copyDirection() gives, with addresses that wrap at 64 KB. Returns false for
// the copy it refuses.
static bool copyAsModel1(std::vector<uint8_t> &memory, uint16_t source, uint16_t destination, uint16_t length)
{
    CopyDirection direction = copyDirection(source, destination, length);
    if (direction == CopyDirection::COPY_REFUSED)
    {
        return false;
    }
    bool backward = (direction == CopyDirection::COPY_BACKWARD);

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

static void testCopyDirection()
{
    printf("copyDirection\n");

    CHECK(copyDirection(0x3C00, 0x3D00, 64) == CopyDirection::COPY_FORWARD, "ranges apart copy forward");
    CHECK(copyDirection(0x3D00, 0x3C00, 64) == CopyDirection::COPY_FORWARD, "ranges apart copy forward, the destination below");
    CHECK(copyDirection(0x3C01, 0x3C00, 63) == CopyDirection::COPY_FORWARD, "a destination one byte down copies forward");
    CHECK(copyDirection(0x3C00, 0x3C40, 64) == CopyDirection::COPY_FORWARD, "a destination right after the source copies forward");
    CHECK(copyDirection(0x0004, 0xFFF8, 0x20) == CopyDirection::COPY_FORWARD, "a destination down across the wrap copies forward");

    CHECK(copyDirection(0x3C00, 0x3C01, 63) == CopyDirection::COPY_BACKWARD, "a destination one byte up copies backward");
    CHECK(copyDirection(0x3C00, 0x3C3F, 64) == CopyDirection::COPY_BACKWARD, "a destination on the last source byte copies backward");
    CHECK(copyDirection(0xFFF0, 0xFFF8, 0x20) == CopyDirection::COPY_BACKWARD, "a destination up in a range that runs past 0xFFFF copies backward");
    CHECK(copyDirection(0xFFF8, 0x0004, 0x20) == CopyDirection::COPY_BACKWARD, "a destination past the wrap inside a source before it copies backward");
    CHECK(copyDirection(0x0000, 0x0001, 0xFFFF) == CopyDirection::COPY_BACKWARD, "65535 bytes up by one copy backward");

    // More than half the address space can overlap itself at both ends
    CHECK(copyDirection(0x0000, 0x8000, 0x9000) == CopyDirection::COPY_REFUSED, "36 KB moved by 32 KB overlap at both ends and are refused");
    CHECK(copyDirection(0x8000, 0x0000, 0x9000) == CopyDirection::COPY_REFUSED, "and so are they the other way");
    CHECK(copyDirection(0xF000, 0x7000, 0x9000) == CopyDirection::COPY_REFUSED, "and a range that wraps onto itself across 0xFFFF");
    CHECK(copyDirection(0x0000, 0x8000, 0x8000) == CopyDirection::COPY_FORWARD, "exactly half the address space moved by half copies forward");
    CHECK(copyDirection(0x8000, 0x0000, 0x8000) == CopyDirection::COPY_FORWARD, "and so it does the other way");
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

    // What Model1::getState() builds with the bus taken: always 228
    // characters, which logState() logs in parts of up to 100
    const char *state = "Mut<T>, RfshEn<F>, RfshRow<  0>, RD<o>(1), WR<o>(1), IN<o>(1), OUT<o>(1), "
                        "ADDR<o-w>(0011110000000000), DATA<i-r>(00100000), RAS<o>(1), CAS<o>(1), MUX<o>(0), "
                        "SYS_RES<i>(1), INT_ACK<i>(1), INT<i>(1), TEST<o>(0), WAIT<i>(1), PWR<1>";
    const uint16_t LIMIT = 100;

    std::vector<std::string> parts = partsOf(state, LIMIT);
    bool everyPartFits = !parts.empty();
    for (size_t i = 0; i < parts.size(); i++)
    {
        everyPartFits = everyPartFits && !parts[i].empty() && parts[i].size() <= LIMIT;
    }

    CHECK(strlen(state) == 228, "the state text is 228 characters");
    CHECK(everyPartFits, "every part of the state fits the limit");
    CHECK(parts.size() == 3, "the state takes three parts");
    CHECK(joined(parts) == state, "the parts put together are the state, nothing lost");
    CHECK(!parts.empty() && parts.back().find("PWR<1>") != std::string::npos, "the last part ends with the PWR field");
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

// Whether a tab from every column of a row of `width` columns writes at least
// one space and ends on a tab stop or at the end of the row, never past it
static bool tabsStayInRow(uint8_t width)
{
    for (uint8_t column = 0; column < width; column++)
    {
        uint16_t end = (uint16_t)(column + tabSpaces(column, width));
        if (end <= column || end > width || (end % 4 != 0 && end != width) || end > (uint16_t)(column + 4))
        {
            return false;
        }
    }

    return true;
}

static void testTabSpaces()
{
    printf("tabSpaces\n");

    CHECK(tabSpaces(0, 64) == 4 && tabSpaces(1, 64) == 3 && tabSpaces(2, 64) == 2 && tabSpaces(3, 64) == 1, "a tab fills up to the next stop, every 4 columns: 4, 3, 2 and 1 spaces from columns 0 to 3");
    CHECK(tabSpaces(4, 64) == 4 && tabSpaces(56, 64) == 4, "from a stop it goes to the one after");
    CHECK(tabSpaces(60, 64) == 4 && tabSpaces(62, 64) == 2 && tabSpaces(63, 64) == 1, "64 columns end on a stop: 4 spaces from column 60, 2 from 62 and 1 from the last column");
    CHECK(tabSpaces(28, 32) == 4 && tabSpaces(31, 32) == 1, "so do 32 columns");
    CHECK(tabSpaces(4, 10) == 4 && tabSpaces(5, 10) == 3, "in 10 columns a tab from column 4 or 5 reaches the stop at column 8");
    CHECK(tabSpaces(8, 10) == 2, "a tab from column 8 of 10 fills columns 8 and 9 and ends with the row, where 4 spaces ran into the next row");
    CHECK(tabSpaces(9, 10) == 1, "from the last column of 10 it is one space, not 3");
    CHECK(tabSpaces(0, 3) == 3 && tabSpaces(2, 3) == 1 && tabSpaces(0, 1) == 1, "a row narrower than a tab is filled to its end: 3 columns from column 0, 1 column");
    CHECK(tabSpaces(10, 10) == 0 && tabSpaces(200, 10) == 0 && tabSpaces(0, 0) == 0, "a column past the row has nothing to fill, and neither has an empty row");
    CHECK(tabsStayInRow(10) && tabsStayInRow(32) && tabsStayInRow(64), "from every column of 10, 32 and 64 a tab writes 1 to 4 spaces and ends on a stop or at the end of the row");

    bool everyWidth = true;
    for (uint16_t width = 1; width <= 255; width++)
    {
        everyWidth = everyWidth && tabsStayInRow((uint8_t)width);
    }
    CHECK(everyWidth, "and so for every width from 1 to 255");
}

static void testVideoCharacterToLocal()
{
    printf("videoCharacterToLocal\n");

    CHECK(videoCharacterToLocal('A') == 'A' && videoCharacterToLocal('z') == 'z' && videoCharacterToLocal('0') == '0' && videoCharacterToLocal(' ') == ' ', "a letter, a digit and a space are themselves");
    CHECK(videoCharacterToLocal(0x00) == '@' && videoCharacterToLocal(0x01) == 'A' && videoCharacterToLocal(0x1A) == 'Z' && videoCharacterToLocal(0x1F) == '_', "the codes below 0x20 are the second copy of '@' to '_'");

    bool textKept = true;
    for (uint16_t code = 0; code < 0x80; code++)
    {
        char expected = (char)(code < 0x20 ? code + 0x40 : code);
        textKept = textKept && videoCharacterToLocal((uint8_t)code) == expected;
    }
    CHECK(textKept, "every code below 0x80 is itself, or 0x40 more below 0x20");

    CHECK(videoCharacterToLocal(0x80) == ' ', "the empty graphics cell, 0x80, is a space and not '@'");
    CHECK(videoCharacterToLocal(0x81) == '#' && videoCharacterToLocal(0x83) == '#' && videoCharacterToLocal(0x9A) == '#', "a graphics cell with blocks set is '#', not a letter: 0x81, 0x83 and 0x9A were 'A', 'C' and 'Z'");
    CHECK(videoCharacterToLocal(0xA0) == '#' && videoCharacterToLocal(0xB0) == '#', "0xA0 and 0xB0, which were a space and '0', are '#' as well: a cell with blocks set does not read as an empty one");
    CHECK(videoCharacterToLocal(0xBF) == '#', "the full block, 0xBF, is '#' and not '?'");
    CHECK(videoCharacterToLocal(0xC0) == ' ', "0xC0 is a space as well: bit 6 draws no block, so it is the empty cell of a Model I with the lower-case modification, which keeps that bit");
    CHECK(videoCharacterToLocal(0xC1) == '#' && videoCharacterToLocal(0xE1) == '#' && videoCharacterToLocal(0xFF) == '#', "the codes above 0xC0 are '#' too, where they were 'A', 'a' and 0x7F");

    uint16_t spaces = 0;
    uint16_t marks = 0;
    for (uint16_t code = 0x80; code <= 0xFF; code++)
    {
        char local = videoCharacterToLocal((uint8_t)code);
        spaces += (local == ' ') ? 1 : 0;
        marks += (local == '#') ? 1 : 0;
    }
    CHECK(spaces == 2 && marks == 126, "of the 128 codes from 0x80 on two are a space, 0x80 and 0xC0, and 126 are '#'");

    bool sevenBits = true;
    for (uint16_t code = 0; code <= 0xFF; code++)
    {
        uint8_t local = (uint8_t)videoCharacterToLocal((uint8_t)code);
        sevenBits = sevenBits && local >= 0x20 && local <= 0x7F;
    }
    CHECK(sevenBits, "every code gives a byte from 0x20 to 0x7F: none below a space and none with bit 7 set");
}

// The name findROMName() gives, as text; "" when it gives none
static std::string romName(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
    const char *name = findROMName(a, b, c, d);
    return name ? name : "";
}

// Whether every column of a row has a cell of its own among the 64 of the row,
// `step` cells after the one before
static bool columnsAreApart(bool wideCharacters, uint8_t step)
{
    for (uint8_t column = 0; column < videoColumns(wideCharacters); column++)
    {
        uint16_t offset = videoColumnOffset(column, wideCharacters);
        if (offset != (uint16_t)(column * step) || offset > (uint16_t)(64 - step))
        {
            return false;
        }
    }

    return true;
}

// How many of the 1024 bytes of video memory a screen of that layout
// addresses, or 2000 when two cells share a byte or a cell lies outside
static uint16_t cellsAddressed(bool wideCharacters)
{
    std::vector<bool> taken(1024, false);
    uint16_t count = 0;

    for (uint8_t row = 0; row < 16; row++)
    {
        for (uint8_t column = 0; column < videoColumns(wideCharacters); column++)
        {
            uint16_t address = (uint16_t)(row * 64u + videoColumnOffset(column, wideCharacters));
            if (address >= 1024 || taken[address])
            {
                return 2000;
            }
            taken[address] = true;
            count++;
        }
    }

    return count;
}

static void testVideoLayout()
{
    printf("videoColumns\n");
    CHECK(videoColumns(false) == 64, "a row has 64 columns");
    CHECK(videoColumns(true) == 32, "and 32 when text is laid out for the 32-character mode");

    printf("videoColumnOffset\n");
    CHECK(videoColumnOffset(0, false) == 0 && videoColumnOffset(1, false) == 1 && videoColumnOffset(63, false) == 63, "in 64 columns a column is its own cell: 0, 1 and 63");
    CHECK(columnsAreApart(false, 1) && cellsAddressed(false) == 1024, "the 64 by 16 columns take every byte of video memory once");
    CHECK(videoColumnOffset(0, true) == 0 && videoColumnOffset(1, true) == 2 && videoColumnOffset(2, true) == 4 && videoColumnOffset(31, true) == 62, "in 32 columns column x is cell 2x: 0, 2, 4 and, for the last one, 62");
    CHECK(columnsAreApart(true, 2), "every one of the 32 columns is two cells after the one before and inside the row");
    CHECK(cellsAddressed(true) == 512, "the 32 by 16 columns take 512 bytes of video memory, none of them twice");
    CHECK(videoColumnOffset(318, false) == 318, "a column past the row is not held back in 64 columns: the cell follows from it as before");
    CHECK(videoColumnOffset(318, true) == 636 && videoColumnOffset(32, true) == 64, "nor in 32 columns, where column 32 is the first cell of the next row");
    CHECK(videoColumnOffset(40000u, true) == 14464u, "the offset is 16 bits wide and wraps there, as the address it is added to does");

    printf("the cursor in a layout\n");
    CHECK(clampIndex(40, videoColumns(false)) == 40 && clampIndex(64, videoColumns(false)) == 63, "in 64 columns a cursor at column 40 stays, one at 64 comes back to 63");
    CHECK(clampIndex(40, videoColumns(true)) == 31 && clampIndex(31, videoColumns(true)) == 31 && clampIndex(32, videoColumns(true)) == 31, "in 32 columns a cursor at column 40 or 32 comes back to 31, and 31 stays");
    uint8_t x = 31;
    uint8_t y = 0;
    CHECK(advanceCursor(x, y, videoColumns(true), 16) && x == 0 && y == 1, "after column 31 the cursor wraps to the next row");
    x = 31;
    y = 15;
    CHECK(!advanceCursor(x, y, videoColumns(true), 16) && x == 0 && y == 15, "and from the last of the 512 cells it rests at the start of the last row");
}

static void testROMSignatures()
{
    printf("findROMName\n");

    // System-80 ROM-4 and ROM-5 share A, B and C; only ROM-4 names D
    CHECK(romName(0xA74E, 0xDA67, 0x40BA, 0xB4AD) == "System-80-ROM-4 Blue", "the checksums of System-80 ROM-4 are ROM-4, not the ROM-5 entry that leaves D open");
    CHECK(romName(0xA74E, 0xDA67, 0x40BA, 0x1234) == "System-80-ROM-5 Black", "with any other D they are ROM-5");
    CHECK(romName(0xA74E, 0xDA67, 0x40BA, 0x0000) == "System-80-ROM-5 Black", "with a D of 0 they are ROM-5");

    CHECK(romName(0xA94F, 0xDA67, 0x40BA, 0xB4AD) == "System-80-ROM-3 Blue", "System-80 ROM-3 is found by its D");
    CHECK(romName(0xA94F, 0xDA67, 0x40BA, 0x1234) == "System-80-ROM-2 Black", "System-80 ROM-2 and ROM-1 carry the same checksums: the answer is ROM-2");
    CHECK(romName(0xA1CA, 0xDA45, 0x3DC0, 0x75AA) == "LII v1.3 TEC Kana", "LII v1.3 TEC Kana is found by its D");
    CHECK(romName(0xA1CA, 0xDA45, 0x3DC0, 0x1234) == "LII v1.3 TEC", "LII v1.3 TEC is every other D");
    CHECK(romName(0xAE60, 0xDA45, 0x40BA, 0x1234) == "LII v1.2", "LII v1.2 is found by its C");
    CHECK(romName(0xAE60, 0xDA45, 0x3E3E, 0x1234) == "LII v1.1b", "LII v1.1b is found by its C");
    CHECK(romName(0xAE60, 0xDA45, 0x40E0, 0x1234) == "LII v1.1a", "LII v1.1a is found by its C");
    CHECK(romName(0xB078, 0xDA45, 0x4006, 0xF000) == "LII v1.3", "LII v1.3 is found whatever D reads");

    CHECK(romName(0x1111, 0x2222, 0x3333, 0x4444) == "", "unknown checksums have no name");
    CHECK(romName(0xB078, 0xDA46, 0x4006, 0x0000) == "", "a B that differs is no match");
    CHECK(romName(0xAE60, 0xDA45, 0x1234, 0x0000) == "", "a C that differs from every named C is no match");

    // B, C and D can be left open. A is compared as it is
    CHECK(romName(0xF6CE, 0xF000, 0xF000, 0xFC00) == "LI v1.0", "a C and D of 0 in the table stand for any checksum: a Level I machine, with empty slots from ROM B on, is LI v1.0");
    CHECK(romName(0x5D0C, 0x99C2, 0x1234, 0x5678) == "", "the checksums of the two 2 KB halves of Level I BASIC name no set: ROM A is summed over all of its 4 KB, which hold both");
    CHECK(romName(0xF6CE, 0x0000, 0x1234, 0x5678) == "LI v1.0", "LI v1.0 is found when B reads 0");
    CHECK(romName(0xF6CE, 0xF000, 0x1234, 0x5678) == "LI v1.0", "a B of 0 in the table stands for any checksum as well: LI v1.0 is found whatever B reads");
    CHECK(romName(0xAE31, 0xDA45, 0x40BA, 0x1234) == "ADB Diagnostic ROM", "the diagnostic ROM is found by its A, beside the B and C of a Level II set");
    CHECK(romName(0xF6CF, 0xF000, 0x1234, 0x5678) == "" && romName(0xAE30, 0x0000, 0x0000, 0x0000) == "", "an A that differs is no match, whatever the entry leaves open");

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
        const char *open = findROMName(entry.romA, entry.romB ? entry.romB : 0x0001, entry.romC ? entry.romC : 0x0001, entry.romD ? entry.romD : 0x0001);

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
    CHECK(count == 21, "the table holds 21 ROM sets");
    CHECK(everyEntryFound, "every entry is found by its own checksums");
    CHECK(twins == 1, "but System-80 ROM-1, which is answered as ROM-2");
}

static void testROMNames()
{
    printf("the names of the ROM sets\n");

    // The first word of each name, in the order of the table. A sketch may
    // tell the families apart by it.
    static const char *const FIRST_WORDS[] = {"System-80-ROM-5", "System-80-ROM-4", "System-80-ROM-3", "System-80-ROM-2", "System-80-ROM-1",
                                              "LNW-80", "LNW-80", "HT-1080z", "LII", "LII", "LII", "LII", "LII", "LII", "LII", "LII", "LII", "LII",
                                              "LI", "LI", "ADB"};
    const size_t count = sizeof(ROM_SIGNATURES) / sizeof(ROM_SIGNATURES[0]);
    bool fit = true, printable = true, firstWords = count == sizeof(FIRST_WORDS) / sizeof(FIRST_WORDS[0]), distinct = true, oneSpelling = true;
    for (size_t i = 0; i < count && firstWords; i++)
    {
        const std::string name = ROM_SIGNATURES[i].name;
        fit = fit && !name.empty() && name.size() <= 21;
        for (char character : name)
        {
            printable = printable && character >= 0x20 && character <= 0x7E;
        }
        firstWords = firstWords && name.substr(0, name.find(' ')) == FIRST_WORDS[i];
        oneSpelling = oneSpelling && name.find("Rom") == std::string::npos && name.find("rom") == std::string::npos;
        for (size_t other = 0; other < i; other++)
        {
            distinct = distinct && name != ROM_SIGNATURES[other].name;
        }
    }
    CHECK(fit, "every name fits a line of 21 characters, the width of the smallest display");
    CHECK(printable, "and is printable ASCII");
    CHECK(firstWords, "the first word of every name is the family it had: System-80-ROM-n, LNW-80, HT-1080z, LII, LI or ADB");
    CHECK(oneSpelling, "ROM is written in capitals wherever a name has it");
    CHECK(distinct, "no two entries share a name");
    CHECK(romName(0xAB79, 0xDA56, 0x40BA, 0x0000) == "LNW-80 ROM 2" && romName(0xAB79, 0xDA45, 0x40BA, 0x0000) == "LNW-80 ROM 1", "the LNW-80 ROMs are LNW-80 ROM 1 and 2");
    CHECK(romName(0xC437, 0xDA30, 0x40BA, 0x0000) == "HT-1080z v2.2", "the HT-1080Z names its model once");
    CHECK(romName(0xB058, 0xDA45, 0x4006, 0x0000) == "LII v1.3 LC Patch" && romName(0xAD8C, 0xDA45, 0x40BA, 0x0000) == "LII v1.2 Delay Patch", "the patched Level II ROMs are named by their patch");
    CHECK(romName(0xAE31, 0x0000, 0x1234, 0x5678) == "ADB Diagnostic ROM", "the diagnostic ROM keeps its name");
}

// The checksum of a slot that reads one byte at every address, summed as
// ROM::getChecksum() sums a ROM: in 32 bits, cut to 16
static uint32_t filledSlotChecksum(uint8_t value, uint16_t length)
{
    uint32_t checksum = 0;
    for (uint16_t i = 0; i < length; i++)
    {
        checksum += value;
    }
    return checksum & 0xFFFF;
}

static void testROMChecksumIsEmpty()
{
    printf("romChecksumIsEmpty\n");

    CHECK(filledSlotChecksum(0xFF, M1_ROM_LENGTH) == 0xF000 && filledSlotChecksum(0xFF, M1_ROM_D_LENGTH) == 0xFC00, "a slot that reads 0xFF everywhere sums to 0xF000 in 4 KB and to 0xFC00 in the 1 KB of ROM D");
    CHECK(romChecksumIsEmpty(0xF000, M1_ROM_LENGTH) && romChecksumIsEmpty(0x0000, M1_ROM_LENGTH), "ROM A, B or C is empty at 0xF000, all 0xFF, and at 0, all 0x00");
    CHECK(romChecksumIsEmpty(0xFC00, M1_ROM_D_LENGTH) && romChecksumIsEmpty(0x0000, M1_ROM_D_LENGTH), "ROM D is empty at 0xFC00 and at 0");
    CHECK(!romChecksumIsEmpty(0xFC00, M1_ROM_LENGTH) && !romChecksumIsEmpty(0xF000, M1_ROM_D_LENGTH), "the value of one length says nothing about the other");
    CHECK(!romChecksumIsEmpty(0xEFFF, M1_ROM_LENGTH) && !romChecksumIsEmpty(0xF001, M1_ROM_LENGTH) && !romChecksumIsEmpty(0x0001, M1_ROM_LENGTH) && !romChecksumIsEmpty(0xFFFF, M1_ROM_LENGTH), "a checksum one off is not empty");
    CHECK(!romChecksumIsEmpty(0xB078, M1_ROM_LENGTH) && !romChecksumIsEmpty(0xDA45, M1_ROM_LENGTH) && !romChecksumIsEmpty(0x4006, M1_ROM_LENGTH), "the ROMs of Level II BASIC 1.3 are not empty");
    CHECK(romChecksumIsEmpty(0x0000, 0) && !romChecksumIsEmpty(0xF000, 0), "of no length, the answer of a refused getROMLength(), only 0 is empty");

    // No checksum the table names, for the slot it names it for, reads as empty
    const size_t count = sizeof(ROM_SIGNATURES) / sizeof(ROM_SIGNATURES[0]);
    bool noneEmpty = true;
    for (size_t i = 0; i < count; i++)
    {
        const ROMSignature &entry = ROM_SIGNATURES[i];
        noneEmpty = noneEmpty && !romChecksumIsEmpty(entry.romA, M1_ROM_LENGTH);
        noneEmpty = noneEmpty && (entry.romB == 0 || !romChecksumIsEmpty(entry.romB, M1_ROM_LENGTH));
        noneEmpty = noneEmpty && (entry.romC == 0 || !romChecksumIsEmpty(entry.romC, M1_ROM_LENGTH));
        noneEmpty = noneEmpty && (entry.romD == 0 || !romChecksumIsEmpty(entry.romD, M1_ROM_D_LENGTH));
    }
    CHECK(noneEmpty, "no checksum of the ROM table reads as an empty slot");

    // Every length a slot can have, with the sum of its 0xFF bytes carried on
    // in 32 bits: the product of length and 0xFF passes 16 bits from 258 bytes on
    bool everyLength = true;
    uint32_t sum = 0;
    for (uint32_t length = 0; length <= 0xFFFF; length++)
    {
        everyLength = everyLength && romChecksumIsEmpty(sum & 0xFFFF, (uint16_t)length) && romChecksumIsEmpty(0, (uint16_t)length);
        sum += 0xFF;
    }
    CHECK(everyLength, "for every length from 0 to 65535 a slot of 0xFF bytes and one of 0x00 bytes read as empty");
}

static void testToneTiming()
{
    printf("tone timing\n");

    // The tones that are right as they are keep their numbers: the half period
    // in microseconds, which delayMicroseconds() waits, and the periods played
    CHECK(toneHalfPeriod(440) == 1136 && isExactMicrosecondDelay(1136) && toneCycles(1000, 1136) == 440, "440 Hz for 1 s: 1136 us per half period, waited by delayMicroseconds(), 440 periods");
    CHECK(toneHalfPeriod(1000) == 500 && isExactMicrosecondDelay(500) && toneCycles(1000, 500) == 1000, "1 kHz for 1 s: 500 us per half period, waited by delayMicroseconds(), 1000 periods");
    CHECK(toneHalfPeriod(31) == 16129 && isExactMicrosecondDelay(16129), "31 Hz, the lowest note: 16129 us, which delayMicroseconds() still waits exactly");
    CHECK(toneHalfPeriod(4978) == 100 && isExactMicrosecondDelay(100), "4978 Hz, the highest note: 100 us");
    CHECK(toneCycles(450, 1136) == 198, "440 Hz for 450 ms is 198 periods");
    CHECK(toneCycles(1, 500) == 1, "1 kHz for 1 ms is the one period that fits");
    CHECK(toneHalfPeriod(0) == 0 && toneCycles(1000, 0) == 0, "0 Hz has no period and plays nothing");

    // Below 31 Hz half a period is more than delayMicroseconds() waits exactly
    CHECK(toneHalfPeriod(30) == 16666 && !isExactMicrosecondDelay(16666), "30 Hz: 16666 us, more than delayMicroseconds() waits exactly");
    CHECK(toneHalfPeriod(20) == 25000 && !isExactMicrosecondDelay(25000), "20 Hz: 25000 us, more than delayMicroseconds() waits exactly");
    CHECK(toneHalfPeriod(1) == 500000 && !isExactMicrosecondDelay(500000), "1 Hz: half a second, more than its 16-bit argument holds");
    CHECK(isExactMicrosecondDelay(16383) && !isExactMicrosecondDelay(16384), "the limit is 16383 us");
    CHECK(!isExactMicrosecondDelay(65536) && !isExactMicrosecondDelay(65536 + 500), "a time past 16 bits is not taken for its low 16 bits");
    CHECK(toneCycles(1000, 25000) == 20, "20 Hz for 1 s is 20 periods");

    bool splitsAt31Hz = true;
    for (uint32_t frequency = 1; frequency <= 65535; frequency++)
    {
        uint32_t halfPeriod = toneHalfPeriod((uint16_t)frequency);
        splitsAt31Hz = splitsAt31Hz && halfPeriod == 500000 / frequency && isExactMicrosecondDelay(halfPeriod) == (frequency >= 31);
    }
    CHECK(splitsAt31Hz, "every frequency from 31 Hz up is left to delayMicroseconds(), every one below is not");

    // A tone shorter than one period
    CHECK(toneCycles(10, 16129) == 1, "31 Hz for 10 ms plays one period, not none");
    CHECK(toneCycles(1, 1136) == 1, "440 Hz for 1 ms plays one period");
    CHECK(toneCycles(0, 1136) == 0, "no duration plays nothing");
}

static void testNoteDuration()
{
    printf("noteDurationMs\n");

    CHECK(noteDurationMs(120, 0.25f) == 500, "a quarter note at 120 bpm lasts 500 ms");
    CHECK(noteDurationMs(120, 1.0f) == 2000, "a whole note at 120 bpm lasts 2000 ms");
    CHECK(noteDurationMs(120, 0.375f) == 750, "a dotted quarter at 120 bpm lasts 750 ms");
    CHECK(noteDurationMs(90, 0.25f) == 666, "a quarter note at 90 bpm lasts 666 ms");
    CHECK(noteDurationMs(60, 0.125f) == 500, "an eighth note at 60 bpm lasts 500 ms");
    CHECK(noteDurationMs(1, 1.0f) == 240000, "a whole note at 1 bpm lasts four minutes");
    CHECK(noteDurationMs(32767, 0.0001f) == 0, "a note of less than a millisecond lasts 0 ms");

    CHECK(noteDurationMs(0, 0.25f) == 0, "a tempo of 0 gives no duration");
    CHECK(noteDurationMs(-120, 0.25f) == 0, "a negative tempo gives no duration");
    CHECK(noteDurationMs(-32768, 1.0f) == 0, "the most negative tempo gives no duration");
    CHECK(noteDurationMs(120, -0.25f) == 0, "a negative fraction gives no duration");
    CHECK(noteDurationMs(120, 0.0f) == 0, "a fraction of 0 gives no duration");
    CHECK(noteDurationMs(1, 1.0e30f) == 0xFFFFFFFFu, "a duration past 32 bits is the longest there is");
}

// toneCycles() where the microseconds of the duration, or of the period, are
// more than 32 bits hold
static void testToneCycleLimits()
{
    printf("toneCycles past the microseconds 32 bits hold\n");

    // A period that is longer than any duration is the one period there is
    // to play when there is a duration at all
    CHECK(toneCycles(1000, 0x80000000ul) == 1, "half a period of 0x80000000 us is one period, not a division by a period of 0");
    CHECK(toneCycles(1000, 0x80000001ul) == 1 && toneCycles(1000, 0xFFFFFFFFul) == 1, "a longer one is one period too, not as many as the low bits of the period give");
    CHECK(toneCycles(0xFFFFFFFFul, 0x80000000ul) == 1 && toneCycles(0xFFFFFFFFul, 0xFFFFFFFFul) == 1 && toneCycles(1, 0xFFFFFFFFul) == 1, "whatever the duration is");
    CHECK(toneCycles(1000, 0x7FFFFFFFul) == 1 && toneCycles(0xFFFFFFFFul, 0x7FFFFFFFul) == 1, "the longest period that 32 bits hold is one period as well");
    CHECK(toneCycles(0, 0x80000000ul) == 0 && toneCycles(0, 0xFFFFFFFFul) == 0, "and no duration plays nothing of it");

    // A duration past 4294967 ms counts as 4294967 ms
    CHECK(toneCycles(4294968ul, 500) == 4294967ul, "1 kHz for 4294968 ms is the 4294967 periods of 4294967 ms, not the one period the low bits of its microseconds give");
    CHECK(toneCycles(0xFFFFFFFFul, 500) == 4294967ul && toneCycles(0xFFFFFFFFul, 1136) == 1890390ul, "the longest duration there is plays as long, at 1 kHz and at 440 Hz");
    CHECK(toneCycles(0xFFFFFFFFul, 7) == 306783357ul && toneCycles(0xFFFFFFFFul, 500000) == 4294, "at 65535 Hz and at 1 Hz as well");
    CHECK(toneCycles(4294967ul, 7) == 306783357ul && toneCycles(4294966ul, 7) == 306783285ul, "up to 4294967 ms every millisecond counts");

    // For every half period Cassette::play() can ask about, 500000 / frequency,
    // a longer tone is never fewer periods, across the limit and up to the end
    const uint32_t durations[] = {1, 2, 999, 1000, 65535ul, 65536ul, 4000000ul, 4294966ul, 4294967ul, 4294968ul, 4294969ul, 5000000ul, 8589934ul, 8589935ul, 0x7FFFFFFFul, 0x80000000ul, 0xFFFFFFFEul, 0xFFFFFFFFul};
    const size_t durationCount = sizeof(durations) / sizeof(durations[0]);
    bool neverFewer = true;
    bool asCounted = true;
    for (uint32_t frequency = 1; frequency <= 65535; frequency++)
    {
        const uint32_t halfPeriod = 500000 / frequency;
        uint32_t before = 0;
        for (size_t i = 0; i < durationCount; i++)
        {
            const uint32_t cycles = toneCycles(durations[i], halfPeriod);

            // The same count in 64 bits, for the duration that is played
            const uint64_t playedMs = (durations[i] > 4294967ul) ? 4294967ul : durations[i];
            const uint64_t counted = (playedMs * 1000) / ((uint64_t)halfPeriod * 2);

            neverFewer = neverFewer && cycles >= before;
            asCounted = asCounted && cycles == (uint32_t)(counted == 0 ? 1 : counted);
            before = cycles;
        }
    }
    CHECK(neverFewer, "at every frequency from 1 Hz to 65535 Hz a longer duration is never fewer periods");
    CHECK(asCounted, "and each count is what 64 bits give for the duration that is played");
}

// The helpers above with the largest and the smallest values their arguments hold
static void testWidestArguments()
{
    printf("chunkLength at the ends of 32 bits\n");

    CHECK(chunkLength(0, 0xFFFFFFFFul, 65535) == 65535, "the largest chunk of the largest range is 65535 bytes");
    CHECK(chunkLength(0xFFFFFFFEul, 0xFFFFFFFFul, 64) == 1, "the last byte of the largest range is a chunk of one");
    CHECK(chunkLength(0xFFFFFFFFul, 0xFFFFFFFFul, 64) == 0, "and the range ends behind it");
    CHECK(chunkLength(0xFFFFFF00ul, 0xFFFFFFFFul, 65535) == 255, "what is left of the largest range is not cut to the low bits of a sum");
    CHECK(chunkLength(0xFFFFFFFFul, 0, 64) == 0 && chunkLength(0xFFFFFFFFul, 65536, 64) == 0, "the largest offset is past a shorter range, not back at its start");

    uint32_t covered = 0;
    uint32_t chunks = 0;
    CHECK(walkRange(0x20000ul, 65535, covered, chunks) && covered == 0x20000ul && chunks == 3, "128 KB in the largest chunks are two of 65535 bytes and one of 2");
    CHECK(chunkLength(70000ul, 0x20000ul, 1) == 1 && chunkLength(0x1FFFFul, 0x20000ul, 1) == 1 && chunkLength(0x20000ul, 0x20000ul, 1) == 0, "in chunks of one byte an offset past 16 bits is a byte of that range up to its last, and none behind it");

    printf("tone timing at the ends of its ranges\n");

    CHECK(toneHalfPeriod(65535) == 7 && isExactMicrosecondDelay(7), "65535 Hz, the highest frequency 16 bits hold: 7 us per half period");
    CHECK(toneCycles(1000, 7) == 71428, "which is 71428 periods in a second, more than 16 bits count");
    CHECK(toneCycles(1000, 500000) == 1 && toneCycles(2000, 500000) == 2, "1 Hz, the lowest: one period in a second, two in two seconds");
    CHECK(toneCycles(1999, 500000) == 1, "a part of a period behind a whole one is not played");
    CHECK(toneCycles(999, 500000) == 1 && toneCycles(1, 500000) == 1, "a duration shorter than the one-second period is one period");
    CHECK(toneCycles(0, 0) == 0 && toneCycles(0xFFFFFFFFul, 0) == 0 && toneCycles(0, 0xFFFFFFFFul) == 0, "no duration or no period plays nothing, however large the other is");
    CHECK(toneCycles(4294967ul, 500) == 4294967ul, "1 kHz for 4294967 ms, the longest duration whose microseconds fit 32 bits, is as many periods");

    printf("noteDurationMs at the ends of its ranges\n");

    const float notANumber = std::numeric_limits<float>::quiet_NaN();
    const float infinite = std::numeric_limits<float>::infinity();

    CHECK(noteDurationMs(120, notANumber) == 0, "a fraction that is not a number gives no duration");
    CHECK(noteDurationMs(120, -infinite) == 0, "a fraction of minus infinity gives no duration");
    CHECK(noteDurationMs(120, infinite) == 0xFFFFFFFFu && noteDurationMs(32767, infinite) == 0xFFFFFFFFu, "a fraction of infinity gives the longest duration there is");
    CHECK(noteDurationMs(32767, 1.0f) == 7, "a whole note at 32767 bpm, the fastest tempo, lasts 7 ms");
    CHECK(noteDurationMs(1, 17000.0f) == 4080000000ul, "a duration past 31 bits is not cut or taken for a negative one");
    CHECK(noteDurationMs(1, 18000.0f) == 0xFFFFFFFFu, "17000 whole notes at 1 bpm still fit 32 bits; 18000 are the longest duration there is");
    CHECK(noteDurationMs(-1, infinite) == 0 && noteDurationMs(0, notANumber) == 0, "a tempo that is not positive gives no duration whatever the fraction is");

    CHECK(freeMemory() == 0, "freeMemory() has no AVR heap to measure on a host: the answer is 0");
}

// Presses or releases the key at a row and column of a keyboard snapshot
static void setKey(uint8_t *state, uint8_t row, uint8_t column, bool down)
{
    if (down)
    {
        state[row] |= (uint8_t)(1 << column);
    }
    else
    {
        state[row] &= (uint8_t)~(1 << column);
    }
}

// The value keyValue() reports for the one key that differs between two snapshots
static uint8_t valueOfChange(const uint8_t *previous, const uint8_t *current, uint8_t row, uint8_t column)
{
    for (KeyboardChangeIterator it(previous, current); it.hasNext(); it.next())
    {
        if (it.row() == row && it.column() == column)
        {
            return it.keyValue();
        }
    }
    return 0;
}

static void testKeyboardChangeIterator()
{
    printf("KeyboardChangeIterator after the last change\n");

    uint8_t previous[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    uint8_t current[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    setKey(current, 6, 0, true); // ENTER goes down

    {
        KeyboardChangeIterator it(previous, current);
        CHECK(it.hasNext(), "the iterator starts on the first change");
        CHECK(it.row() == 6 && it.column() == 0 && it.keyIndex() == 48, "which is the key at row 6, column 0");
        CHECK(it.wasJustPressed() && it.isPressed() && !it.wasPressed() && !it.wasReleased(), "reported as just pressed");
        CHECK(it.keyValue() == KeyboardChangeIterator::KEY_ENTER && keyNameOf(it) == "ENTER", "with the value and the name of ENTER");

        it.next();
        CHECK(!it.hasNext(), "after next() there is no further change");
        CHECK(it.keyValue() == 0, "keyValue() is 0 then");
        CHECK(keyNameOf(it).empty(), "keyName() is empty");
        CHECK(it.row() == 0 && it.column() == 0 && it.keyIndex() == 0, "row, column and index are 0");
        CHECK(!it.wasPressed() && !it.isPressed() && !it.wasJustPressed() && !it.wasReleased(), "and no key state is reported");

        for (int i = 0; i < 3000; i++)
        {
            it.next();
        }
        CHECK(!it.hasNext() && it.keyValue() == 0 && it.row() == 0, "3000 more calls of next() do not bring a change back");
    }
    {
        KeyboardChangeIterator it(previous, previous);
        CHECK(!it.hasNext() && it.keyValue() == 0 && keyNameOf(it).empty() && !it.isPressed(), "two equal snapshots have no change and report no key");
    }
    {
        KeyboardChangeIterator it(nullptr, current);
        CHECK(!it.hasNext() && it.keyValue() == 0 && keyNameOf(it).empty(), "a missing snapshot has no change and reports no key");
    }

    printf("KeyboardChangeIterator in the documented loop\n");

    // The first and the last key of the matrix, and three between them
    memset(previous, 0, sizeof(previous));
    memset(current, 0, sizeof(current));
    setKey(current, 0, 0, true);   // @ down
    setKey(current, 0, 1, true);   // A down
    setKey(previous, 4, 1, true);  // 1 up
    setKey(current, 6, 7, true);   // SPACE down
    setKey(previous, 7, 7, true);  // the last position of the matrix, up
    setKey(previous, 2, 2, true);  // R held: no change
    setKey(current, 2, 2, true);

    std::vector<uint8_t> visited;
    std::string names;
    uint8_t pressed = 0;
    uint8_t released = 0;
    KeyboardChangeIterator it(previous, current);
    while (it.hasNext())
    {
        visited.push_back(it.keyIndex());
        names += keyNameOf(it) + "|";
        pressed += it.wasJustPressed() ? 1 : 0;
        released += it.wasReleased() ? 1 : 0;
        it.next();
    }
    const uint8_t expectedOrder[] = {0, 1, 33, 55, 63};
    CHECK(visited == std::vector<uint8_t>(expectedOrder, expectedOrder + 5), "read first, then next(): every change is visited once, the first one included");
    CHECK(pressed == 3 && released == 2, "three presses and two releases are told apart");
    CHECK(names == "@|a|1|SPACE|0xcd|", "and each key has its name");

    printf("KeyboardChangeIterator key values and shift\n");

    memset(previous, 0, sizeof(previous));
    memset(current, 0, sizeof(current));
    setKey(current, 4, 1, true);
    CHECK(valueOfChange(previous, current, 4, 1) == '1', "1 pressed without shift is '1'");
    setKey(previous, 7, 0, true);
    setKey(current, 7, 0, true);
    CHECK(valueOfChange(previous, current, 4, 1) == '!', "1 pressed while shift is held is '!'");
    CHECK(valueOfChange(current, previous, 4, 1) == '!', "and released while shift is still held is '!'");

    // Shift and the key go up in the same scan
    memset(previous, 0, sizeof(previous));
    memset(current, 0, sizeof(current));
    setKey(previous, 7, 0, true);
    setKey(previous, 4, 1, true);
    CHECK(valueOfChange(previous, current, 4, 1) == '!', "1 released together with shift is the '!' it was held as, not '1'");
    CHECK(valueOfChange(previous, current, 7, 0) == KeyboardChangeIterator::KEY_SHIFT, "the shift key itself is reported as shift");

    // The key goes up in the scan in which shift goes down
    memset(previous, 0, sizeof(previous));
    memset(current, 0, sizeof(current));
    setKey(previous, 0, 1, true);
    setKey(current, 7, 0, true);
    CHECK(valueOfChange(previous, current, 0, 1) == 'a', "A released in the scan that shift goes down in is the 'a' it was held as, not 'A'");

    // A key that goes down in the scan in which shift goes up is not shifted
    memset(previous, 0, sizeof(previous));
    memset(current, 0, sizeof(current));
    setKey(previous, 7, 0, true);
    setKey(current, 0, 1, true);
    CHECK(valueOfChange(previous, current, 0, 1) == 'a', "A pressed in the scan that shift goes up in is 'a'");

    // What two snapshots cannot tell: shift went up one scan before the key
    memset(previous, 0, sizeof(previous));
    memset(current, 0, sizeof(current));
    setKey(previous, 4, 1, true);
    CHECK(valueOfChange(previous, current, 4, 1) == '1', "1 released a scan after shift went up is '1': the snapshots no longer hold the shift");

    printf("KeyboardChangeIterator key constants\n");

    CHECK(KeyboardChangeIterator::KEY_SPACE == 0x20 && KeyboardChangeIterator::KEY_SHIFT == 0x81 && KeyboardChangeIterator::KEY_ENTER == 0xB0 &&
              KeyboardChangeIterator::KEY_BREAK == 0xB1 && KeyboardChangeIterator::KEY_CLEAR == 0xB2,
          "SPACE, SHIFT, ENTER, BREAK and CLEAR have the documented values");
    CHECK(KeyboardChangeIterator::KEY_RIGHT == 0xD7 && KeyboardChangeIterator::KEY_LEFT == 0xD8 && KeyboardChangeIterator::KEY_DOWN == 0xD9 &&
              KeyboardChangeIterator::KEY_UP == 0xDA,
          "and so have the four arrows");

    // Each of the nine keys, pressed alone and pressed while shift is held
    static const struct
    {
        uint8_t row;
        uint8_t column;
        uint8_t value;
        const char *name;
    } specialKeys[] = {
        {6, 0, KeyboardChangeIterator::KEY_ENTER, "ENTER"},
        {6, 1, KeyboardChangeIterator::KEY_CLEAR, "CLEAR"},
        {6, 2, KeyboardChangeIterator::KEY_BREAK, "BREAK"},
        {6, 3, KeyboardChangeIterator::KEY_UP, "UP"},
        {6, 4, KeyboardChangeIterator::KEY_DOWN, "DOWN"},
        {6, 5, KeyboardChangeIterator::KEY_LEFT, "LEFT"},
        {6, 6, KeyboardChangeIterator::KEY_RIGHT, "RIGHT"},
        {6, 7, KeyboardChangeIterator::KEY_SPACE, "SPACE"},
        {7, 0, KeyboardChangeIterator::KEY_SHIFT, "SHIFT"},
    };
    bool constantsMatch = true;
    for (size_t i = 0; i < sizeof(specialKeys) / sizeof(specialKeys[0]); i++)
    {
        for (uint8_t shift = 0; shift <= 1; shift++)
        {
            memset(previous, 0, sizeof(previous));
            setKey(previous, 7, 0, shift == 1 && specialKeys[i].row != 7);
            memcpy(current, previous, sizeof(current));
            setKey(current, specialKeys[i].row, specialKeys[i].column, true);

            KeyboardChangeIterator key(previous, current);
            constantsMatch = constantsMatch && key.hasNext() && key.keyValue() == specialKeys[i].value && keyNameOf(key) == specialKeys[i].name;
        }
    }
    CHECK(constantsMatch, "each of the nine keys without a character reports its constant and its name, with and without shift");

    // The same names by value alone, without an iterator
    bool namesMatch = true;
    for (size_t i = 0; i < sizeof(specialKeys) / sizeof(specialKeys[0]); i++)
    {
        const __FlashStringHelper *name = KeyboardChangeIterator::specialKeyName(specialKeys[i].value);
        namesMatch = namesMatch && name != nullptr && strcmp(reinterpret_cast<const char *>(name), specialKeys[i].name) == 0;
    }
    CHECK(namesMatch, "specialKeyName() gives each of the nine keys the name keyName() gives it");

    uint16_t named = 0;
    for (uint16_t keyValue = 0; keyValue <= 0xFF; keyValue++)
    {
        named += (KeyboardChangeIterator::specialKeyName((uint8_t)keyValue) != nullptr) ? 1 : 0;
    }
    CHECK(named == 9, "and no other of the 256 values a name: characters, the values of positions without a key and 0 give nullptr");

    // The constants are constant expressions
    uint8_t value = valueOfChange(previous, current, 7, 0);
    bool isShift = false;
    switch (value)
    {
    case KeyboardChangeIterator::KEY_ENTER:
        break;
    case KeyboardChangeIterator::KEY_SHIFT:
        isShift = true;
        break;
    }
    CHECK(isShift, "a key value can be told apart in a switch on the constants");

    // A keyboard state is one byte for each row of the matrix
    uint8_t before[KeyboardChangeIterator::ROWS];
    uint8_t after[KeyboardChangeIterator::ROWS];
    memset(before, 0, sizeof(before));
    memset(after, 0, sizeof(after));
    setKey(after, KeyboardChangeIterator::ROWS - 1, 7, true);
    KeyboardChangeIterator last(before, after);
    CHECK(KeyboardChangeIterator::ROWS == 8 && sizeof(before) == 8, "the matrix has 8 rows, and a state 8 bytes");
    CHECK(last.hasNext() && last.row() == KeyboardChangeIterator::ROWS - 1 && last.keyIndex() == 63, "a change in the last column of the last row is found, as key 63");
}

// The keys that have a character, by row and column of the Model 1 keyboard
// matrix, as they are reported without and with shift. Row 3 has three keys.
static const char *const KEY_ROWS_PLAIN[6] = {"@abcdefg", "hijklmno", "pqrstuvw", "xyz", "01234567", "89:;,-./"};
static const char *const KEY_ROWS_SHIFTED[6] = {"@ABCDEFG", "HIJKLMNO", "PQRSTUVW", "XYZ", "0!\"#$%&'", "()*+<=>?"};

// What the iterator reports when one key goes down, with shift held before and after or not at all
struct KeyReport
{
    bool alone;       // The key is the one change of the scan, at its row, column and index
    uint8_t value;    // Its keyValue()
    std::string name; // Its keyName()
};

static KeyReport pressAlone(uint8_t row, uint8_t column, bool shiftHeld)
{
    uint8_t previous[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    uint8_t current[8];
    setKey(previous, 7, 0, shiftHeld);
    memcpy(current, previous, sizeof(current));
    setKey(current, row, column, true);

    KeyReport report = {false, 0, ""};
    KeyboardChangeIterator it(previous, current);
    if (it.hasNext())
    {
        report.alone = it.row() == row && it.column() == column && it.keyIndex() == row * 8 + column && it.wasJustPressed();
        report.value = it.keyValue();
        report.name = keyNameOf(it);
        it.next();
        report.alone = report.alone && !it.hasNext();
    }
    return report;
}

// The key indices an iterator visits, in the order it visits them
static std::vector<uint8_t> visitedBy(KeyboardChangeIterator &it)
{
    std::vector<uint8_t> visited;
    for (; it.hasNext() && visited.size() <= 64; it.next())
    {
        visited.push_back(it.keyIndex());
    }
    return visited;
}

static void testKeyboardMatrix()
{
    printf("KeyboardChangeIterator over the whole matrix\n");

    // Each key with a character, pressed alone and pressed while shift is held
    bool plainMatches = true;
    bool shiftedMatches = true;
    uint8_t withCharacter = 0;
    for (uint8_t row = 0; row < 6; row++)
    {
        for (uint8_t column = 0; KEY_ROWS_PLAIN[row][column] != '\0'; column++)
        {
            KeyReport plain = pressAlone(row, column, false);
            KeyReport shifted = pressAlone(row, column, true);

            plainMatches = plainMatches && plain.alone && plain.value == (uint8_t)KEY_ROWS_PLAIN[row][column] && plain.name == std::string(1, KEY_ROWS_PLAIN[row][column]);
            shiftedMatches = shiftedMatches && shifted.alone && shifted.value == (uint8_t)KEY_ROWS_SHIFTED[row][column] && shifted.name == std::string(1, KEY_ROWS_SHIFTED[row][column]);
            withCharacter++;
        }
    }
    CHECK(withCharacter == 43, "43 keys have a character");
    CHECK(plainMatches, "each of them reports its character and is named by it: lower-case letters, digits and punctuation");
    CHECK(shiftedMatches, "with shift held each reports the character above it: upper-case letters and the upper symbols, and 0 and @ as they are");

    // The 12 positions of the matrix that have no key: five in row 3, seven in row 7
    bool unusedNamedInHex = true;
    for (uint8_t position = 0; position < 12; position++)
    {
        KeyReport unused = pressAlone((uint8_t)((position < 5) ? 3 : 7), (uint8_t)((position < 5) ? position + 3 : position - 4), position % 2 == 1);

        char hex[8];
        snprintf(hex, sizeof(hex), "0x%x", (unsigned)unused.value);
        unusedNamedInHex = unusedNamedInHex && unused.alone && unused.value > 126 && unused.name == hex;
    }
    CHECK(unusedNamedInHex, "each of the 12 positions without a key reports a value past the characters and is named by it in hex");

    // No two positions report the same value, so a value names its key
    bool valuesAreApart = true;
    for (uint8_t shift = 0; shift <= 1; shift++)
    {
        bool seen[256] = {false};
        for (uint8_t index = 0; index < 64; index++)
        {
            if (shift == 1 && index == 56)
            {
                continue; // Shift itself, which cannot go down while it is held
            }
            const uint8_t value = pressAlone((uint8_t)(index / 8), (uint8_t)(index % 8), shift == 1).value;
            valuesAreApart = valuesAreApart && !seen[value];
            seen[value] = true;
        }
    }
    CHECK(valuesAreApart, "no two of the 64 positions report the same value, without shift or with it");

    printf("KeyboardChangeIterator from the last column of a row on\n");

    {
        // The step after column 7 is column 0 of the next row
        uint8_t previous[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        uint8_t current[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        setKey(current, 2, 7, true);
        setKey(current, 3, 0, true);
        setKey(current, 5, 7, true);
        setKey(current, 7, 7, true);
        KeyboardChangeIterator it(previous, current);
        const uint8_t expected[] = {23, 24, 47, 63};
        CHECK(visitedBy(it) == std::vector<uint8_t>(expected, expected + 4), "a change in column 7 is followed by one in column 0 of the next row, and by one rows further on");
        CHECK(!it.hasNext() && it.row() == 0 && it.column() == 0, "after row 7, column 7 the iteration ends");
        it.next();
        CHECK(!it.hasNext() && it.keyValue() == 0, "and stays ended");
    }

    // Every position, by row and column, as it is reported without and with
    // shift. The keys are released, so shift itself is reported too: with
    // shift held before, its going up is named as it was held.
    static const uint8_t PLAIN[8][8] = {
        {'@', 'a', 'b', 'c', 'd', 'e', 'f', 'g'},
        {'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o'},
        {'p', 'q', 'r', 's', 't', 'u', 'v', 'w'},
        {'x', 'y', 'z', 0xC2, 0xC3, 0xC4, 0xC5, 0xC6},
        {'0', '1', '2', '3', '4', '5', '6', '7'},
        {'8', '9', ':', ';', ',', '-', '.', '/'},
        {KeyboardChangeIterator::KEY_ENTER, KeyboardChangeIterator::KEY_CLEAR, KeyboardChangeIterator::KEY_BREAK, KeyboardChangeIterator::KEY_UP,
         KeyboardChangeIterator::KEY_DOWN, KeyboardChangeIterator::KEY_LEFT, KeyboardChangeIterator::KEY_RIGHT, KeyboardChangeIterator::KEY_SPACE},
        {KeyboardChangeIterator::KEY_SHIFT, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD},
    };
    static const uint8_t SHIFTED[8][8] = {
        {'@', 'A', 'B', 'C', 'D', 'E', 'F', 'G'},
        {'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O'},
        {'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W'},
        {'X', 'Y', 'Z', 0xC2, 0xC3, 0xC4, 0xC5, 0xC6},
        {'0', '!', '"', '#', '$', '%', '&', '\''},
        {'(', ')', '*', '+', '<', '=', '>', '?'},
        {KeyboardChangeIterator::KEY_ENTER, KeyboardChangeIterator::KEY_CLEAR, KeyboardChangeIterator::KEY_BREAK, KeyboardChangeIterator::KEY_UP,
         KeyboardChangeIterator::KEY_DOWN, KeyboardChangeIterator::KEY_LEFT, KeyboardChangeIterator::KEY_RIGHT, KeyboardChangeIterator::KEY_SPACE},
        {KeyboardChangeIterator::KEY_SHIFT, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD},
    };
    uint8_t plainMatched = 0;
    uint8_t shiftedMatched = 0;
    for (uint8_t row = 0; row < 8; row++)
    {
        for (uint8_t column = 0; column < 8; column++)
        {
            uint8_t held[8] = {0, 0, 0, 0, 0, 0, 0, 0};
            uint8_t none[8] = {0, 0, 0, 0, 0, 0, 0, 0};
            setKey(held, row, column, true);
            plainMatched += (valueOfChange(held, none, row, column) == PLAIN[row][column]) ? 1 : 0;

            uint8_t shiftOnly[8] = {0, 0, 0, 0, 0, 0, 0, 0};
            setKey(held, 7, 0, true);
            setKey(shiftOnly, 7, 0, (row != 7 || column != 0));
            shiftedMatched += (valueOfChange(held, shiftOnly, row, column) == SHIFTED[row][column]) ? 1 : 0;
        }
    }
    CHECK(plainMatched == 64, "each of the 64 positions reports the value of its key without shift");
    CHECK(shiftedMatched == 64, "and with shift: letters in upper case, the digits 1 to 7 and row 5 as the symbols above them, the rest as it is");

    printf("KeyboardChangeIterator with every key changing at once\n");

    uint8_t noneDown[8];
    uint8_t allDown[8];
    memset(noneDown, 0x00, sizeof(noneDown));
    memset(allDown, 0xFF, sizeof(allDown));

    std::vector<uint8_t> everyKey;
    for (uint8_t index = 0; index < 64; index++)
    {
        everyKey.push_back(index);
    }

    {
        KeyboardChangeIterator down(noneDown, allDown);
        KeyboardChangeIterator up(allDown, noneDown);
        KeyboardChangeIterator held(allDown, allDown);
        CHECK(down.wasJustPressed() && up.wasReleased() && !held.hasNext(), "64 keys going down are presses, 64 going up are releases, and 64 that stay down are no change");
        CHECK(visitedBy(down) == everyKey && visitedBy(up) == everyKey, "64 keys going down, or up, in one scan are 64 changes, visited in the order of their index");
    }
    {
        // The iterator keeps the snapshots it was given, not the arrays
        uint8_t previous[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        uint8_t current[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        setKey(current, 1, 2, true);
        setKey(previous, 5, 5, true);
        KeyboardChangeIterator it(previous, current);
        memset(previous, 0xFF, sizeof(previous));
        memset(current, 0x00, sizeof(current));

        const uint8_t expected[] = {10, 45};
        CHECK(it.hasNext() && it.wasJustPressed() && it.keyValue() == 'j', "arrays that are overwritten once the iterator is built do not change what it reports");
        CHECK(visitedBy(it) == std::vector<uint8_t>(expected, expected + 2), "nor the changes it visits");
    }
    {
        KeyboardChangeIterator it(allDown, nullptr);
        CHECK(!it.hasNext() && it.keyValue() == 0 && keyNameOf(it).empty() && !it.wasPressed(), "without a current snapshot there is no change and no key either");
    }

    printf("KeyboardChangeIterator::isShiftPressed\n");

    uint8_t shiftUp[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    uint8_t shiftDown[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    setKey(shiftDown, 7, 0, true);
    uint8_t keyAndShift[8];
    uint8_t keyAlone[8];
    memcpy(keyAndShift, shiftDown, sizeof(keyAndShift));
    memcpy(keyAlone, shiftUp, sizeof(keyAlone));
    setKey(keyAndShift, 0, 1, true);
    setKey(keyAlone, 0, 1, true);

    {
        KeyboardChangeIterator it(shiftUp, keyAlone);
        CHECK(it.hasNext() && !it.isShiftPressed(), "shift is not pressed when a key goes down without it");
    }
    {
        KeyboardChangeIterator it(shiftDown, keyAndShift);
        CHECK(it.hasNext() && it.keyValue() == 'A' && it.isShiftPressed(), "it is pressed while it is held and another key goes down");
    }
    {
        KeyboardChangeIterator it(shiftUp, keyAndShift);
        bool atEveryChange = true;
        uint8_t changes = 0;
        for (; it.hasNext() && changes < 64; it.next())
        {
            atEveryChange = atEveryChange && it.isShiftPressed();
            changes++;
        }
        CHECK(changes == 2 && atEveryChange, "it is pressed in the scan it goes down in, on the change of the other key as on its own");
        CHECK(it.isShiftPressed(), "and is still reported behind the last change: it is the state of the scan, not of a key");
    }
    {
        KeyboardChangeIterator it(keyAndShift, shiftUp);
        CHECK(it.hasNext() && !it.isShiftPressed(), "it is not pressed in the scan it goes up in: the current snapshot counts, not the previous one");
    }
    {
        // Row 7 with every position down but column 0
        uint8_t restOfRow[8] = {0, 0, 0, 0, 0, 0, 0, 0xFE};
        KeyboardChangeIterator held(shiftDown, shiftDown);
        KeyboardChangeIterator rest(shiftUp, restOfRow);
        CHECK(!held.hasNext() && held.isShiftPressed(), "it is reported when it is held and nothing changes");
        CHECK(rest.hasNext() && !rest.isShiftPressed(), "only column 0 of row 7 is shift");
    }
}

// Whether a channel on pinTimer is driven by PWM at every intensity while
// refreshTimer is selected
static bool alwaysPWM(int refreshTimer, int pinTimer)
{
    for (uint16_t intensity = 0; intensity <= 255; intensity++)
    {
        if (ledChannelDrive(refreshTimer, pinTimer, (uint8_t)intensity) != LED_CHANNEL_PWM)
        {
            return false;
        }
    }
    return true;
}

// Whether a channel on pinTimer is switched at every intensity while
// refreshTimer is selected: off below 128, on from there up, never by PWM
static bool alwaysSwitched(int refreshTimer, int pinTimer)
{
    for (uint16_t intensity = 0; intensity <= 255; intensity++)
    {
        const LEDChannelDrive expected = (intensity >= 128) ? LED_CHANNEL_ON : LED_CHANNEL_OFF;
        if (ledChannelDrive(refreshTimer, pinTimer, (uint8_t)intensity) != expected)
        {
            return false;
        }
    }
    return true;
}

static void testLEDChannelDrive()
{
    printf("ledChannelDrive\n");

    // A pin is on one of the timers 0 to 5, or on none (-1). Without a refresh
    // timer nothing differs from analogWrite() on every channel.
    bool unchanged = true;
    for (int pinTimer = -1; pinTimer <= 5; pinTimer++)
    {
        unchanged = unchanged && alwaysPWM(-1, pinTimer);
    }
    CHECK(unchanged, "without a refresh timer every channel is driven by PWM at every intensity, a pin on no timer included");

    // Timer 1 runs memory refresh: its compare register is the refresh period
    CHECK(ledChannelDrive(1, 1, 250) == LED_CHANNEL_ON, "with refresh on timer 1, a channel on timer 1 at 250 is switched on instead of writing 5 to the compare register");
    CHECK(ledChannelDrive(1, 1, 1) == LED_CHANNEL_OFF, "and at 1 it is switched off instead of writing 254");
    CHECK(ledChannelDrive(1, 1, 127) == LED_CHANNEL_OFF && ledChannelDrive(1, 1, 128) == LED_CHANNEL_ON, "it is off at 127 and on at 128, half intensity");
    CHECK(ledChannelDrive(1, 1, 0) == LED_CHANNEL_OFF && ledChannelDrive(1, 1, 255) == LED_CHANNEL_ON, "zero is off and full is on, as without a refresh timer");
    CHECK(alwaysSwitched(1, 1), "no intensity from 0 to 255 leaves a channel on timer 1 on PWM");
    CHECK(alwaysPWM(1, 2), "a channel on timer 2 keeps PWM at every intensity");
    CHECK(alwaysPWM(1, -1) && alwaysPWM(1, 0) && alwaysPWM(1, 3) && alwaysPWM(1, 4) && alwaysPWM(1, 5), "and so does a channel on no timer or on timer 0, 3, 4 or 5");

    // Timer 2 runs memory refresh
    CHECK(ledChannelDrive(2, 2, 250) == LED_CHANNEL_ON && ledChannelDrive(2, 2, 1) == LED_CHANNEL_OFF, "with refresh on timer 2, a channel on timer 2 is switched on at 250 and off at 1");
    CHECK(alwaysSwitched(2, 2), "no intensity from 0 to 255 leaves a channel on timer 2 on PWM");
    CHECK(alwaysPWM(2, 1), "a channel on timer 1 keeps PWM at every intensity");
    CHECK(alwaysPWM(2, -1) && alwaysPWM(2, 0) && alwaysPWM(2, 3) && alwaysPWM(2, 4) && alwaysPWM(2, 5), "and so does a channel on no timer or on timer 0, 3, 4 or 5");

    // Only 1 and 2 are refresh timers
    bool noOtherTimer = true;
    const int notRefreshTimers[] = {-2, 0, 3, 4, 5, 257, 258};
    for (size_t i = 0; i < sizeof(notRefreshTimers) / sizeof(notRefreshTimers[0]); i++)
    {
        for (int pinTimer = -2; pinTimer <= 5; pinTimer++)
        {
            noOtherTimer = noOtherTimer && alwaysPWM(notRefreshTimers[i], pinTimer);
        }
        noOtherTimer = noOtherTimer && alwaysPWM(notRefreshTimers[i], notRefreshTimers[i]);
    }
    CHECK(noOtherTimer, "a selection that is neither 1 nor 2 takes PWM from no channel, not even from one on a timer of that number");
}

// The ranges an address lies in, one bit each in the order of the address
// space, with the bounds as numbers: the way the is...Address() methods of
// Model1 were written before the memory map had names
static uint8_t addressRangesByNumber(uint32_t address)
{
    uint8_t ranges = 0;
    ranges |= (address <= 0x2FFF) ? 0x01 : 0;
    ranges |= (address >= 0x3000 && address <= 0x37DF) ? 0x02 : 0;
    ranges |= (address >= 0x37E0 && address <= 0x37FF) ? 0x04 : 0;
    ranges |= (address >= 0x3800 && address <= 0x3BFF) ? 0x08 : 0;
    ranges |= (address >= 0x3C00 && address <= 0x3FFF) ? 0x10 : 0;
    ranges |= (address >= 0x4000 && address <= 0x41FF) ? 0x20 : 0;
    ranges |= (address >= 0x4200 && address <= 0x7FFF) ? 0x40 : 0;
    ranges |= (address >= 0x8000 && address <= 0xFFFF) ? 0x80 : 0;
    return ranges;
}

// The same with the names of M1MemoryMap.h, as the methods are written now
static uint8_t addressRangesByName(uint32_t address)
{
    uint8_t ranges = 0;
    ranges |= (address <= M1_ROM_END) ? 0x01 : 0;
    ranges |= (address >= M1_UNUSED_START && address <= M1_UNUSED_END) ? 0x02 : 0;
    ranges |= (address >= M1_MEMORY_MAPPED_IO_START && address <= M1_MEMORY_MAPPED_IO_END) ? 0x04 : 0;
    ranges |= (address >= M1_KEYBOARD_START && address <= M1_KEYBOARD_END) ? 0x08 : 0;
    ranges |= (address >= M1_VIDEO_START && address <= M1_VIDEO_END) ? 0x10 : 0;
    ranges |= (address >= M1_SYSTEM_START && address <= M1_SYSTEM_END) ? 0x20 : 0;
    ranges |= (address >= M1_LOWER_RAM_START && address <= M1_LOWER_RAM_END) ? 0x40 : 0;
    ranges |= (address >= M1_HIGHER_RAM_START && address <= M1_HIGHER_RAM_END) ? 0x80 : 0;
    return ranges;
}

static void testMemoryMap()
{
    printf("memory map\n");

    CHECK(M1_ROM_START == 0x0000 && M1_ROM_END == 0x2FFF, "ROM A to C is 0x0000 to 0x2FFF");
    CHECK(M1_UNUSED_START == 0x3000 && M1_UNUSED_END == 0x37DF, "the unused range is 0x3000 to 0x37DF");
    CHECK(M1_MEMORY_MAPPED_IO_START == 0x37E0 && M1_MEMORY_MAPPED_IO_END == 0x37FF, "memory-mapped I/O is 0x37E0 to 0x37FF");
    CHECK(M1_KEYBOARD_START == 0x3800 && M1_KEYBOARD_END == 0x3BFF, "the keyboard is 0x3800 to 0x3BFF");
    CHECK(M1_VIDEO_START == 0x3C00 && M1_VIDEO_END == 0x3FFF, "video memory is 0x3C00 to 0x3FFF");
    CHECK(M1_RAM_START == 0x4000 && M1_SYSTEM_START == 0x4000 && M1_SYSTEM_END == 0x41FF, "RAM starts at 0x4000 with the system part, which ends at 0x41FF");
    CHECK(M1_LOWER_RAM_START == 0x4200 && M1_LOWER_RAM_END == 0x7FFF, "lower memory is 0x4200 to 0x7FFF");
    CHECK(M1_HIGHER_RAM_START == 0x8000 && M1_HIGHER_RAM_END == 0xFFFF, "higher memory is 0x8000 to 0xFFFF");

    // Every address of the 64 KB, against the numbers the names replaced
    uint32_t differing = 0;
    uint32_t notInOneRange = 0;
    for (uint32_t address = 0; address <= 0xFFFF; address++)
    {
        uint8_t ranges = addressRangesByName(address);
        if (ranges != addressRangesByNumber(address))
        {
            differing++;
        }
        if (ranges == 0 || (ranges & (ranges - 1)) != 0)
        {
            notInOneRange++;
        }
    }
    CHECK(differing == 0, "by name every one of the 65536 addresses lies in the ranges it lay in by number");
    CHECK(notInOneRange == 0, "and in exactly one of them: the ranges leave no gap and do not overlap");

    printf("memory map: ROM\n");
    const uint16_t romStarts[] = {0x0000, 0x1000, 0x2000, 0x3000};
    bool startsMatch = true;
    for (uint8_t rom = 0; rom < 4; rom++)
    {
        uint16_t byName = (uint16_t)(M1_ROM_START + (M1_ROM_LENGTH * rom));
        uint16_t byNumber = (uint16_t)(0x00 + (4 * 1024 * rom));
        startsMatch = startsMatch && byName == romStarts[rom] && byName == byNumber;
    }
    CHECK(startsMatch, "ROM A, B, C and D start at 0x0000, 0x1000, 0x2000 and 0x3000");
    CHECK(M1_ROM_LENGTH == 4 * 1024 && M1_ROM_D_LENGTH == 1024, "ROM A to C are 4 KB each, ROM D is 1 KB");
    CHECK((uint16_t)(M1_ROM_START + 3 * M1_ROM_LENGTH - 1) == M1_ROM_END, "ROM C ends where the ROM range ends");
    CHECK(M1_ROM_D_START == 0x3000 && M1_ROM_D_START == (uint16_t)(M1_ROM_START + 3 * M1_ROM_LENGTH), "ROM D starts right behind ROM C");
    CHECK(addressRangesByName(M1_ROM_D_START) == 0x02 && addressRangesByName((uint32_t)M1_ROM_D_START + M1_ROM_D_LENGTH - 1) == 0x02 && (uint16_t)(M1_ROM_D_START + M1_ROM_D_LENGTH - 1) == 0x33FF, "ROM D, 0x3000 to 0x33FF, lies in the unused range and not in the ROM range");

    printf("memory map: keyboard\n");
    const uint16_t rowAddresses[] = {0x3801, 0x3802, 0x3804, 0x3808, 0x3810, 0x3820, 0x3840, 0x3880};
    bool rowsMatch = true;
    uint16_t allRows = M1_KEYBOARD_START;
    for (uint8_t row = 0; row < 8; row++)
    {
        uint16_t byName = (uint16_t)(M1_KEYBOARD_START + (1 << row));
        uint16_t byNumber = (uint16_t)(0x3800 + (1 << row));
        rowsMatch = rowsMatch && byName == rowAddresses[row] && byName == byNumber && addressRangesByName(byName) == 0x08;
        allRows |= byName;
    }
    CHECK(rowsMatch, "the eight rows are read at 0x3801, 0x3802, 0x3804 and so on up to 0x3880");
    CHECK(M1_KEYBOARD_ALL_ROWS == 0x38FF && M1_KEYBOARD_ALL_ROWS == allRows, "and all of them at once at 0x38FF, the address with the bit of every row");

    printf("memory map: video\n");
    CHECK(M1_VIDEO_COLS == 64 && M1_VIDEO_ROWS == 16, "the screen is 64 columns by 16 rows");
    bool cellsMatch = true;
    uint32_t cells = 0;
    for (uint8_t y = 0; y < M1_VIDEO_ROWS; y++)
    {
        uint16_t rowByName = (uint16_t)(M1_VIDEO_START + (y * M1_VIDEO_COLS));
        uint16_t rowByNumber = (uint16_t)(0x3C00 + (y * 64));
        cellsMatch = cellsMatch && rowByName == rowByNumber;
        for (uint8_t x = 0; x < M1_VIDEO_COLS; x++)
        {
            cellsMatch = cellsMatch && addressRangesByName((uint32_t)rowByName + x) == 0x10;
            cells++;
        }
    }
    CHECK(cellsMatch, "every row starts where it did, and every cell lies in video memory");
    CHECK(cells == 1024 && (uint16_t)(M1_VIDEO_START + cells - 1) == M1_VIDEO_END, "the 1024 cells end at the last address of video memory");
}

int main()
{
    testChunkLength();
    testChunkLengthFullAddressSpace();
    testDumpProgress();
    testCopyOverlap();
    testCopyDirection();
    testTextPartLength();
    testClampIndex();
    testCursor();
    testTabSpaces();
    testVideoLayout();
    testVideoCharacterToLocal();
    testROMSignatures();
    testROMNames();
    testROMChecksumIsEmpty();
    testToneTiming();
    testNoteDuration();
    testToneCycleLimits();
    testWidestArguments();
    testKeyboardChangeIterator();
    testKeyboardMatrix();
    testLEDChannelDrive();
    testMemoryMap();

    return checkSummary();
}
