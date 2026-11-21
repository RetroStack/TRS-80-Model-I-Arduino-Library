/*
 * test_utils.cpp - Native tests for the pure helpers in utils
 *
 * Free functions over plain types, so that arithmetic needed by Model1, the
 * file browser, the screens and the display providers runs on the host in
 * milliseconds instead of only being compile-checked.
 *
 * The host cannot reproduce one thing. An int is 16 bits on the ATmega, so
 * there uint16_t - uint16_t stays unsigned and wraps to about 65,000; here it
 * promotes to a 32-bit int and goes negative. The helpers never form a
 * difference that could be negative, and the cases below pin the boundaries
 * where an inline expression would.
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

// Walk a range exactly as the chunked loops in Model1 do, and report how many
// bytes were covered. Returns false if the walk did not terminate promptly,
// which is the defect this helper exists to prevent.
static bool walkRange(uint16_t total, uint16_t chunkSize, uint32_t &covered, uint32_t &iterations)
{
    covered = 0;
    iterations = 0;

    for (uint32_t offset = 0;; offset += chunkSize)
    {
        uint16_t length = chunkLength(offset, total, chunkSize);
        if (length == 0)
        {
            break;
        }

        covered += length;
        if (++iterations > 70000u)
        {
            return false; // Did not terminate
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
    CHECK(chunkLength(65472, 65535, 64) == 63, "final 63-byte chunk at the 16-bit boundary");
    CHECK(chunkLength(65535, 65535, 64) == 0, "walk ends at 65535 rather than wrapping");

    uint32_t covered = 0;
    uint32_t iterations = 0;

    CHECK(walkRange(65535, 64, covered, iterations), "64-byte walk of 65535 terminates");
    CHECK(covered == 65535, "64-byte walk covers every byte exactly once");

    CHECK(walkRange(65535, 32, covered, iterations), "32-byte walk of 65535 terminates");
    CHECK(covered == 65535, "32-byte walk covers every byte exactly once");

    CHECK(walkRange(65472, 64, covered, iterations), "walk of an exact multiple terminates");
    CHECK(covered == 65472, "exact multiple covers every byte");
    CHECK(iterations == 1023, "exact multiple takes the expected iteration count");
}

static void testNormalizePath()
{
    char out[64];

    printf("normalizePath\n");

    CHECK(normalizePath("/logs", out, sizeof(out)) && strcmp(out, "/logs") == 0, "already normal");
    CHECK(normalizePath("logs", out, sizeof(out)) && strcmp(out, "/logs") == 0, "leading separator added");
    CHECK(normalizePath("/logs/", out, sizeof(out)) && strcmp(out, "/logs") == 0, "trailing separator removed");
    CHECK(normalizePath("//logs///a", out, sizeof(out)) && strcmp(out, "/logs/a") == 0, "repeated separators squeezed");
    CHECK(normalizePath("/", out, sizeof(out)) && strcmp(out, "/") == 0, "root survives");
    CHECK(normalizePath("", out, sizeof(out)) && strcmp(out, "/") == 0, "empty becomes root");
    CHECK(normalizePath("/logs/./a", out, sizeof(out)) && strcmp(out, "/logs/a") == 0, "dot segment dropped");

    // The traversal the containment check used to miss entirely.
    CHECK(normalizePath("/logs/../secret", out, sizeof(out)) && strcmp(out, "/secret") == 0, "parent segment collapsed");
    CHECK(normalizePath("/logs/a/../b", out, sizeof(out)) && strcmp(out, "/logs/b") == 0, "parent segment collapsed mid-path");
    CHECK(normalizePath("/../..", out, sizeof(out)) && strcmp(out, "/") == 0, "climbing above root clamps at root");
    CHECK(normalizePath("/logs/../../etc", out, sizeof(out)) && strcmp(out, "/etc") == 0, "over-climbing still clamps");

    char small[6];
    CHECK(!normalizePath("/logs/toolong", small, sizeof(small)), "overflow is reported, not truncated");
    CHECK(!normalizePath(nullptr, out, sizeof(out)), "null path rejected");
    CHECK(!normalizePath("/logs", nullptr, sizeof(out)), "null output rejected");
    CHECK(!normalizePath("/logs", out, 1), "capacity below the root case rejected");
}

static void testPathIsWithin()
{
    printf("pathIsWithin\n");

    CHECK(pathIsWithin("/logs", "/logs"), "root itself is contained");
    CHECK(pathIsWithin("/logs/a", "/logs"), "child is contained");
    CHECK(pathIsWithin("/logs/a/b", "/logs"), "grandchild is contained");
    CHECK(pathIsWithin("/anything", "/"), "everything is under root");

    // The prefix-match bypass: "/logsecret" shares five characters with
    // "/logs" but is a sibling, not a child.
    CHECK(!pathIsWithin("/logsecret", "/logs"), "sibling sharing a prefix is not contained");
    CHECK(!pathIsWithin("/logs2", "/logs"), "sibling with a trailing digit is not contained");
    CHECK(!pathIsWithin("/secret", "/logs"), "unrelated path is not contained");
    CHECK(!pathIsWithin("/log", "/logs"), "shorter path is not contained");

    CHECK(pathIsWithin("/logs/a", "/logs/"), "trailing separator on root tolerated");
    CHECK(!pathIsWithin(nullptr, "/logs"), "null path rejected");
    CHECK(!pathIsWithin("/logs", nullptr), "null root rejected");
}

// Values on either side of every width the helpers could wrap at
static const uint16_t EDGES_16[] = {0, 1, 2, 15, 16, 17, 254, 255, 256, 257, 32767, 32768, 65534, 65535};
static const uint32_t EDGES_32[] = {0, 1, 5, 6, 7, 254, 255, 256, 257, 65534, 65535, 65536, 65537,
                                    0x7FFFFFFFul, 0x80000000ul, 0xFFFFFFFEul, 0xFFFFFFFFul};
static const uint16_t PAGE_SIZES[] = {1, 2, 5, 6, 255, 256, 257, 65534, 65535};

static void testSaturatingSubtract()
{
    printf("saturatingSubtract\n");

    CHECK(saturatingSubtract(170, 16) == 154, "ordinary difference");
    CHECK(saturatingSubtract(16, 16) == 0, "equal operands give 0");
    CHECK(saturatingSubtract(17, 16) == 1, "one above gives 1");
    CHECK(saturatingSubtract(15, 16) == 0, "one below gives 0, not 65535");
    CHECK(saturatingSubtract(0, 0) == 0, "0 - 0 is 0");
    CHECK(saturatingSubtract(0, 1) == 0, "0 - 1 gives 0");
    CHECK(saturatingSubtract(256, 255) == 1, "256 - 255 is 1");
    CHECK(saturatingSubtract(255, 256) == 0, "255 - 256 gives 0");
    CHECK(saturatingSubtract(65535, 0) == 65535, "the full range survives");
    CHECK(saturatingSubtract(65535, 65534) == 1, "65535 - 65534 is 1");
    CHECK(saturatingSubtract(65535, 65535) == 0, "65535 - 65535 is 0");
    CHECK(saturatingSubtract(65534, 65535) == 0, "65534 - 65535 gives 0");
    CHECK(saturatingSubtract(0, 65535) == 0, "0 - 65535 gives 0, not 1");

    // Quantities the screens subtract, at sizes where the plain difference
    // wraps: the width left beside two dialog labels on a 128-pixel panel,
    // the height left under one 20-pixel row in a 10-pixel area, and the
    // items left to show when the view starts past a list that shrank.
    CHECK(saturatingSubtract(128, 144) == 0, "labels wider than the panel leave no width");
    CHECK(saturatingSubtract(10, 20) == 0, "a row taller than its area leaves no height");
    CHECK(saturatingSubtract(2, 3) == 0, "a view starting past the end shows no items");

    bool matches = true;
    for (uint16_t a : EDGES_16)
    {
        for (uint16_t b : EDGES_16)
        {
            int32_t wide = (int32_t)a - (int32_t)b;
            if (saturatingSubtract(a, b) != (wide > 0 ? wide : 0))
            {
                printf("       saturatingSubtract(%u, %u) is %u\n", a, b, saturatingSubtract(a, b));
                matches = false;
            }
        }
    }
    CHECK(matches, "every pairing of the boundary values matches 32-bit arithmetic");
}

static void testCenteredOffset()
{
    printf("centeredOffset\n");

    CHECK(centeredOffset(34, 16) == 9, "16 in 34 starts at 9");
    CHECK(centeredOffset(320, 120) == 100, "120 in 320 starts at 100");
    CHECK(centeredOffset(16, 16) == 0, "an exact fit starts at 0");
    CHECK(centeredOffset(17, 16) == 0, "one spare pixel goes to the far side");
    CHECK(centeredOffset(18, 16) == 1, "two spare pixels split evenly");
    CHECK(centeredOffset(15, 16) == 0, "one pixel too large starts at 0");
    CHECK(centeredOffset(0, 0) == 0, "nothing in nothing starts at 0");
    CHECK(centeredOffset(256, 255) == 0, "255 in 256 starts at 0");
    CHECK(centeredOffset(257, 255) == 1, "255 in 257 starts at 1");
    CHECK(centeredOffset(255, 256) == 0, "256 in 255 starts at 0");
    CHECK(centeredOffset(65535, 0) == 32767, "the largest offset is 32767");
    CHECK(centeredOffset(65535, 65533) == 1, "65533 in 65535 starts at 1");
    CHECK(centeredOffset(65535, 65535) == 0, "65535 in 65535 starts at 0");
    CHECK(centeredOffset(0, 65535) == 0, "65535 in 0 starts at 0");

    // Size-2 text is 16 pixels high and the overlay band on a small panel is
    // 10. (10 - 16) / 2 in 16-bit unsigned arithmetic is 32765, which puts the
    // text far below the panel instead of at the top of the band.
    CHECK(centeredOffset(10, 16) == 0, "16-pixel text in a 10-pixel band starts at 0");
    CHECK(centeredOffset(0, 8) == 0, "text in a band of no height starts at 0");
    CHECK(centeredOffset(48, 66) == 0, "a label wider than its slot starts at 0");

    bool centered = true;
    for (uint16_t outer : EDGES_16)
    {
        for (uint16_t inner : EDGES_16)
        {
            int32_t before = centeredOffset(outer, inner);
            int32_t after = (int32_t)outer - (int32_t)inner - before;
            bool ok = (inner > outer) ? (before == 0) : (after == before || after == before + 1);
            if (!ok)
            {
                printf("       centeredOffset(%u, %u) is %d\n", outer, inner, before);
                centered = false;
            }
        }
    }
    CHECK(centered, "the margins differ by at most one pixel for every pairing of the boundary values");
}

// One step from `from` in a list of `count`, expecting to land on `expected`
static bool stepsTo(uint8_t from, uint8_t count, bool forward, uint8_t expected)
{
    uint8_t index = from;
    return stepIndex(index, count, forward) && index == expected;
}

// One step in an empty list, expecting a refusal that leaves the index alone
static bool refusesStep(uint8_t from, bool forward)
{
    uint8_t index = from;
    return !stepIndex(index, 0, forward) && index == from;
}

static void testStepIndex()
{
    printf("stepIndex\n");

    CHECK(stepsTo(0, 3, true, 1), "forward from the first item");
    CHECK(stepsTo(1, 3, true, 2), "forward to the last item");
    CHECK(stepsTo(2, 3, true, 0), "forward from the last item wraps to the first");
    CHECK(stepsTo(2, 3, false, 1), "backward from the last item");
    CHECK(stepsTo(1, 3, false, 0), "backward to the first item");
    CHECK(stepsTo(0, 3, false, 2), "backward from the first item wraps to the last");

    CHECK(stepsTo(0, 1, true, 0), "a single item stays selected going forward");
    CHECK(stepsTo(0, 1, false, 0), "a single item stays selected going backward");

    // An empty list has nothing to select. Answering 0, or count - 1 (which is
    // 255 in a uint8_t), names an item that does not exist and the caller then
    // acts on it.
    CHECK(refusesStep(0, true), "forward in an empty list is refused");
    CHECK(refusesStep(0, false), "backward in an empty list is refused");
    CHECK(refusesStep(7, true), "an empty list leaves a stale index alone");
    CHECK(refusesStep(255, false), "an empty list leaves index 255 alone");

    // A selection left behind when the list shrank counts as the position
    // just after the last item, so no item is skipped in either direction.
    CHECK(stepsTo(2, 2, true, 0), "forward from one past the end wraps to the first item");
    CHECK(stepsTo(2, 2, false, 1), "backward from one past the end lands on the last item");
    CHECK(stepsTo(5, 2, true, 0), "forward from far past the end wraps to the first item");
    CHECK(stepsTo(5, 2, false, 1), "backward from far past the end lands on the last item");
    CHECK(stepsTo(255, 2, true, 0), "forward from index 255 wraps to the first item");
    CHECK(stepsTo(255, 2, false, 1), "backward from index 255 lands on the last item");

    CHECK(stepsTo(253, 255, true, 254), "forward to the last of 255 items");
    CHECK(stepsTo(254, 255, true, 0), "forward from the last of 255 items wraps");
    CHECK(stepsTo(0, 255, false, 254), "backward from the first of 255 items wraps");
    CHECK(stepsTo(255, 255, true, 0), "forward from past the end of 255 items");
    CHECK(stepsTo(255, 255, false, 254), "backward from past the end of 255 items");

    const uint8_t counts[] = {1, 2, 3, 7, 254, 255};
    bool forwardVisitsAll = true;
    bool backwardUndoes = true;
    for (uint8_t count : counts)
    {
        bool seen[256] = {false};
        uint8_t index = 0;
        for (uint16_t step = 0; step < count; step++)
        {
            if (index >= count || seen[index])
            {
                forwardVisitsAll = false;
            }
            seen[index] = true;

            uint8_t back = index;
            stepIndex(index, count, true);

            uint8_t undone = index;
            stepIndex(undone, count, false);
            if (undone != back)
            {
                backwardUndoes = false;
            }
        }
        if (index != 0)
        {
            forwardVisitsAll = false;
        }
    }
    CHECK(forwardVisitsAll, "stepping forward visits every item once and returns to the start");
    CHECK(backwardUndoes, "a backward step undoes a forward step from every item");
}

static void testPageMaths()
{
    printf("pageCount\n");

    CHECK(pageCount(0, 6) == 0, "no items need no pages");
    CHECK(pageCount(1, 6) == 1, "one item needs one page");
    CHECK(pageCount(5, 6) == 1, "one item short of a full page");
    CHECK(pageCount(6, 6) == 1, "an exactly full page");
    CHECK(pageCount(7, 6) == 2, "one item over starts a second page");
    CHECK(pageCount(12, 6) == 2, "two exactly full pages");
    CHECK(pageCount(13, 6) == 3, "one item over two pages");
    CHECK(pageCount(5, 0) == 0, "nothing per page gives no pages instead of dividing by zero");
    CHECK(pageCount(0, 0) == 0, "no items and nothing per page gives no pages");
    CHECK(pageCount(255, 255) == 1, "255 items at 255 per page");
    CHECK(pageCount(256, 255) == 2, "256 items at 255 per page");
    CHECK(pageCount(255, 256) == 1, "255 items at 256 per page");
    CHECK(pageCount(257, 256) == 2, "257 items at 256 per page");
    CHECK(pageCount(65535, 65535) == 1, "65535 items at 65535 per page");
    CHECK(pageCount(65536, 65535) == 2, "65536 items at 65535 per page");
    CHECK(pageCount(65535, 1) == 65535, "65535 pages of one item");

    // A file one byte short of 4 GiB, the largest FAT32 holds, in 168-byte
    // pages. Rounding up by adding 167 first wraps 32 bits and reports 0.
    CHECK(pageCount(0xFFFFFFFFul, 168) == 25565282ul, "a file of 4 GiB - 1 bytes still has pages");
    CHECK(pageCount(0xFFFFFFFFul, 1) == 0xFFFFFFFFul, "the largest total at one per page");
    CHECK(pageCount(0xFFFFFFFFul, 65535) == 65537ul, "the largest total at the largest page size");

    bool countMatches = true;
    for (uint32_t total : EDGES_32)
    {
        for (uint16_t perPage : PAGE_SIZES)
        {
            uint64_t wide = ((uint64_t)total + perPage - 1) / perPage;
            if (pageCount(total, perPage) != wide)
            {
                printf("       pageCount(%lu, %u) is %lu\n", (unsigned long)total, perPage,
                       (unsigned long)pageCount(total, perPage));
                countMatches = false;
            }
        }
    }
    CHECK(countMatches, "every pairing of the boundary values matches 64-bit arithmetic");

    printf("pageOfIndex\n");

    CHECK(pageOfIndex(0, 6) == 0, "the first item is on page 0");
    CHECK(pageOfIndex(5, 6) == 0, "the last item of page 0");
    CHECK(pageOfIndex(6, 6) == 1, "the first item of page 1");
    CHECK(pageOfIndex(11, 6) == 1, "the last item of page 1");
    CHECK(pageOfIndex(254, 6) == 42, "the last of 255 items at 6 per page");
    CHECK(pageOfIndex(10, 0) == 0, "nothing per page gives page 0 instead of dividing by zero");
    CHECK(pageOfIndex(254, 255) == 0, "index 254 at 255 per page");
    CHECK(pageOfIndex(255, 255) == 1, "index 255 at 255 per page");
    CHECK(pageOfIndex(65534, 65535) == 0, "index 65534 at 65535 per page");
    CHECK(pageOfIndex(65535, 65535) == 1, "index 65535 at 65535 per page");
    CHECK(pageOfIndex(0xFFFFFFFFul, 1) == 0xFFFFFFFFul, "the largest index at one per page");
    CHECK(pageOfIndex(0xFFFFFFFFul, 65535) == 65537ul, "the largest index at the largest page size");

    printf("pageFirstIndex\n");

    CHECK(pageFirstIndex(0, 6) == 0, "page 0 starts at index 0");
    CHECK(pageFirstIndex(1, 6) == 6, "page 1 starts after one page");
    CHECK(pageFirstIndex(42, 6) == 252, "page 42 at 6 per page starts at 252");
    CHECK(pageFirstIndex(43, 6) == 258, "a start above 255 is not cut to 8 bits");
    CHECK(pageFirstIndex(5, 0) == 0, "nothing per page starts every page at 0");
    CHECK(pageFirstIndex(1, 65535) == 65535, "page 1 at 65535 per page");
    CHECK(pageFirstIndex(2, 65535) == 131070ul, "a start above 65535 is not cut to 16 bits");
    CHECK(pageFirstIndex(65537ul, 65535) == 0xFFFFFFFFul, "the largest start there is");
    CHECK(pageFirstIndex(0x7FFFFFFFul, 2) == 0xFFFFFFFEul, "the largest even start");
    CHECK(pageFirstIndex(0xFFFFFFFFul, 1) == 0xFFFFFFFFul, "the largest page at one per page");

    bool roundTrips = true;
    bool lastItemOnLastPage = true;
    bool lastPageInRange = true;
    for (uint32_t value : EDGES_32)
    {
        for (uint16_t perPage : PAGE_SIZES)
        {
            // The page an index falls on starts at or before it, less than
            // one page away.
            uint32_t first = pageFirstIndex(pageOfIndex(value, perPage), perPage);
            if (first > value || value - first >= perPage)
            {
                printf("       index %lu at %u per page is placed on a page starting at %lu\n",
                       (unsigned long)value, perPage, (unsigned long)first);
                roundTrips = false;
            }

            if (value == 0)
            {
                continue;
            }

            if (pageOfIndex(value - 1, perPage) + 1 != pageCount(value, perPage))
            {
                printf("       the last of %lu items at %u per page is not on the last page\n",
                       (unsigned long)value, perPage);
                lastItemOnLastPage = false;
            }

            // The last page starts inside the total and no more than one page
            // before its end, so no page that exists has a start that
            // overflows 32 bits.
            uint32_t lastStart = pageFirstIndex(pageCount(value, perPage) - 1, perPage);
            if (lastStart >= value || value - lastStart > perPage)
            {
                printf("       the last page of %lu items at %u per page starts at %lu\n",
                       (unsigned long)value, perPage, (unsigned long)lastStart);
                lastPageInRange = false;
            }
        }
    }
    CHECK(roundTrips, "every index lies on the page it is said to fall on");
    CHECK(lastItemOnLastPage, "the last item is always on the last page");
    CHECK(lastPageInRange, "the last page starts inside the total, up to the largest total");
}

// The monochrome display providers' conversion as they compute it, in
// floating point, returning the luminance they compare against 32. Real is
// float for what the ATmega evaluates (its double is 32 bits wide) and double
// for the same source line on a host. Each operation is stored in a volatile
// so that it rounds on its own, as soft float does; a host compiler is
// otherwise free to fuse a multiply and an add into one rounding.
template <typename Real>
static uint16_t providerLuminance(uint16_t color)
{
    uint8_t r = (color >> 11) & 0x1F;
    uint8_t g = (color >> 5) & 0x3F;
    uint8_t b = color & 0x1F;

    r = (r * 255) / 31;
    g = (g * 255) / 63;
    b = (b * 255) / 31;

    volatile Real red = (Real)0.2126 * r;
    volatile Real green = (Real)0.7152 * g;
    volatile Real blue = (Real)0.0722 * b;
    volatile Real sum = red + green;
    sum = sum + blue;

    return (uint16_t)sum;
}

// Compare both helpers with the floating-point conversion for all 65,536
// colors. Lists the first few colors whose luminance differs, prints how many
// do and returns the largest difference; `samePixel` is cleared if any color
// would light differently.
template <typename Real>
static int compareWithProvider(const char *name, bool &samePixel)
{
    const uint32_t listed = 8;
    int largest = 0;
    uint32_t differing = 0;
    uint32_t mismatched = 0;
    samePixel = true;

    for (uint32_t color = 0; color < 65536ul; color++)
    {
        int reference = providerLuminance<Real>((uint16_t)color);
        int luminance = rgb565Luminance((uint16_t)color);
        int difference = (luminance > reference) ? (luminance - reference) : (reference - luminance);

        if (difference != 0 && differing++ < listed)
        {
            printf("       0x%04lX: %d here, %d in %s\n", (unsigned long)color, luminance, reference, name);
        }
        if (difference > largest)
        {
            largest = difference;
        }
        if (rgb565IsMonoForeground((uint16_t)color) != (reference >= 32))
        {
            if (mismatched++ < listed)
            {
                printf("       0x%04lX lights differently from %s (luminance %d)\n",
                       (unsigned long)color, name, reference);
            }
            samePixel = false;
        }
    }

    printf("       luminance differs from %s for %lu of 65536 colors, by at most %d\n",
           name, (unsigned long)differing, largest);
    return largest;
}

static void testRgb565Luminance()
{
    printf("rgb565Luminance\n");

    CHECK(rgb565Luminance(0x0000) == 0, "black is 0");
    CHECK(rgb565Luminance(0xFFFF) == 255, "white is 255");
    CHECK(rgb565Luminance(0xF800) == 54, "pure red is 54");
    CHECK(rgb565Luminance(0x07E0) == 182, "pure green is 182");
    CHECK(rgb565Luminance(0x001F) == 18, "pure blue is 18");
    CHECK(rgb565Luminance(0xFFE0) == 236, "yellow is 236");
    CHECK(rgb565Luminance(0x2104) == 32, "the grey with 32 in every channel is 32");
    CHECK(rgb565Luminance(0x18C3) == 24, "the grey with 24 in every channel is 24");

    printf("rgb565IsMonoForeground\n");

    CHECK(!rgb565IsMonoForeground(0x0000), "black is background");
    CHECK(rgb565IsMonoForeground(0xFFFF), "white is foreground");
    CHECK(rgb565IsMonoForeground(0xF800), "pure red is foreground");
    CHECK(!rgb565IsMonoForeground(0x001F), "pure blue is background");
    CHECK(rgb565IsMonoForeground(0x4208), "a menu row background (luminance 64) is foreground");

    // 0x2104 is the one color whose luminance is 32 exactly, so the one whose
    // side depends on how the arithmetic rounds. 0x2894 (32.0006) and 0x602E
    // (31.9986) are its nearest neighbours on either side.
    CHECK(rgb565IsMonoForeground(0x2104), "luminance of exactly 32 is foreground");
    CHECK(rgb565IsMonoForeground(0x2894), "the nearest color above the threshold is foreground");
    CHECK(!rgb565IsMonoForeground(0x602E), "the nearest color below the threshold is background");

    bool consistent = true;
    for (uint32_t color = 0; color < 65536ul; color++)
    {
        if (rgb565IsMonoForeground((uint16_t)color) != (rgb565Luminance((uint16_t)color) >= 32))
        {
            consistent = false;
        }
    }
    CHECK(consistent, "foreground means a luminance of 32 or more, for all 65536 colors");

    bool samePixel = false;
    int largest = compareWithProvider<float>("32-bit float", samePixel);
    CHECK(samePixel, "all 65536 colors light as the providers' formula does in 32-bit float");
    CHECK(largest <= 1, "luminance is within 1 of the 32-bit float formula");

    largest = compareWithProvider<double>("64-bit double", samePixel);
    CHECK(samePixel, "all 65536 colors light as the providers' formula does in 64-bit double");
    CHECK(largest <= 1, "luminance is within 1 of the 64-bit double formula");
}

int main()
{
    testChunkLength();
    testNormalizePath();
    testPathIsWithin();
    testSaturatingSubtract();
    testCenteredOffset();
    testStepIndex();
    testPageMaths();
    testRgb565Luminance();

    return checkSummary();
}
