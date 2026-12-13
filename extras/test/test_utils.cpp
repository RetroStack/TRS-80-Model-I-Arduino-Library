/*
 * test_utils.cpp - Native tests for the pure helpers in utils
 *
 * Free functions over plain types, so that arithmetic needed by the file
 * browser, the screens and the display providers runs on the host in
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
#include "SDCard.h"
#include "Screen.h"
#include "check.h"
#include "content_area.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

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

    // The edge of the buffer. Only part of it is handed over, and the bytes
    // behind that part are marked, so that a write one too far shows.
    char edge[8];
    memset(edge, '#', sizeof(edge));
    CHECK(normalizePath("/logs", edge, 6) && strcmp(edge, "/logs") == 0, "a result that fills the buffer exactly is accepted");
    CHECK(edge[6] == '#' && edge[7] == '#', "and nothing is written behind it");
    memset(edge, '#', sizeof(edge));
    CHECK(!normalizePath("/logs", edge, 5), "a result one character too long is refused");
    CHECK(edge[5] == '#' && edge[6] == '#' && edge[7] == '#', "and nothing is written behind the buffer it did not fit");
    memset(edge, '#', sizeof(edge));
    CHECK(normalizePath("/a/b/", edge, 5) && strcmp(edge, "/a/b") == 0, "two segments that fill the buffer exactly are accepted");
    CHECK(edge[5] == '#', "and nothing is written behind them");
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

    // An empty root is what a refused root leaves behind. It must confine,
    // not release: nothing lies within it.
    CHECK(!pathIsWithin("/logs", ""), "nothing is within an empty root");
    CHECK(!pathIsWithin("/", ""), "not even the top folder is within an empty root");
    CHECK(!pathIsWithin("", ""), "nor is an empty path");
    CHECK(!pathIsWithin("", "/logs"), "an empty path is within no root");

    // A dot is part of a name. A browser confined to a folder with one in
    // its name is confined to that folder, not to the one above it.
    CHECK(pathIsWithin("/GAMES.OLD", "/GAMES.OLD") && pathIsWithin("/GAMES.OLD/SAVES", "/GAMES.OLD"), "a root with a dot in its name holds itself and what is below it");
    CHECK(!pathIsWithin("/", "/GAMES.OLD"), "the top folder is not within it");
    CHECK(!pathIsWithin("/GAMES", "/GAMES.OLD") && !pathIsWithin("/GAMES.OLD2", "/GAMES.OLD"), "nor is a sibling that shares its name up to or past the dot");

    // A root that may name a file is kept as the path that was given until
    // the card has said what it is. Nothing lies within it but that path:
    // not the folder the file would be in, and not the folders around it.
    CHECK(!pathIsWithin("/logs", "/logs/boot.log") && !pathIsWithin("/", "/logs/boot.log"), "the folder of a path is not within that path");
    CHECK(!pathIsWithin("/logs/other.log", "/logs/boot.log") && !pathIsWithin("/logs/sub", "/logs/boot.log"), "nor is anything beside it");
}

// The folder a browser is confined to. A folder to navigate to may be
// resolved and clamped; this one has to come out as exactly the folder that
// was asked for, or not at all. Falling back to "/" would confine the browser
// to the whole card.
static void testNormalizeRootPath()
{
    char out[32];

    printf("normalizeRootPath\n");

    CHECK(normalizeRootPath("/logs", out, sizeof(out)) && strcmp(out, "/logs") == 0, "plain root accepted");
    CHECK(normalizeRootPath("/", out, sizeof(out)) && strcmp(out, "/") == 0, "the top folder accepted when it is asked for");
    CHECK(normalizeRootPath("logs", out, sizeof(out)) && strcmp(out, "/logs") == 0, "leading separator added");
    CHECK(normalizeRootPath("/logs/", out, sizeof(out)) && strcmp(out, "/logs") == 0, "trailing separator removed");
    CHECK(normalizeRootPath("//logs///a//", out, sizeof(out)) && strcmp(out, "/logs/a") == 0, "repeated separators squeezed");
    CHECK(normalizeRootPath("/logs/./x", out, sizeof(out)) && strcmp(out, "/logs/x") == 0, "dot segment dropped: still the same folder");
    CHECK(normalizeRootPath("/logs/.", out, sizeof(out)) && strcmp(out, "/logs") == 0, "trailing dot segment dropped");
    CHECK(normalizeRootPath("/logs/..a", out, sizeof(out)) && strcmp(out, "/logs/..a") == 0, "a name that starts with two dots is a name");
    CHECK(normalizeRootPath("/logs/...", out, sizeof(out)) && strcmp(out, "/logs/...") == 0, "three dots are a name");

    // A name with a dot in it may be a folder. It stays whole: cutting it
    // off as a file name would leave the folder above as the root.
    CHECK(normalizeRootPath("/GAMES.OLD", out, sizeof(out)) && strcmp(out, "/GAMES.OLD") == 0, "a folder with a dot in its name is the root, not the top folder");
    CHECK(normalizeRootPath("/GAMES.OLD/", out, sizeof(out)) && strcmp(out, "/GAMES.OLD") == 0, "with or without a trailing separator");
    CHECK(normalizeRootPath("/logs/v1.2", out, sizeof(out)) && strcmp(out, "/logs/v1.2") == 0, "below another folder as well");
    CHECK(normalizeRootPath("/a.b/c.d/e", out, sizeof(out)) && strcmp(out, "/a.b/c.d/e") == 0, "and with dots in the folders above it");

    // A parent segment names a different folder than the text before it
    CHECK(!normalizeRootPath("/logs/../secret", out, sizeof(out)), "parent segment refused");
    CHECK(out[0] == '\0', "a refused root leaves no path behind");
    CHECK(!normalizeRootPath("/logs/..", out, sizeof(out)) && out[0] == '\0', "parent segment at the end refused, not resolved to the top folder");
    CHECK(!normalizeRootPath("/logs/../", out, sizeof(out)) && out[0] == '\0', "the same with a trailing separator");
    CHECK(!normalizeRootPath("/..", out, sizeof(out)) && out[0] == '\0', "climbing above the top refused, not clamped");
    CHECK(!normalizeRootPath("../logs", out, sizeof(out)) && out[0] == '\0', "leading parent segment refused");
    CHECK(!normalizeRootPath("/logs/../logs", out, sizeof(out)) && out[0] == '\0', "refused even when it leads back to the same folder");

    // An empty path is what a failed allocation hands over
    CHECK(!normalizeRootPath("", out, sizeof(out)) && out[0] == '\0', "empty path refused, not taken for the top folder");
    CHECK(!normalizeRootPath(nullptr, out, sizeof(out)) && out[0] == '\0', "null path refused");

    // The boundary of the buffer: 7 characters and the terminator fit in 8
    char exact[8];
    CHECK(normalizeRootPath("/abcdef", exact, sizeof(exact)) && strcmp(exact, "/abcdef") == 0, "a root that fills the buffer exactly is accepted");
    CHECK(normalizeRootPath("/abcdef/", exact, sizeof(exact)) && strcmp(exact, "/abcdef") == 0, "a separator beyond the exact fit does not count");
    CHECK(!normalizeRootPath("/abcdefg", exact, sizeof(exact)), "one character more is refused");
    CHECK(exact[0] == '\0', "and leaves no path behind, least of all the top folder");
    CHECK(!normalizeRootPath("/abc/defgh", exact, sizeof(exact)) && exact[0] == '\0', "a root that overflows in its second segment leaves nothing of its first");
    CHECK(!normalizeRootPath("/abcdefgh/..", exact, sizeof(exact)) && exact[0] == '\0', "a parent segment behind one that does not fit is refused, where normalizePath() would let it remove that one");

    // As the browser calls it: a 128-byte buffer
    char buffer[128];
    char path[201];
    memset(path, 'a', sizeof(path));
    path[0] = '/';
    path[127] = '\0';
    CHECK(normalizeRootPath(path, buffer, sizeof(buffer)) && strlen(buffer) == 127, "127 characters fit the browser's buffer");
    path[127] = 'a';
    path[128] = '\0';
    CHECK(!normalizeRootPath(path, buffer, sizeof(buffer)) && buffer[0] == '\0', "128 characters are refused");
    path[128] = 'a';
    path[200] = '\0';
    CHECK(!normalizeRootPath(path, buffer, sizeof(buffer)) && buffer[0] == '\0', "200 characters are refused");

    CHECK(!normalizeRootPath("/logs", nullptr, sizeof(out)), "null output refused");
    CHECK(!normalizeRootPath("/logs", out, 1), "capacity below the top folder refused");
    out[0] = 'x';
    CHECK(!normalizeRootPath("/logs", out, 0) && out[0] == 'x', "no capacity refused, and nothing written");
}

// heapHasRoom() asks the heap for a block and 512 bytes more and gives it back
static void testHeapHasRoom()
{
    printf("heapHasRoom\n");

    CHECK(heapHasRoom(0), "nothing asked for: the headroom alone, which the host has");
    CHECK(heapHasRoom(4096), "a page of 4096 bytes and the headroom fit the host's heap");
    CHECK(heapHasRoom(4096) && heapHasRoom(4096), "the block is given back: asked twice, it fits twice");
    CHECK(!heapHasRoom((size_t)-1), "the largest request is refused: with the headroom added it would wrap to 511 bytes, which any heap has");
    CHECK(!heapHasRoom((size_t)-1 - 511), "a request that wraps to 0 with the headroom added is refused as well");

    fakeHeapRoomLimit() = 4096 + 512;
    CHECK(heapHasRoom(4096), "a heap with room for 4096 bytes and the headroom has room for a page of 4096");
    CHECK(!heapHasRoom(4097), "not for one byte more: the headroom is not given up for the block");
    fakeHeapRoomLimit() = SIZE_MAX;
}

// heapBlockClearOfStack() asks where a block landed, which on a host is the
// gap a test plays between the heap and the stack
static void testHeapBlockClearOfStack()
{
    printf("heapBlockClearOfStack\n");

    char block[16];
    CHECK(heapBlockClearOfStack(block, sizeof(block)), "a block on a heap far from the stack is clear of it");
    fakeHeapStackGap() = 512;
    CHECK(heapBlockClearOfStack(block, sizeof(block)), "512 bytes below the stack is clear");
    fakeHeapStackGap() = 511;
    CHECK(!heapBlockClearOfStack(block, sizeof(block)), "511 is not");
    fakeHeapStackGap() = 8192;
}

// pathNamesFile() takes a dot in the last part of a path for a file name,
// unless that part is "." or ".."
static void testPathNamesFile()
{
    printf("pathNamesFile\n");

    CHECK(pathNamesFile("/GAMES/ZORK.TXT") && pathNamesFile("ZORK.TXT"), "a last part with a dot in it names a file, with folders before it or without");
    CHECK(pathNamesFile("/GAMES.OLD"), "so does a folder with a dot in its name: only the card can tell the two apart");
    CHECK(pathNamesFile("/GAMES/.HIDDEN"), "a name that starts with a dot is a name");
    CHECK(!pathNamesFile("/GAMES") && !pathNamesFile("/") && !pathNamesFile("GAMES"), "a last part without a dot names no file");
    CHECK(!pathNamesFile("/GAMES.OLD/PONG") && !pathNamesFile("/GAMES.OLD/"), "a dot in a folder before the last part does not count");
    CHECK(!pathNamesFile("/GAMES/..") && !pathNamesFile(".."), "a last part of .. is the folder above, no file name");
    CHECK(!pathNamesFile("/GAMES/.") && !pathNamesFile("."), "a last part of . is the folder itself, no file name");
    CHECK(pathNamesFile("/GAMES/...") && pathNamesFile("/GAMES/..A"), "three dots, or two and a letter, are a name");
    CHECK(!pathNamesFile("") && !pathNamesFile(nullptr), "no path names no file");
}

// pathToUpperCase() puts the letters of a path in capitals, as the card lists its short names
static void testPathToUpperCase()
{
    printf("pathToUpperCase\n");

    char path[] = "/logs/Day-1/a_b.txt";
    pathToUpperCase(path);
    CHECK(strcmp(path, "/LOGS/DAY-1/A_B.TXT") == 0, "small letters become capitals; capitals, digits, slashes and signs stay");

    char bytes[] = {'/', 'a', (char)0xE4, 'z', '\0'};
    pathToUpperCase(bytes);
    CHECK(bytes[1] == 'A' && bytes[2] == (char)0xE4 && bytes[3] == 'Z', "a byte beyond ASCII is left as it is");

    char empty[] = "";
    pathToUpperCase(empty);
    pathToUpperCase(nullptr);
    CHECK(empty[0] == '\0', "an empty path and no path are left alone");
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

    // The header of ContentScreen: its title is 8 pixels high at text size 1
    // and is tried at every size from that of the display down
    CHECK(centeredOffset(34, 24) == 5 && centeredOffset(34, 16) == 9 && centeredOffset(34, 8) == 13, "a header of 34 pixels: size 3 starts at 5, size 2 at 9, size 1 at 13");
    CHECK(centeredOffset(20, 16) == 2 && centeredOffset(20, 8) == 6, "the header of 20 pixels of a short display: size 2 at 2, size 1 at 6");
    CHECK(centeredOffset(10, 8) == 1, "the header of 10 pixels of a small display: size 1 at 1");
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

static void testOverlayTextY()
{
    printf("overlayTextY\n");

    // The bands the screens have, each with the text it carries
    CHECK(overlayTextY(208, 20, 16) == 210, "size-2 text in a 20-pixel footer starts 2 below its top");
    CHECK(overlayTextY(202, 26, 16) == 207, "size-2 text in a 26-pixel button footer starts 5 below its top");
    CHECK(overlayTextY(52, 10, 8) == 53, "size-1 text in the 10-pixel band of a small panel starts 1 below its top");
    CHECK(overlayTextY(42, 20, 8) == 48, "size-1 text in the 20-pixel button footer of a small panel starts 6 below its top");
    CHECK(overlayTextY(52, 8, 8) == 52, "text as high as its band starts at the top of the band");
    CHECK(overlayTextY(52, 9, 8) == 52, "one spare pixel goes below the text");

    // Size-2 text in the 10-pixel band is what alert() and confirm() drew on a
    // small panel. (10 - 16) / 2 is 32765 in 16-bit unsigned arithmetic; added
    // to the top of the band and taken as the int16_t a cursor is set with,
    // that is a line some 32,000 pixels above the panel.
    CHECK(overlayTextY(52, 10, 16) == 52, "16-pixel text in a 10-pixel band starts at the top of the band");
    CHECK((int16_t)overlayTextY(52, 10, 16) >= 0, "and is not negative as the int16_t a cursor takes");
    CHECK(overlayTextY(118, 9, 8) == 118, "8-pixel text in a 9-pixel band starts at its top");
    CHECK(overlayTextY(52, 0, 8) == 52, "text in a band of no height starts at its top");
    CHECK(overlayTextY(0, 10, 16) == 0, "a band at the top of the panel keeps its text on the panel");
    CHECK(overlayTextY(310, 10, 65535) == 310, "text of any height starts no higher than the band");
    CHECK(overlayTextY(0, 65535, 1) == 32767, "the lowest start in the highest band is 32767");

    bool atTop = true;
    bool centered = true;
    const uint16_t tops[] = {0, 1, 42, 52, 118, 208, 300, 470};
    for (uint16_t top : tops)
    {
        for (uint16_t height = 0; height <= 40; height++)
        {
            for (uint16_t text = 0; text <= 40; text++)
            {
                int32_t above = (int32_t)overlayTextY(top, height, text) - top;
                int32_t below = (int32_t)height - text - above;
                if (text > height && above != 0)
                {
                    atTop = false;
                }
                if (text <= height && below != above && below != above + 1)
                {
                    printf("       overlayTextY(%u, %u, %u) leaves %d above and %d below\n", top, height, text, (int)above, (int)below);
                    centered = false;
                }
            }
        }
    }
    CHECK(atTop, "every band up to 40 pixels: text higher than the band starts at its top");
    CHECK(centered, "every band up to 40 pixels: text that fits has the same room above and below, or one pixel more below");
}

// Whether two runs of rows share a row: a menu row and the band of a
// notification that stands on the bottom of the content area
static void testRowsOverlap()
{
    printf("rowsOverlap\n");

    CHECK(rowsOverlap(50, 10, 52, 10) && rowsOverlap(52, 10, 50, 10), "the fifth menu row of 128x64, rows 50 to 59, and the band from 52 share rows, whichever is named first");
    CHECK(!rowsOverlap(40, 10, 50, 10) && !rowsOverlap(50, 10, 40, 10), "a run that ends where the other starts shares none");
    CHECK(rowsOverlap(41, 10, 50, 10), "one row in common is enough");
    CHECK(!rowsOverlap(50, 0, 40, 20) && !rowsOverlap(40, 20, 50, 0), "a run of no rows shares none");
    CHECK(rowsOverlap(65530, 10, 65535, 1) && !rowsOverlap(65530, 10, 0, 1), "a run that passes 16 bits does not come back to the top of the panel");

    bool asRows = true;
    for (uint16_t firstTop = 0; firstTop < 40; firstTop++)
    {
        for (uint16_t firstHeight = 0; firstHeight < 12; firstHeight++)
        {
            for (uint16_t secondTop = 0; secondTop < 40; secondTop++)
            {
                for (uint16_t secondHeight = 0; secondHeight < 12; secondHeight++)
                {
                    bool shared = false;
                    for (uint16_t row = firstTop; row < firstTop + firstHeight; row++)
                    {
                        shared = shared || (row >= secondTop && row < secondTop + secondHeight);
                    }
                    asRows = asRows && rowsOverlap(firstTop, firstHeight, secondTop, secondHeight) == shared;
                }
            }
        }
    }
    CHECK(asRows, "for every pair of runs up to row 51 it is true exactly when a row lies in both");
}

// The layout of a confirmation with labels of so many characters. A label is
// drawn with its marker, "<Left" from 2 pixels inside the left edge of the
// panel and "Right>" up to 2 pixels inside the right edge.
static ConfirmLayout confirmOf(uint16_t panelWidth, uint8_t glyphWidth, uint8_t leftChars, uint8_t rightChars)
{
    return confirmLayout(panelWidth, (uint16_t)(leftChars * glyphWidth), (uint16_t)(rightChars * glyphWidth), glyphWidth);
}

static bool sameConfirm(const ConfirmLayout &layout, uint16_t messageX, uint16_t messageWidth)
{
    return layout.messageX == messageX && layout.messageWidth == messageWidth;
}

static void testConfirmLayout()
{
    printf("confirmLayout\n");

    // "Cancel" and "OK", the labels confirm() has by default, in size-2 text.
    // "<Cancel" covers pixels 2 to 85 and "OK>" starts at 282.
    ConfirmLayout wide = confirmOf(320, 12, 6, 2);
    CHECK(wide.messageWidth == 184, "320 pixels, default labels: 184 pixels are left for the message");
    CHECK(wide.messageX == 92, "they start 6 pixels after \"<Cancel\"");
    CHECK(wide.messageX + wide.messageWidth == 276, "they end 6 pixels before \"OK>\"");

    // The same labels in size-1 text on a small panel: "<Cancel" ends at 43
    ConfirmLayout narrow = confirmOf(128, 6, 6, 2);
    CHECK(narrow.messageWidth == 52, "128 pixels, size-1 text: 52 pixels are left, 8 characters");
    CHECK(narrow.messageX == 50, "they start 6 pixels after \"<Cancel\"");

    // In size-2 text those labels need 136 of the 128 pixels
    ConfirmLayout none = confirmOf(128, 12, 6, 2);
    CHECK(none.messageWidth == 0, "128 pixels, size-2 text: no width is left");
    CHECK(none.messageX <= 128, "a region of no width still lies on the panel");

    CHECK(sameConfirm(confirmOf(320, 12, 0, 2), 4, 272), "no left label: the message starts 4 pixels inside the panel");
    CHECK(sameConfirm(confirmOf(320, 12, 6, 0), 92, 224), "no right label: the message ends 4 pixels inside the panel");
    CHECK(sameConfirm(confirmOf(320, 12, 0, 0), 4, 312), "no labels: the message has the panel less 4 pixels either side");
    CHECK(sameConfirm(confirmOf(320, 12, 4, 4), 68, 184), "labels of one length: the region is centered on the panel");
    // "<Stay here" ends at 121 and "Go back now>" starts at 174
    CHECK(sameConfirm(confirmOf(320, 12, 9, 11), 128, 40), "\"Stay here\" and \"Go back now\": 40 pixels between them");
    CHECK(sameConfirm(confirmOf(320, 12, 11, 9), 152, 40), "the labels swapped: the same 40 pixels, further right");

    // Around the panel that the labels and margins fill exactly: 76 pixels
    CHECK(sameConfirm(confirmOf(77, 6, 6, 2), 50, 1), "one pixel more than the labels need is one pixel for the message");
    CHECK(confirmOf(76, 6, 6, 2).messageWidth == 0, "exactly what the labels need leaves no width");
    CHECK(confirmOf(75, 6, 6, 2).messageWidth == 0, "one pixel less leaves no width, not 65535");
    CHECK(confirmOf(64, 6, 6, 2).messageWidth == 0, "a 64-pixel panel has no room beside the default labels");

    // Widths no panel has. A label with its marker and margins passes 65535
    // here, and the sum of two labels does so sooner.
    CHECK(confirmLayout(320, 65535, 0, 12).messageWidth == 0, "a left label of 65535 pixels leaves no width");
    CHECK(confirmLayout(320, 0, 65535, 12).messageWidth == 0, "a right label of 65535 pixels leaves no width");
    CHECK(confirmLayout(320, 65520, 0, 12).messageWidth == 0, "a left label whose marker passes 65535 leaves no width");
    CHECK(confirmLayout(320, 40000, 40000, 12).messageWidth == 0, "two labels that together pass 65535 leave no width");
    CHECK(confirmLayout(320, 65535, 65535, 255).messageX <= 320, "the region of no width lies on the panel then as well");
    CHECK(sameConfirm(confirmLayout(65535, 0, 0, 6), 4, 65527), "the widest panel without labels keeps its width");
    CHECK(sameConfirm(confirmLayout(0, 0, 0, 6), 0, 0), "a panel of no width has no region");
    CHECK(sameConfirm(confirmLayout(3, 0, 0, 6), 3, 0), "a panel narrower than a margin has none either");

    // Every pairing of labels up to 30 characters on the panel widths in use,
    // against the pixels the labels cover
    bool clear = true;
    bool allUsed = true;
    bool onPanel = true;
    const uint16_t widths[] = {64, 96, 128, 160, 240, 320, 480};
    const uint8_t glyphs[] = {6, 12, 18};
    for (uint16_t width : widths)
    {
        for (uint8_t glyph : glyphs)
        {
            for (uint8_t leftChars = 0; leftChars <= 30; leftChars++)
            {
                for (uint8_t rightChars = 0; rightChars <= 30; rightChars++)
                {
                    ConfirmLayout layout = confirmOf(width, glyph, leftChars, rightChars);

                    // One past the last pixel of the left label, the first of the right one
                    int32_t leftEnd = leftChars ? 2 + glyph * (leftChars + 1) : 0;
                    int32_t rightStart = rightChars ? (int32_t)width - 2 - glyph * (rightChars + 1) : width;
                    int32_t start = leftEnd + (leftChars ? 6 : 4);
                    int32_t end = rightStart - (rightChars ? 6 : 4);
                    int32_t messageEnd = (int32_t)layout.messageX + layout.messageWidth;

                    if (layout.messageX > width || messageEnd > width)
                    {
                        onPanel = false;
                    }
                    if (layout.messageWidth > 0 && (layout.messageX < start || messageEnd > end))
                    {
                        clear = false;
                    }
                    if (layout.messageWidth != ((end > start) ? end - start : 0) ||
                        (layout.messageWidth > 0 && layout.messageX != start))
                    {
                        allUsed = false;
                    }
                }
            }
        }
    }
    CHECK(onPanel, "every pairing: the region lies on the panel");
    CHECK(clear, "every pairing: the region keeps 6 pixels from either label");
    CHECK(allUsed, "every pairing: the region is all the room between the labels");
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

// A list whose items are enabled one by one, and what the helper asked of it
struct EnabledList
{
    const bool *enabled;
    uint8_t count;
    mutable uint16_t outOfRange; // Times it was asked about an item it does not have
};

static bool listItemEnabled(uint8_t index, const void *context)
{
    const EnabledList *list = static_cast<const EnabledList *>(context);
    if (index >= list->count)
    {
        list->outOfRange++;
        return true; // What the default hook of a screen answers for any index
    }
    return list->enabled[index];
}

// Out-of-range questions over every list used below
static uint16_t strayQuestions = 0;

// Settle from `from`, expecting to end on `expected`
static bool settlesOn(const bool *enabled, uint8_t count, uint8_t from, bool forward, uint8_t expected)
{
    EnabledList list = {enabled, count, 0};
    uint8_t index = from;
    bool found = findEnabledIndex(index, count, forward, listItemEnabled, &list);
    strayQuestions += list.outOfRange;
    return found && index == expected;
}

// Settle from `from`, expecting a refusal that leaves the index alone
static bool refusesToSettle(const bool *enabled, uint8_t count, uint8_t from, bool forward)
{
    EnabledList list = {enabled, count, 0};
    uint8_t index = from;
    bool found = findEnabledIndex(index, count, forward, listItemEnabled, &list);
    strayQuestions += list.outOfRange;
    return !found && index == from;
}

// One step from `from`, expecting to land on `expected`
static bool movesTo(const bool *enabled, uint8_t count, uint8_t from, bool forward, uint8_t expected)
{
    EnabledList list = {enabled, count, 0};
    uint8_t index = from;
    bool moved = stepEnabledIndex(index, count, forward, listItemEnabled, &list);
    strayQuestions += list.outOfRange;
    return moved && index == expected;
}

// One step from `from`, expecting a refusal that leaves the index alone
static bool refusesToMove(const bool *enabled, uint8_t count, uint8_t from, bool forward)
{
    EnabledList list = {enabled, count, 0};
    uint8_t index = from;
    bool moved = stepEnabledIndex(index, count, forward, listItemEnabled, &list);
    strayQuestions += list.outOfRange;
    return !moved && index == from;
}

static void testEnabledIndex()
{
    static const bool ALL[] = {true, true, true};
    static const bool NONE[] = {false, false, false};
    static const bool FIRST_OFF[] = {false, true, true};
    static const bool ONLY_FIRST[] = {true, false, false};
    static const bool ONLY_MIDDLE[] = {false, true, false};
    static const bool ONLY_LAST[] = {false, false, true};
    static const bool MIDDLE_OFF[] = {true, false, true};
    static const bool LAST_OFF[] = {true, true, false};
    static const bool ONE_ON[] = {true};
    static const bool ONE_OFF[] = {false};

    printf("findEnabledIndex\n");
    strayQuestions = 0;

    CHECK(settlesOn(ALL, 3, 1, true, 1), "an enabled item stays selected");
    CHECK(settlesOn(FIRST_OFF, 3, 0, true, 1), "a disabled item gives way to the next enabled one");
    CHECK(settlesOn(ONLY_FIRST, 3, 1, true, 0), "the search forward wraps to the first item");
    CHECK(settlesOn(MIDDLE_OFF, 3, 1, false, 0), "the search backward finds the item before");
    CHECK(settlesOn(ONLY_LAST, 3, 0, false, 2), "the search backward wraps to the last item");
    CHECK(settlesOn(ONE_ON, 1, 0, true, 0), "a single enabled item is selected");

    // A selection left behind when the list shrank starts from the last item
    CHECK(settlesOn(ALL, 3, 5, true, 2), "an index past the end settles on the last item");
    CHECK(settlesOn(ALL, 3, 255, false, 2), "index 255 settles on the last item");
    CHECK(settlesOn(LAST_OFF, 3, 5, true, 0), "past the end with the last item disabled: forward wraps to the first");
    CHECK(settlesOn(LAST_OFF, 3, 5, false, 1), "past the end with the last item disabled: backward to the one before");

    // ButtonScreen learns that its buttons changed when it next draws or
    // handles a key, with the selection it had for the buttons before
    CHECK(settlesOn(ALL, 2, 5, true, 1), "the last of 6 buttons was selected and 2 are left: the second is selected");
    CHECK(settlesOn(ONLY_FIRST, 2, 5, true, 0), "and with the second disabled, the first");
    CHECK(settlesOn(ALL, 1, 3, true, 0), "one button left: it is selected");
    CHECK(refusesToSettle(ALL, 0, 5, true), "no button left: nothing is selected");

    // Nothing can be selected in an empty list, nor in one whose items are
    // all disabled. Answering 0, the start or count - 1 names an item the
    // caller then draws as selected and activates.
    CHECK(refusesToSettle(ALL, 0, 0, true), "an empty list has nothing to settle on");
    CHECK(refusesToSettle(ALL, 0, 7, false), "an empty list leaves a stale index alone");
    CHECK(refusesToSettle(NONE, 3, 0, true), "a list of disabled items has nothing to settle on");
    CHECK(refusesToSettle(NONE, 3, 2, false), "nor searching backward");
    CHECK(refusesToSettle(NONE, 3, 9, true), "nor from an index past its end");
    CHECK(refusesToSettle(ONE_OFF, 1, 0, true), "a single disabled item is not selected");

    printf("stepEnabledIndex\n");

    CHECK(movesTo(ALL, 3, 0, true, 1), "forward from the first item");
    CHECK(movesTo(ALL, 3, 2, true, 0), "forward from the last item wraps to the first");
    CHECK(movesTo(ALL, 3, 1, false, 0), "backward to the first item");
    CHECK(movesTo(ALL, 3, 0, false, 2), "backward from the first item wraps to the last");

    CHECK(movesTo(MIDDLE_OFF, 3, 0, true, 2), "forward skips a disabled item");
    CHECK(movesTo(MIDDLE_OFF, 3, 2, false, 0), "backward skips a disabled item");
    CHECK(movesTo(LAST_OFF, 3, 1, true, 0), "forward skips a disabled last item and wraps");
    CHECK(movesTo(FIRST_OFF, 3, 1, false, 2), "backward skips a disabled first item and wraps");
    CHECK(movesTo(MIDDLE_OFF, 3, 1, true, 2), "forward from a disabled item");
    CHECK(movesTo(MIDDLE_OFF, 3, 1, false, 0), "backward from a disabled item");

    CHECK(movesTo(ONLY_MIDDLE, 3, 1, true, 1), "the only enabled item stays selected going forward");
    CHECK(movesTo(ONLY_MIDDLE, 3, 1, false, 1), "the only enabled item stays selected going backward");
    CHECK(movesTo(ONE_ON, 1, 0, true, 0), "a single item stays selected going forward");
    CHECK(movesTo(ONE_ON, 1, 0, false, 0), "a single item stays selected going backward");

    // An empty menu used to answer count - 1, which is 255 in a uint8_t, and
    // then asked the subclass whether item 255 was enabled.
    CHECK(refusesToMove(ALL, 0, 0, true), "forward in an empty list is refused");
    CHECK(refusesToMove(ALL, 0, 0, false), "backward in an empty list is refused");
    CHECK(refusesToMove(ALL, 0, 255, true), "an empty list leaves index 255 alone");

    // With every item disabled the selection used to walk onto the next
    // disabled item.
    CHECK(refusesToMove(NONE, 3, 0, true), "forward among disabled items is refused");
    CHECK(refusesToMove(NONE, 3, 0, false), "backward among disabled items is refused");
    CHECK(refusesToMove(NONE, 3, 1, true), "forward from the middle of disabled items is refused");
    CHECK(refusesToMove(NONE, 3, 2, false), "backward from the last of disabled items is refused");
    CHECK(refusesToMove(ONE_OFF, 1, 0, true), "a single disabled item refuses a step forward");
    CHECK(refusesToMove(ONE_OFF, 1, 0, false), "a single disabled item refuses a step backward");

    // A selection left past the end of a list that shrank is the position
    // just after the last item, as it is for stepIndex()
    CHECK(movesTo(ALL, 2, 5, true, 0), "forward from past the end wraps to the first item");
    CHECK(movesTo(ALL, 2, 5, false, 1), "backward from past the end lands on the last item");
    CHECK(movesTo(ALL, 2, 255, true, 0), "forward from index 255 wraps to the first item");
    CHECK(movesTo(ALL, 2, 255, false, 1), "backward from index 255 lands on the last item");
    CHECK(movesTo(FIRST_OFF, 2, 5, true, 1), "forward from past the end skips a disabled first item");
    CHECK(movesTo(LAST_OFF + 1, 2, 5, false, 0), "backward from past the end skips a disabled last item");
    CHECK(refusesToMove(NONE, 2, 5, true), "past the end of a list of disabled items is refused");

    bool many[255];
    for (bool &flag : many)
    {
        flag = true;
    }
    CHECK(movesTo(many, 255, 254, true, 0), "forward from the last of 255 items wraps");
    CHECK(movesTo(many, 255, 0, false, 254), "backward from the first of 255 items wraps");
    for (bool &flag : many)
    {
        flag = false;
    }
    many[254] = true;
    CHECK(movesTo(many, 255, 0, true, 254), "forward across 253 disabled items");
    CHECK(movesTo(many, 255, 254, true, 254), "the only enabled item of 255 stays selected");
    CHECK(settlesOn(many, 255, 0, true, 254), "settling searches all 255 items");
    many[254] = false;
    CHECK(refusesToMove(many, 255, 0, false), "255 disabled items refuse a step");

    // Every list of up to 6 items, every start including two past the end,
    // both directions, against a walk written out item by item
    bool stepMatches = true;
    bool settleMatches = true;
    for (uint8_t count = 0; count <= 6; count++)
    {
        for (uint8_t mask = 0; mask < (1u << count); mask++)
        {
            bool enabled[6];
            for (uint8_t i = 0; i < 6; i++)
            {
                enabled[i] = (mask >> i) & 1u;
            }

            for (uint8_t from = 0; from <= count + 2; from++)
            {
                for (uint8_t direction = 0; direction < 2; direction++)
                {
                    bool forward = (direction == 0);

                    // The item one step away, then on in the same direction
                    int expectedStep = -1;
                    int expectedSettle = -1;
                    if (count > 0)
                    {
                        int position = (from < count) ? from : (forward ? count - 1 : count);
                        for (uint8_t tried = 0; tried < count && expectedStep < 0; tried++)
                        {
                            position = forward ? (position + 1) % count : (position + count - 1) % count;
                            if (enabled[position])
                            {
                                expectedStep = position;
                            }
                        }

                        position = (from < count) ? from : count - 1;
                        for (uint8_t tried = 0; tried < count && expectedSettle < 0; tried++)
                        {
                            if (enabled[position])
                            {
                                expectedSettle = position;
                            }
                            position = forward ? (position + 1) % count : (position + count - 1) % count;
                        }
                    }

                    bool stepOk = (expectedStep < 0) ? refusesToMove(enabled, count, from, forward)
                                                     : movesTo(enabled, count, from, forward, (uint8_t)expectedStep);
                    bool settleOk = (expectedSettle < 0) ? refusesToSettle(enabled, count, from, forward)
                                                         : settlesOn(enabled, count, from, forward, (uint8_t)expectedSettle);
                    if (!stepOk && stepMatches)
                    {
                        printf("       first miss: a step %s from %u in %u items (enabled mask %u) does not give %d\n",
                               forward ? "forward" : "backward", from, count, mask, expectedStep);
                    }
                    if (!settleOk && settleMatches)
                    {
                        printf("       first miss: settling %s from %u in %u items (enabled mask %u) does not give %d\n",
                               forward ? "forward" : "backward", from, count, mask, expectedSettle);
                    }
                    stepMatches = stepMatches && stepOk;
                    settleMatches = settleMatches && settleOk;
                }
            }
        }
    }
    CHECK(stepMatches, "a step lands on the next enabled item for every list of up to 6 items");
    CHECK(settleMatches, "settling finds the nearest enabled item for every list of up to 6 items");

    CHECK(strayQuestions == 0, "no list was asked about an item it does not have");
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

    printf("pageItemCount\n");

    // 45 lines at 20 per page, as the text viewer pages a file
    CHECK(pageItemCount(0, 20, 45) == 20, "a full first page");
    CHECK(pageItemCount(1, 20, 45) == 20, "a full middle page");
    CHECK(pageItemCount(2, 20, 45) == 5, "the last page holds the remainder");
    CHECK(pageItemCount(2, 20, 60) == 20, "an exactly full last page");
    CHECK(pageItemCount(0, 20, 1) == 1, "a single item");
    CHECK(pageItemCount(0, 20, 0) == 0, "nothing to show leaves page 0 empty");
    CHECK(pageItemCount(0, 0, 45) == 0, "nothing per page shows nothing");
    CHECK(pageItemCount(7, 0, 45) == 0, "nothing per page shows nothing on a later page");

    // The page that is showing can end up past the end: the file was
    // truncated, or fewer pages are left after a recount. `end - start` is
    // then negative, which unsigned arithmetic turns into a count of billions.
    CHECK(pageItemCount(3, 20, 60) == 0, "the page after the last is empty");
    CHECK(pageItemCount(2, 20, 0) == 0, "a file emptied while page 3 was showing leaves nothing to read");
    CHECK(pageItemCount(3, 20, 45) == 0, "a page past the end of a file that shrank is empty");
    CHECK(pageItemCount(5, 20, 1) == 0, "a far page of a one-line file is empty");
    CHECK(pageItemCount(1, 65535, 10) == 0, "the second page of a file smaller than one page is empty");
    CHECK(pageItemCount(0xFFFFFFFFul, 1, 0) == 0, "the largest page of nothing is empty");

    CHECK(pageItemCount(0, 65535, 10) == 10, "fewer items than the largest page size");
    CHECK(pageItemCount(0, 65535, 65535) == 65535, "the largest page, exactly full");
    CHECK(pageItemCount(1, 65535, 65536) == 1, "one item over the largest page");
    CHECK(pageItemCount(0xFFFFFFFEul, 1, 0xFFFFFFFFul) == 1, "the last page of the largest total at one per page");
    CHECK(pageItemCount(0xFFFFFFFFul, 1, 0xFFFFFFFFul) == 0, "one page past the largest total");
    CHECK(pageItemCount(65536ul, 65535, 0xFFFFFFFFul) == 65535, "the last page of the largest total at the largest page size");
    CHECK(pageItemCount(65537ul, 65535, 0xFFFFFFFFul) == 0, "one page past it");

    // 0x80000000 * 2 wraps to 0, which would pass for the first page
    CHECK(pageItemCount(0x80000000ul, 2, 10) == 0, "a page whose start does not fit in 32 bits is past the end");
    CHECK(pageItemCount(0x00010001ul, 65535, 0xFFFFFFFFul) == 0, "nor does a start that wraps at the largest page size");

    bool firstPageHoldsWhatFits = true;
    bool lastPageHoldsTheRest = true;
    bool nothingPastTheEnd = true;
    for (uint32_t total : EDGES_32)
    {
        for (uint16_t perPage : PAGE_SIZES)
        {
            uint32_t pages = pageCount(total, perPage);

            if (pageItemCount(0, perPage, total) != ((total < perPage) ? total : perPage))
            {
                printf("       the first page of %lu items at %u per page holds %lu\n", (unsigned long)total,
                       perPage, (unsigned long)pageItemCount(0, perPage, total));
                firstPageHoldsWhatFits = false;
            }

            if (pages > 0)
            {
                uint32_t rest = total - pageFirstIndex(pages - 1, perPage);
                if (pageItemCount(pages - 1, perPage, total) != rest || rest == 0 || rest > perPage)
                {
                    printf("       the last page of %lu items at %u per page holds %lu\n", (unsigned long)total,
                           perPage, (unsigned long)pageItemCount(pages - 1, perPage, total));
                    lastPageHoldsTheRest = false;
                }
            }

            for (uint32_t page : EDGES_32)
            {
                if (page >= pages && pageItemCount(page, perPage, total) != 0)
                {
                    printf("       page %lu of %lu items at %u per page holds %lu\n", (unsigned long)page,
                           (unsigned long)total, perPage, (unsigned long)pageItemCount(page, perPage, total));
                    nothingPastTheEnd = false;
                }
            }
        }
    }
    CHECK(firstPageHoldsWhatFits, "the first page holds what fits, or everything");
    CHECK(lastPageHoldsTheRest, "the last page holds the rest: at least one item, at most a page");
    CHECK(nothingPastTheEnd, "no page at or past the page count holds anything");

    bool pagesAddUp = true;
    for (uint32_t total = 0; total <= 300; total++)
    {
        for (uint16_t perPage = 1; perPage <= 40; perPage++)
        {
            uint32_t sum = 0;
            for (uint32_t page = 0; page < pageCount(total, perPage) + 2; page++)
            {
                sum += pageItemCount(page, perPage, total);
            }
            if (sum != total)
            {
                printf("       the pages of %lu items at %u per page hold %lu\n", (unsigned long)total, perPage,
                       (unsigned long)sum);
                pagesAddUp = false;
            }
        }
    }
    CHECK(pagesAddUp, "the pages of a list hold every item once, and the two after them nothing");

    printf("pageClamp\n");

    CHECK(pageClamp(0, 5) == 0, "the first page stays");
    CHECK(pageClamp(4, 5) == 4, "the last page stays");
    CHECK(pageClamp(5, 5) == 4, "one past the end lands on the last page");
    CHECK(pageClamp(9, 5) == 4, "far past the end lands on the last page");
    CHECK(pageClamp(0, 1) == 0, "the only page stays");
    CHECK(pageClamp(3, 1) == 0, "past the only page lands on it");
    CHECK(pageClamp(0, 0) == 0, "page 0 of nothing stays");
    CHECK(pageClamp(0xFFFFFFFEul, 0xFFFFFFFFul) == 0xFFFFFFFEul, "the largest last page stays");
    CHECK(pageClamp(0xFFFFFFFFul, 0xFFFFFFFFul) == 0xFFFFFFFEul, "one past the largest last page");

    // With no pages left there is no last page to land on. Page 0 is the one
    // position that is correct again as soon as the list has an item.
    CHECK(pageClamp(2, 0) == 0, "no pages left: back to page 0");
    CHECK(pageClamp(1, 0) == 0, "no pages left, from page 1: back to page 0");
    CHECK(pageClamp(0xFFFFFFFFul, 0) == 0, "no pages left, from the largest page: back to page 0");

    bool clampedPageExists = true;
    bool clampedPageHasItems = true;
    for (uint32_t total : EDGES_32)
    {
        for (uint16_t perPage : PAGE_SIZES)
        {
            uint32_t pages = pageCount(total, perPage);
            for (uint32_t page : EDGES_32)
            {
                uint32_t clamped = pageClamp(page, pages);
                if ((pages > 0) ? (clamped >= pages || (page < pages && clamped != page)) : (clamped != 0))
                {
                    printf("       page %lu of %lu is clamped to %lu\n", (unsigned long)page,
                           (unsigned long)pages, (unsigned long)clamped);
                    clampedPageExists = false;
                }

                // What the viewer does after a recount: clamp, then read
                if ((pageItemCount(clamped, perPage, total) == 0) != (total == 0))
                {
                    printf("       page %lu of %lu items at %u per page: clamped to %lu, which holds %lu\n",
                           (unsigned long)page, (unsigned long)total, perPage, (unsigned long)clamped,
                           (unsigned long)pageItemCount(clamped, perPage, total));
                    clampedPageHasItems = false;
                }
            }
        }
    }
    CHECK(clampedPageExists, "a clamped page exists and an existing page is left alone; page 0 when there are none");
    CHECK(clampedPageHasItems, "a clamped page has items to read unless there are none at all");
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

// The page a panel with `rows` rows shows while item `selected` of `count` is
// selected. The rows of the primary panel are part of the question because
// they must not be part of the answer.
static ListPage pageShown(uint8_t selected, uint8_t count, uint8_t primaryRows, uint8_t rows)
{
    (void)primaryRows;
    return listPageOf(selected, count, rows);
}

// Whether a page shows an item
static bool pageHolds(const ListPage &page, uint8_t index)
{
    return index >= page.firstIndex && (uint16_t)(index - page.firstIndex) < page.itemCount;
}

static bool pageIs(const ListPage &page, uint8_t firstIndex, uint8_t itemCount, bool hasMore)
{
    return page.firstIndex == firstIndex && page.itemCount == itemCount && page.hasMore == hasMore;
}

static void testListPage()
{
    printf("listPageOf\n");

    // 12 items on a panel with 6 rows
    CHECK(pageIs(pageShown(0, 12, 6, 6), 0, 6, true), "the first item is on a full first page, with more to come");
    CHECK(pageIs(pageShown(5, 12, 6, 6), 0, 6, true), "the last item of the first page");
    CHECK(pageIs(pageShown(6, 12, 6, 6), 6, 6, false), "the first item of the last page");
    CHECK(pageIs(pageShown(11, 12, 6, 6), 6, 6, false), "the last item is on the last page, with nothing after it");
    CHECK(pageIs(pageShown(12, 13, 6, 6), 12, 1, false), "a last page of one item has one row with an item");
    CHECK(pageIs(pageShown(2, 4, 6, 6), 0, 4, false), "a list shorter than a page fills four of its rows");
    CHECK(pageIs(pageShown(0, 1, 1, 1), 0, 1, false), "one item on a panel with one row");
    CHECK(pageIs(pageShown(1, 3, 1, 1), 1, 1, true), "one row per page shows the selected item alone");

    // A second panel with fewer rows has pages of its own. Given the page
    // number of the 6-row primary, a 5-row panel showed items 5 to 9 while
    // item 10 or 11 was selected.
    CHECK(pageHolds(pageShown(10, 12, 6, 5), 10), "5 rows beside a 6-row primary: selected item 10 is shown");
    CHECK(pageHolds(pageShown(11, 12, 6, 5), 11), "5 rows beside a 6-row primary: selected item 11 is shown");
    CHECK(pageIs(pageShown(11, 12, 6, 5), 10, 2, false), "and that page holds items 10 and 11, the last two");
    CHECK(pageIs(pageShown(6, 12, 6, 5), 5, 5, true), "item 6 is on the second of three 5-row pages");
    CHECK(pageHolds(pageShown(7, 12, 5, 6), 7), "6 rows beside a 5-row primary: selected item 7 is shown");

    bool selectedIsShown = true;
    static const uint8_t ROWS[] = {1, 2, 5, 6, 9, 20, 255};
    static const uint8_t COUNTS[] = {1, 2, 5, 6, 7, 12, 13, 100, 254, 255};
    for (uint8_t count : COUNTS)
    {
        for (uint8_t primaryRows : ROWS)
        {
            for (uint8_t rows : ROWS)
            {
                for (uint16_t selected = 0; selected < count; selected++)
                {
                    if (!pageHolds(pageShown((uint8_t)selected, count, primaryRows, rows), (uint8_t)selected))
                    {
                        if (selectedIsShown)
                        {
                            printf("       first miss: item %u of %u on %u rows beside a primary of %u rows\n",
                                   selected, count, rows, primaryRows);
                        }
                        selectedIsShown = false;
                    }
                }
            }
        }
    }
    CHECK(selectedIsShown, "every panel shows the selected item, whatever rows the primary has");

    // 255 items at 6 per page end on a page of 3. A uint8_t row index that
    // keeps counting past 254 comes back to 0 and showed items 0 and 1 in the
    // last two rows.
    CHECK(pageIs(pageShown(254, 255, 6, 6), 252, 3, false), "the last page of 255 items holds 3, not items 0 and 1 again");
    CHECK(pageIs(pageShown(252, 255, 6, 6), 252, 3, false), "from its first item as well");
    CHECK(pageIs(pageShown(250, 255, 9, 9), 243, 9, true), "the page before the last of 255 items at 9 per page is full");
    CHECK(pageIs(pageShown(254, 255, 9, 9), 252, 3, false), "the last page of 255 items at 9 per page holds 3");
    CHECK(pageIs(pageShown(254, 255, 255, 255), 0, 255, false), "255 items on one page of 255 rows");
    CHECK(pageIs(pageShown(254, 255, 20, 20), 240, 15, false), "the last page of 255 items at 20 per page holds 15");

    bool pagesPartition = true;
    bool moreOnlyBeforeLast = true;
    for (uint8_t count : COUNTS)
    {
        for (uint8_t rows : ROWS)
        {
            uint16_t shownTimes[255] = {0};
            uint8_t lastFirst = 0;
            for (uint16_t selected = 0; selected < count; selected++)
            {
                ListPage page = pageShown((uint8_t)selected, count, rows, rows);
                if ((uint16_t)page.firstIndex + page.itemCount > count || page.itemCount > rows || page.itemCount == 0)
                {
                    pagesPartition = false;
                    continue;
                }
                // Count each page once, when its first item is selected
                if (selected == page.firstIndex)
                {
                    for (uint8_t row = 0; row < page.itemCount; row++)
                    {
                        shownTimes[page.firstIndex + row]++;
                    }
                }
                lastFirst = page.firstIndex;
            }
            for (uint16_t index = 0; index < count; index++)
            {
                if (shownTimes[index] != 1)
                {
                    pagesPartition = false;
                }

                bool onLastPage = index >= lastFirst;
                if (pageShown((uint8_t)index, count, rows, rows).hasMore == onLastPage)
                {
                    moreOnlyBeforeLast = false;
                }
            }
        }
    }
    CHECK(pagesPartition, "the pages of a list show every item once and never a row past its end");
    CHECK(moreOnlyBeforeLast, "every page but the last announces a further one");

    CHECK(pageIs(pageShown(0, 0, 6, 6), 0, 0, false), "an empty list shows no item and announces no page");
    CHECK(pageIs(pageShown(7, 0, 6, 6), 0, 0, false), "nor does it for a stale index");
    CHECK(pageIs(pageShown(3, 12, 6, 0), 0, 0, false), "a panel with no rows shows no item instead of dividing by zero");

    // A selection left behind when the list shrank shows the last page
    CHECK(pageIs(pageShown(11, 8, 6, 6), 6, 2, false), "an index past the end shows the last page");
    CHECK(pageIs(pageShown(255, 8, 6, 6), 6, 2, false), "index 255 shows the last page");
    CHECK(pageIs(pageShown(255, 255, 6, 6), 252, 3, false), "index 255 of 255 items shows the last page");
}

static bool windowIs(const ListWindow &window, uint8_t firstIndex, uint8_t itemCount)
{
    return window.firstIndex == firstIndex && window.itemCount == itemCount;
}

static void testListWindow()
{
    printf("listWindowOf\n");

    // 6 buttons in a footer with room for 3
    CHECK(windowIs(listWindowOf(0, 0, 6, 3), 0, 3), "the first item, with the window at the start");
    CHECK(windowIs(listWindowOf(0, 2, 6, 3), 0, 3), "the last visible item does not move the window");
    CHECK(windowIs(listWindowOf(0, 3, 6, 3), 1, 3), "an item one past the window moves it by one");
    CHECK(windowIs(listWindowOf(1, 5, 6, 3), 3, 3), "the last item moves the window to the end");
    CHECK(windowIs(listWindowOf(3, 4, 6, 3), 3, 3), "an item inside the window does not move it");
    CHECK(windowIs(listWindowOf(3, 2, 6, 3), 2, 3), "an item one before the window moves it by one");
    CHECK(windowIs(listWindowOf(3, 0, 6, 3), 0, 3), "the first item moves the window to the start");
    CHECK(windowIs(listWindowOf(0, 1, 2, 3), 0, 2), "a list shorter than the row is shown whole");
    CHECK(windowIs(listWindowOf(0, 2, 3, 3), 0, 3), "a list that fits the row exactly");
    CHECK(windowIs(listWindowOf(0, 4, 6, 1), 4, 1), "a row of one cell shows the item itself");

    // The start ButtonScreen keeps is left behind when the buttons change.
    // count - start then went below zero, and min() made 255 cells of it.
    CHECK(windowIs(listWindowOf(3, 1, 2, 3), 0, 2), "6 buttons scrolled to the end, then 2: both are shown, not 255");
    CHECK(windowIs(listWindowOf(3, 3, 4, 3), 1, 3), "then 4 with the last selected: the last three");
    CHECK(windowIs(listWindowOf(3, 0, 0, 3), 0, 0), "then none: nothing is shown");
    CHECK(windowIs(listWindowOf(200, 1, 4, 3), 1, 3), "a start far past the end comes back to hold the item");
    CHECK(windowIs(listWindowOf(5, 9, 6, 3), 3, 3), "an index past the end stands for the last item");

    // A second panel has room for fewer buttons than the panel the start was
    // kept for, or for more
    CHECK(windowIs(listWindowOf(0, 2, 6, 1), 2, 1), "one cell beside a window of three: the selected button");
    CHECK(windowIs(listWindowOf(3, 5, 6, 1), 5, 1), "one cell, last button selected");
    CHECK(windowIs(listWindowOf(1, 3, 6, 2), 2, 2), "two cells beside a window of three");
    CHECK(windowIs(listWindowOf(3, 5, 6, 4), 2, 4), "four cells beside a window of three end with the last button");
    CHECK(windowIs(listWindowOf(3, 5, 6, 8), 0, 6), "a row with room for all starts at the first");

    CHECK(windowIs(listWindowOf(2, 4, 6, 0), 0, 0), "a row without a cell shows nothing");
    CHECK(windowIs(listWindowOf(0, 254, 255, 3), 252, 3), "the last of 255 items");
    CHECK(windowIs(listWindowOf(252, 0, 255, 3), 0, 3), "back to the first of 255 items");
    CHECK(windowIs(listWindowOf(255, 254, 255, 255), 0, 255), "255 items in 255 cells");
    CHECK(windowIs(listWindowOf(255, 255, 255, 1), 254, 1), "start and index 255 in a list of 255");

    bool insideTheList = true;
    bool holdsTheItem = true;
    bool settles = true;
    bool movesOnlyWhenNeeded = true;
    static const uint8_t STARTS[] = {0, 1, 2, 3, 5, 8, 12, 13, 200, 255};
    for (uint8_t count = 0; count <= 12; count++)
    {
        for (uint8_t visible = 0; visible <= 8; visible++)
        {
            uint8_t fits = (count < visible) ? count : visible;
            for (uint8_t start : STARTS)
            {
                for (uint8_t index = 0; index <= count + 1; index++)
                {
                    ListWindow window = listWindowOf(start, index, count, visible);
                    uint8_t item = (index < count) ? index : (uint8_t)(count - 1);

                    if (window.itemCount != fits || (uint16_t)window.firstIndex + window.itemCount > count)
                    {
                        insideTheList = false;
                        continue;
                    }
                    if (fits > 0 && (item < window.firstIndex || item - window.firstIndex >= fits))
                    {
                        holdsTheItem = false;
                    }

                    ListWindow again = listWindowOf(window.firstIndex, index, count, visible);
                    if (again.firstIndex != window.firstIndex || again.itemCount != window.itemCount)
                    {
                        settles = false;
                    }

                    // A start that already shows the item and a full row stays
                    bool startWasGood = fits > 0 && (uint16_t)start + fits <= count && item >= start && item - start < fits;
                    if (startWasGood && window.firstIndex != start)
                    {
                        movesOnlyWhenNeeded = false;
                    }
                }
            }
        }
    }
    CHECK(insideTheList, "the window shows as many items as fit and never one past the end");
    CHECK(holdsTheItem, "the window holds the item for every start, list and row");
    CHECK(settles, "asking again from the window that was given gives the same window");
    CHECK(movesOnlyWhenNeeded, "a window that already holds the item is not moved");
}

// The ends of a row of cells that the list goes on behind, which is where
// ButtonScreen draws a mark
static void testListWindowEdges()
{
    printf("listWindowOf: the list beyond the window\n");

    // 6 buttons in a footer with room for 3
    ListWindow window = listWindowOf(0, 0, 6, 3);
    CHECK(!window.hasBefore && window.hasAfter, "a window at the start has items after it and none before");
    window = listWindowOf(0, 3, 6, 3);
    CHECK(window.hasBefore && window.hasAfter, "moved by one, it has items on both sides");
    window = listWindowOf(1, 4, 6, 3);
    CHECK(window.firstIndex == 2 && window.hasBefore && window.hasAfter, "one before the end it still has one after it");
    window = listWindowOf(2, 5, 6, 3);
    CHECK(window.hasBefore && !window.hasAfter, "at the end it has items before it and none after");
    window = listWindowOf(3, 0, 6, 3);
    CHECK(!window.hasBefore && window.hasAfter, "back at the start the items before it are gone");

    // One button to a panel, as on 128 pixels
    window = listWindowOf(0, 0, 6, 1);
    CHECK(!window.hasBefore && window.hasAfter, "one cell on the first of six: more after it");
    window = listWindowOf(0, 2, 6, 1);
    CHECK(window.hasBefore && window.hasAfter, "one cell on the third: more on both sides");
    window = listWindowOf(2, 5, 6, 1);
    CHECK(window.hasBefore && !window.hasAfter, "one cell on the last: more before it");
    window = listWindowOf(0, 0, 1, 1);
    CHECK(!window.hasBefore && !window.hasAfter, "one cell and one button: nothing on either side");

    window = listWindowOf(0, 1, 3, 3);
    CHECK(!window.hasBefore && !window.hasAfter, "a list that fits the row exactly has nothing beyond it");
    window = listWindowOf(3, 1, 2, 3);
    CHECK(!window.hasBefore && !window.hasAfter, "nor has a shorter one, whatever start was left behind");
    window = listWindowOf(0, 0, 0, 3);
    CHECK(!window.hasBefore && !window.hasAfter, "nor an empty one");
    window = listWindowOf(2, 4, 6, 0);
    CHECK(!window.hasBefore && !window.hasAfter, "a row without a cell has no end to mark");
    window = listWindowOf(0, 254, 255, 3);
    CHECK(window.hasBefore && !window.hasAfter, "the last three of 255 items");
    window = listWindowOf(0, 100, 255, 3);
    CHECK(window.hasBefore && window.hasAfter, "three in the middle of 255");

    bool beforeIsTheStart = true;
    bool afterIsTheEnd = true;
    long both = 0;
    static const uint8_t STARTS[] = {0, 1, 2, 3, 5, 8, 12, 13, 200, 255};
    for (uint8_t count = 0; count <= 12; count++)
    {
        for (uint8_t visible = 0; visible <= 8; visible++)
        {
            for (uint8_t start : STARTS)
            {
                for (uint8_t index = 0; index <= count + 1; index++)
                {
                    window = listWindowOf(start, index, count, visible);
                    const bool shows = window.itemCount > 0;

                    beforeIsTheStart = beforeIsTheStart && window.hasBefore == (shows && window.firstIndex > 0);
                    afterIsTheEnd = afterIsTheEnd && window.hasAfter == (shows && (uint16_t)window.firstIndex + window.itemCount < count);
                    both += (window.hasBefore && window.hasAfter) ? 1 : 0;
                }
            }
        }
    }
    CHECK(beforeIsTheStart, "for every start, list and row there are items before the window exactly when it does not start with the first");
    CHECK(afterIsTheEnd, "and items after it exactly when it does not end with the last");
    CHECK(both > 0, "among them are windows with items on both sides");
}

// The position as snprintf() writes it
static std::string positionText(unsigned item, unsigned count)
{
    char text[16];
    snprintf(text, sizeof(text), "%u/%u", item, count);
    return std::string(text);
}

// formatListPosition() into a buffer whose bytes behind LIST_POSITION_SIZE are
// marked; `kept` says whether those are as they were and the length returned
// is that of the text
static std::string positionOf(uint8_t index, uint8_t count, uint8_t perPage, bool &kept)
{
    char buffer[LIST_POSITION_SIZE + 4];
    memset(buffer, '#', sizeof(buffer));

    const uint8_t length = formatListPosition(index, count, perPage, buffer);

    kept = true;
    for (size_t i = LIST_POSITION_SIZE; i < sizeof(buffer); i++)
    {
        kept = kept && buffer[i] == '#';
    }
    buffer[LIST_POSITION_SIZE] = '\0';
    kept = kept && length == strlen(buffer);
    return std::string(buffer);
}

// The position a header shows for a list that does not fit one page
static void testFormatListPosition()
{
    bool kept = false;

    printf("formatListPosition\n");

    CHECK(LIST_POSITION_SIZE == 8, "the longest position, 255/255, and its terminating zero are 8 bytes");
    CHECK(positionOf(0, 20, 5, kept) == "1/20" && kept, "the first of 20 items is 1/20");
    CHECK(positionOf(9, 20, 5, kept) == "10/20" && kept, "the item at index 9 is 10/20");
    CHECK(positionOf(19, 20, 5, kept) == "20/20" && kept, "the last is 20/20");
    CHECK(positionOf(5, 6, 5, kept) == "6/6" && kept, "six items on a page of five have a position");
    CHECK(positionOf(254, 255, 5, kept) == "255/255" && kept, "the last of 255 items is 255/255, the longest there is");
    CHECK(positionOf(99, 100, 5, kept) == "100/100" && positionOf(8, 100, 5, kept) == "9/100", "the digits are those of the numbers, without padding");

    // A list that one page shows whole has no position
    CHECK(positionOf(2, 5, 5, kept) == "" && kept, "five items on a page of five have none: an empty text and length 0");
    CHECK(positionOf(0, 1, 5, kept) == "" && positionOf(3, 4, 6, kept) == "", "nor has a shorter list");
    CHECK(positionOf(0, 0, 5, kept) == "" && positionOf(7, 0, 0, kept) == "" && kept, "nor an empty one, whatever the index and the page");
    CHECK(positionOf(0, 3, 0, kept) == "1/3", "a page that holds no item never shows a list whole");

    // An index the list does not have stands for its last item
    CHECK(positionOf(20, 20, 5, kept) == "20/20" && positionOf(255, 20, 5, kept) == "20/20" && kept, "an index at or past the end is the last item");
    CHECK(positionOf(255, 255, 5, kept) == "255/255", "index 255 of 255 items as well, not item 256 or 0");

    CHECK(formatListPosition(3, 20, 5, nullptr) == 0, "without a buffer nothing is written and the length is 0");

    bool everyPosition = true;
    bool noneWhenItFits = true;
    long shown = 0;
    for (unsigned count = 0; count <= 255; count++)
    {
        for (unsigned index = 0; index <= 255; index++)
        {
            for (unsigned perPage : {0u, 1u, 3u, 5u, 6u, 11u, 100u, 254u, 255u})
            {
                const std::string text = positionOf((uint8_t)index, (uint8_t)count, (uint8_t)perPage, kept);
                if (count > perPage)
                {
                    everyPosition = everyPosition && kept && text == positionText(index < count ? index + 1 : count, count);
                    shown++;
                }
                else
                {
                    noneWhenItFits = noneWhenItFits && kept && text.empty();
                }
            }
        }
    }
    CHECK(shown > 400000, "every index of every list of up to 255 items is tried on nine page sizes");
    CHECK(everyPosition, "a list longer than the page shows the item and the count as decimal numbers, in the 8 bytes and with their length returned");
    CHECK(noneWhenItFits, "a list the page holds whole shows nothing");
}

static bool splitIs(const HeaderSplit &split, uint16_t titleWidth, uint16_t positionWidth)
{
    return split.titleWidth == titleWidth && split.positionWidth == positionWidth;
}

// The header line of ContentScreen: the panel less 2 pixels at either end,
// the title in characters of 6 pixels on a small panel and of 18 on another,
// the position in characters of 6 and of 12. The split is asked with the
// length of the list and not with the item, so it is the same wherever the
// selection stands.
static void testHeaderSplit()
{
    printf("headerSplit\n");

    // Without a position the title has the line, as it always had
    CHECK(splitIs(headerSplit(124, 9, 6, 5, 5, 6), 124, 0), "128 pixels, a menu that fits its page: the whole line is the title's");
    CHECK(splitIs(headerSplit(316, 9, 18, 6, 6, 12), 316, 0), "320 pixels, the same");
    CHECK(splitIs(headerSplit(316, 40, 18, 0, 6, 12), 316, 0), "an empty list, and a title that is too long: the whole line");

    // 128 pixels: 20 items take room for "20/20", 30 pixels, at the right end
    CHECK(splitIs(headerSplit(124, 4, 6, 20, 5, 6), 124, 30), "a title of 4 characters stays centered in the line, clear of the room");
    CHECK(splitIs(headerSplit(124, 8, 6, 20, 5, 6), 124, 30), "one of 8 characters ends at pixel 86, 8 clear of the room: it stays");
    CHECK(splitIs(headerSplit(124, 9, 6, 20, 5, 6), 88, 30), "one of 9 would end at 89, less than a character clear: it is centered in the 88 pixels left of the room and its gap");
    CHECK(splitIs(headerSplit(124, 30, 6, 20, 5, 6), 88, 30), "a title longer than the line is cut to those 88 pixels");
    CHECK(splitIs(headerSplit(124, 9, 6, 9, 5, 6), 124, 18), "9 items need 18 pixels for \"9/9\", and the title of 9 characters stays where it was");
    CHECK(splitIs(headerSplit(124, 9, 6, 255, 5, 6), 76, 42), "255 items need 42 for \"255/255\"");

    // 320 pixels: the title in characters of 18 pixels, the position of 12
    CHECK(splitIs(headerSplit(316, 9, 18, 20, 6, 12), 316, 60), "a title of 9 characters ends at 239 and stays in the line");
    CHECK(splitIs(headerSplit(316, 10, 18, 20, 6, 12), 244, 60), "one of 10 would end at 248, 8 before the room: it moves into the 244 pixels left");
    CHECK(splitIs(headerSplit(316, 17, 18, 100, 6, 12), 220, 84), "a title that fills the line shares it with \"100/100\"");

    // Lines too short for both
    CHECK(splitIs(headerSplit(30, 4, 6, 20, 5, 6), 0, 30), "a line the room fills leaves the title nothing");
    CHECK(splitIs(headerSplit(33, 4, 6, 20, 5, 6), 0, 30), "nor does one that is shorter than the room and its gap");
    CHECK(splitIs(headerSplit(29, 4, 6, 20, 5, 6), 29, 0), "a line shorter than the room shows the title alone");
    CHECK(splitIs(headerSplit(0, 4, 6, 20, 5, 6), 0, 0), "a line of no width has neither");
    CHECK(splitIs(headerSplit(124, 9, 0, 20, 5, 6), 124, 30), "a title without a character width has no width and keeps the line");
    CHECK(splitIs(headerSplit(124, 65535, 6, 20, 5, 6), 88, 30) && splitIs(headerSplit(316, 3641, 18, 20, 6, 12), 244, 60), "a title whose width is past 16 bits is too long, not as short as the low bits say");
    CHECK(splitIs(headerSplit(124, 255, 255, 20, 5, 6), 88, 30) && splitIs(headerSplit(124, 256, 1, 20, 5, 6), 88, 30), "nor is one of 255 characters of 255 pixels, or one of 256 characters");
    CHECK(splitIs(headerSplit(124, 9, 6, 20, 5, 0), 124, 0), "a position without a character width takes no room");

    bool roomIsTheLongest = true;
    bool neverOverlaps = true;
    bool keepsItsPlace = true;
    bool movesOnlyWhenNeeded = true;
    static const uint8_t COUNTS[] = {0, 1, 5, 6, 9, 10, 20, 99, 100, 255};
    for (uint16_t width = 0; width <= 480; width++)
    {
        for (uint8_t count : COUNTS)
        {
            for (uint16_t titleLength = 0; titleLength <= 30; titleLength++)
            {
                for (int large = 0; large < 2; large++)
                {
                    const uint8_t titleCharWidth = large ? 18 : 6;
                    const uint8_t positionCharWidth = large ? 12 : 6;
                    const uint8_t perPage = 5;
                    const HeaderSplit split = headerSplit(width, titleLength, titleCharWidth, count, perPage, positionCharWidth);
                    const uint16_t digits = count >= 100 ? 3 : (count >= 10 ? 2 : 1);
                    const uint16_t room = (uint16_t)((2 * digits + 1) * positionCharWidth);
                    const bool shown = count > perPage && room <= width;

                    const uint16_t positionX = (uint16_t)(width - split.positionWidth); // Where the room starts

                    roomIsTheLongest = roomIsTheLongest && split.positionWidth == (shown ? room : 0);
                    neverOverlaps = neverOverlaps && split.titleWidth <= width;

                    // Where the title is drawn: centered in its part, cut to it
                    const uint16_t titleWidth = (uint16_t)(titleLength * titleCharWidth);
                    const uint16_t drawn = (titleWidth <= split.titleWidth) ? titleWidth : (uint16_t)(split.titleWidth - split.titleWidth % titleCharWidth);
                    const uint16_t titleEnd = (uint16_t)((split.titleWidth - drawn) / 2 + drawn);
                    if (shown && drawn > 0)
                    {
                        neverOverlaps = neverOverlaps && (uint32_t)titleEnd + positionCharWidth <= positionX;
                    }

                    // The whole line is kept when the title, centered in it, is clear of the room
                    const bool clear = !shown || (titleWidth <= width && (uint32_t)(width - titleWidth) / 2 + titleWidth + positionCharWidth <= positionX);
                    keepsItsPlace = keepsItsPlace && (!clear || split.titleWidth == width);
                    movesOnlyWhenNeeded = movesOnlyWhenNeeded && (clear || split.titleWidth == (positionX > positionCharWidth ? positionX - positionCharWidth : 0));
                }
            }
        }
    }
    CHECK(roomIsTheLongest, "on every line up to 480 pixels the room is that of \"N/N\" at the right end, and there is none for a list that fits or a line too short for it");
    CHECK(neverOverlaps, "the title as it is drawn ends a character or more before the room");
    CHECK(keepsItsPlace, "a title that is clear of the room when centered in the line is centered in the line");
    CHECK(movesOnlyWhenNeeded, "any other is centered in, and cut to, what is left of the room and its gap");
}

// What a header draws again when its screen refreshes its content
static void testHeaderRefresh()
{
    printf("headerRefreshOf\n");

    // 20 items, 5 to a page
    CHECK(headerRefreshOf(3, 20, 4, 20, 5, false) == HEADER_REFRESH_POSITION, "the selection moved: the position is drawn again");
    CHECK(headerRefreshOf(19, 20, 0, 20, 5, false) == HEADER_REFRESH_POSITION, "also from the last item round to the first");
    CHECK(headerRefreshOf(9, 20, 9, 20, 5, false) == HEADER_REFRESH_NONE, "it did not move, 10/20 is 10/20: nothing is drawn");
    CHECK(headerRefreshOf(3, 20, 3, 12, 5, false) == HEADER_REFRESH_ALL, "the list has another length: the whole header");
    CHECK(headerRefreshOf(3, 20, 0, 12, 5, false) == HEADER_REFRESH_ALL, "another length and another item: the whole header, once");

    // A position that comes or goes
    CHECK(headerRefreshOf(0, 4, 0, 20, 5, false) == HEADER_REFRESH_ALL, "a list that fitted the page and no longer does: the whole header, which gains a position");
    CHECK(headerRefreshOf(7, 20, 0, 4, 5, false) == HEADER_REFRESH_ALL, "one that fits now: the whole header, which loses it");
    CHECK(headerRefreshOf(7, 20, 0, 0, 5, false) == HEADER_REFRESH_ALL, "a list that is gone: the whole header");
    CHECK(headerRefreshOf(0, 0, 0, 20, 5, false) == HEADER_REFRESH_ALL, "the first list of a screen that had none");

    // A display whose page holds the list shows no position and is left alone
    CHECK(headerRefreshOf(3, 6, 4, 6, 6, false) == HEADER_REFRESH_NONE, "6 items on a page of 6: a move draws nothing");
    CHECK(headerRefreshOf(3, 6, 4, 6, 5, false) == HEADER_REFRESH_POSITION, "the same move on a display whose page holds 5: the position");
    CHECK(headerRefreshOf(3, 6, 0, 4, 6, false) == HEADER_REFRESH_NONE && headerRefreshOf(3, 4, 0, 6, 6, false) == HEADER_REFRESH_NONE, "a list that fits before and after: nothing");
    CHECK(headerRefreshOf(0, 0, 0, 0, 0, false) == HEADER_REFRESH_NONE && headerRefreshOf(0, 0, 0, 0, 5, false) == HEADER_REFRESH_NONE, "a screen without a list: nothing");
    CHECK(headerRefreshOf(4, 0, 0, 0, 5, false) == HEADER_REFRESH_NONE, "an index alone, without a list, is no position");

    // A header whose text is another one, as when a browser enters a folder,
    // is drawn whole, so that text and position are laid out together
    CHECK(headerRefreshOf(0, 9, 0, 9, 5, true) == HEADER_REFRESH_ALL, "another text over a list of the same length, the same item selected: the whole header");
    CHECK(headerRefreshOf(3, 9, 0, 9, 5, true) == HEADER_REFRESH_ALL, "another text and another item of as many: the whole header, not the position alone");
    CHECK(headerRefreshOf(3, 20, 0, 12, 5, true) == HEADER_REFRESH_ALL, "another text and another length: the whole header, once");
    CHECK(headerRefreshOf(0, 2, 0, 2, 5, true) == HEADER_REFRESH_ALL, "another text over a list that fits its page before and after: the whole header, which has no position");
    CHECK(headerRefreshOf(0, 0, 0, 0, 5, true) == HEADER_REFRESH_ALL && headerRefreshOf(0, 0, 0, 0, 0, true) == HEADER_REFRESH_ALL, "another text on a screen without a list: the whole header");

    // Against what the header shows: the text, and the room kept for it
    bool onlyWhenItShowsAnother = true;
    bool wholeWhenTheRoomChanges = true;
    static const uint8_t VALUES[] = {0, 1, 4, 5, 6, 9, 10, 20, 99, 100, 255};
    for (uint8_t shownIndex : VALUES)
    {
        for (uint8_t shownCount : VALUES)
        {
            for (uint8_t index : VALUES)
            {
                for (uint8_t count : VALUES)
                {
                    for (uint8_t perPage : {(uint8_t)0, (uint8_t)1, (uint8_t)5, (uint8_t)6, (uint8_t)255})
                    {
                        // Indices a list does not have are not asked about
                        if ((shownCount > 0 && shownIndex >= shownCount) || (count > 0 && index >= count))
                        {
                            continue;
                        }

                        char before[LIST_POSITION_SIZE];
                        char after[LIST_POSITION_SIZE];
                        formatListPosition(shownIndex, shownCount, perPage, before);
                        formatListPosition(index, count, perPage, after);
                        const bool sameText = strcmp(before, after) == 0;
                        const bool sameRoom = headerSplit(480, 0, 6, shownCount, perPage, 6).positionWidth == headerSplit(480, 0, 6, count, perPage, 6).positionWidth;
                        const HeaderRefresh refresh = headerRefreshOf(shownIndex, shownCount, index, count, perPage, false);

                        onlyWhenItShowsAnother = onlyWhenItShowsAnother && (refresh == HEADER_REFRESH_NONE) == sameText;
                        wholeWhenTheRoomChanges = wholeWhenTheRoomChanges && (sameRoom || refresh == HEADER_REFRESH_ALL);
                    }
                }
            }
        }
    }
    CHECK(onlyWhenItShowsAnother, "something is drawn exactly when the position to show is another text than the one shown");
    CHECK(wholeWhenTheRoomChanges, "and the whole header whenever the room for it is another");

    bool alwaysWhole = true;
    for (uint8_t shownIndex : VALUES)
    {
        for (uint8_t shownCount : VALUES)
        {
            for (uint8_t index : VALUES)
            {
                for (uint8_t count : VALUES)
                {
                    for (uint8_t perPage : {(uint8_t)0, (uint8_t)1, (uint8_t)5, (uint8_t)6, (uint8_t)255})
                    {
                        alwaysWhole = alwaysWhole && headerRefreshOf(shownIndex, shownCount, index, count, perPage, true) == HEADER_REFRESH_ALL;
                    }
                }
            }
        }
    }
    CHECK(alwaysWhole, "with another text the whole header is drawn, whatever the list was and is");
}

// The character cell the hex view is drawn in
static const uint8_t HEX_CELL_WIDTH = 6;
static const uint8_t HEX_CELL_HEIGHT = 8;

// The content area ContentScreen leaves on a panel: the panel less its header,
// footer, progress bar and the padding between them, worked out from the
// chrome as the screen does
struct HexArea
{
    const char *panel;
    uint16_t width;
    uint16_t height;

    HexArea(const char *name, uint16_t panelWidth, uint16_t panelHeight)
        : panel(name), width(contentWidthOf(panelWidth)), height(contentHeightOf(panelWidth, panelHeight)) {}
};

static const HexArea HEX_AREAS[] = {
    {"128x64", 128, 64},
    {"128x160", 128, 160},
    {"160x128", 160, 128},
    {"240x240", 240, 240},
    {"240x320", 240, 320},
    {"320x170", 320, 170},
    {"320x240", 320, 240},
    {"320x480", 320, 480},
    {"480x320", 480, 320},
};

// Characters in a row as the viewer draws it: the address, ": ", "hh " for
// each byte and, with the character column, a space and a character per byte
static uint16_t hexRowColumns(const HexViewLayout &layout)
{
    uint16_t columns = (uint16_t)(layout.addressDigits + 2u + 3u * layout.bytesPerRow);
    return layout.showAscii ? (uint16_t)(columns + 1u + layout.bytesPerRow) : columns;
}

// Pixels from the left edge of the area to the end of a row
static uint32_t hexRowWidth(const HexViewLayout &layout)
{
    return layout.margin + (uint32_t)hexRowColumns(layout) * HEX_CELL_WIDTH;
}

// Rows of a page that a panel shows whole, when the first starts at the margin
// and each takes one cell height. A row that hangs over the bottom edge is not
// shown.
static uint16_t hexRowsShown(const HexViewLayout &layout, uint16_t height)
{
    uint16_t rows = 0;
    while (rows < layout.rowsPerPage && layout.margin + (uint32_t)(rows + 1u) * HEX_CELL_HEIGHT <= height)
    {
        rows++;
    }
    return rows;
}

// Whether both hex digits of byte `index` of a row lie inside the area
static bool hexByteShown(const HexViewLayout &layout, uint16_t width, uint8_t index)
{
    return layout.margin + (uint32_t)(layout.addressDigits + 2u + 3u * index + 2u) * HEX_CELL_WIDTH <= width;
}

// Page through a file as the viewer does, a page being rowsPerPage rows of
// bytesPerRow bytes, and count how often each byte is on the panel. Returns
// how many bytes are not shown exactly once; `pages` receives the page count.
static uint32_t hexBytesNotShownOnce(const HexViewLayout &layout, const HexArea &area, uint32_t fileSize, uint32_t &pages)
{
    std::vector<uint8_t> shown(fileSize, 0);
    uint16_t pageBytes = (uint16_t)(layout.rowsPerPage * layout.bytesPerRow);
    uint16_t rows = hexRowsShown(layout, area.height);

    pages = pageCount(fileSize, pageBytes);
    for (uint32_t page = 0; page < pages; page++)
    {
        uint32_t first = pageFirstIndex(page, pageBytes);
        for (uint16_t row = 0; row < rows; row++)
        {
            for (uint8_t index = 0; index < layout.bytesPerRow; index++)
            {
                uint32_t offset = first + (uint32_t)row * layout.bytesPerRow + index;
                if (offset < fileSize && hexByteShown(layout, area.width, index))
                {
                    shown[offset]++;
                }
            }
        }
    }

    uint32_t wrong = 0;
    for (uint32_t offset = 0; offset < fileSize; offset++)
    {
        if (shown[offset] != 1)
        {
            wrong++;
        }
    }
    return wrong;
}

// A CHECK message that names the panel. One buffer: CHECK prints it at once.
static const char *onPanel(const char *panel, const char *what)
{
    static char message[96];
    snprintf(message, sizeof(message), "%s: %s", panel, what);
    return message;
}

// A layout with these values; from HEX_STATUS_ROWS rows up the last row of
// the area is the status line, and a page has the rows before it
static bool sameLayout(const HexViewLayout &layout, uint8_t addressDigits, uint8_t bytesPerRow, uint8_t rowsPerPage,
                       uint8_t margin, bool showAscii)
{
    return layout.addressDigits == addressDigits && layout.bytesPerRow == bytesPerRow &&
           layout.rowsPerPage == rowsPerPage && layout.margin == margin && layout.showAscii == showAscii &&
           layout.statusRow == (rowsPerPage >= HEX_STATUS_ROWS - 1);
}

static void testHexViewLayout()
{
    printf("hexViewLayout\n");

    const uint32_t ROM_SIZE = 12288; // A Level II ROM image

    // What a page turn advances by has to be what a page shows. The viewer
    // counted contentHeight / 8 rows for the first and drew from y = 5 until
    // contentHeight - 8 for the second: one row fewer, on every panel.
    for (const HexArea &area : HEX_AREAS)
    {
        HexViewLayout layout = hexViewLayout(area.width, area.height, HEX_CELL_WIDTH, HEX_CELL_HEIGHT, ROM_SIZE);
        uint16_t pageBytes = (uint16_t)(layout.rowsPerPage * layout.bytesPerRow);

        printf("       %s: %u-digit address, %u bytes x %u rows%s, margin %u; a row is %lu of %u pixels\n", area.panel,
               layout.addressDigits, layout.bytesPerRow, layout.rowsPerPage, layout.showAscii ? " and characters" : "",
               layout.margin, (unsigned long)hexRowWidth(layout), area.width);

        CHECK(hexRowsShown(layout, area.height) == layout.rowsPerPage,
              onPanel(area.panel, "every row a page turn advances by is drawn"));
        CHECK(layout.margin + (uint32_t)(layout.rowsPerPage + (layout.statusRow ? 2u : 1u)) * HEX_CELL_HEIGHT > area.height,
              onPanel(area.panel, "no room is left for another row beside the status line"));
        CHECK(layout.statusRow == (strcmp(area.panel, "128x64") != 0),
              onPanel(area.panel, "a status line on every panel but 128x64, which keeps its six rows for bytes"));
        CHECK(hexRowWidth(layout) <= area.width, onPanel(area.panel, "a row ends inside the area"));

        // Sizes around one page, where a row too many or too few shows
        const uint32_t sizes[] = {0, 1, (uint32_t)(pageBytes - 1u), pageBytes, (uint32_t)(pageBytes + 1u),
                                  (uint32_t)(2u * pageBytes), (uint32_t)(5u * pageBytes + layout.bytesPerRow + 1u),
                                  168, ROM_SIZE};
        const uint32_t pagesExpected[] = {0, 1, 1, 1, 2, 2, 6, pageCount(168, pageBytes), pageCount(ROM_SIZE, pageBytes)};
        bool everyByteOnce = true;
        bool pagesAsExpected = true;
        for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
        {
            uint32_t pages = 0;
            uint32_t wrong = hexBytesNotShownOnce(layout, area, sizes[i], pages);
            if (wrong != 0)
            {
                printf("       %s: %lu of %lu bytes are not shown exactly once\n", area.panel, (unsigned long)wrong,
                       (unsigned long)sizes[i]);
                everyByteOnce = false;
            }
            if (pages != pagesExpected[i])
            {
                printf("       %s: %lu bytes take %lu pages, not %lu\n", area.panel, (unsigned long)sizes[i],
                       (unsigned long)pages, (unsigned long)pagesExpected[i]);
                pagesAsExpected = false;
            }
        }
        CHECK(everyByteOnce, onPanel(area.panel, "every byte of a file is shown on exactly one page"));
        CHECK(pagesAsExpected, onPanel(area.panel, "a file takes the pages its size needs"));
    }

    // The layout each panel gets for a file of up to 64 KB. From 320 pixels
    // up it is the full-size row: 8-digit address, bytes in eights, characters.
    const HexArea &oled = HEX_AREAS[0];
    const HexArea &tft160 = HEX_AREAS[2];
    const HexArea &tft240 = HEX_AREAS[3];
    const HexArea &tft320 = HEX_AREAS[6];
    const HexArea &tft480 = HEX_AREAS[8];
    CHECK(sameLayout(hexViewLayout(HEX_AREAS[0].width, HEX_AREAS[0].height, 6, 8, ROM_SIZE), 4, 4, 6, 2, false),
          "128x64: 4-digit address, 4 bytes, 6 rows, no characters");
    CHECK(sameLayout(hexViewLayout(HEX_AREAS[1].width, HEX_AREAS[1].height, 6, 8, ROM_SIZE), 4, 4, 17, 2, false),
          "128x160: 4-digit address, 4 bytes, 17 rows and the status line, no characters");
    CHECK(sameLayout(hexViewLayout(HEX_AREAS[2].width, HEX_AREAS[2].height, 6, 8, ROM_SIZE), 4, 4, 13, 2, true),
          "160x128: 4-digit address, 4 bytes, 13 rows and the status line, characters");
    CHECK(sameLayout(hexViewLayout(HEX_AREAS[3].width, HEX_AREAS[3].height, 6, 8, ROM_SIZE), 4, 8, 20, 2, true),
          "240x240: 4-digit address, 8 bytes, 20 rows and the status line, characters");
    CHECK(sameLayout(hexViewLayout(HEX_AREAS[4].width, HEX_AREAS[4].height, 6, 8, ROM_SIZE), 4, 8, 30, 2, true),
          "240x320: 4-digit address, 8 bytes, 30 rows and the status line, characters");
    CHECK(sameLayout(hexViewLayout(HEX_AREAS[5].width, HEX_AREAS[5].height, 6, 8, ROM_SIZE), 8, 8, 12, 5, true),
          "320x170: 8-digit address, 8 bytes, 12 rows and the status line, characters");
    CHECK(sameLayout(hexViewLayout(HEX_AREAS[6].width, HEX_AREAS[6].height, 6, 8, ROM_SIZE), 8, 8, 19, 5, true),
          "320x240: 8-digit address, 8 bytes, 19 rows and the status line, characters");
    CHECK(sameLayout(hexViewLayout(HEX_AREAS[7].width, HEX_AREAS[7].height, 6, 8, ROM_SIZE), 8, 8, 49, 5, true),
          "320x480: 8-digit address, 8 bytes, 49 rows and the status line, characters");
    CHECK(sameLayout(hexViewLayout(HEX_AREAS[8].width, HEX_AREAS[8].height, 6, 8, ROM_SIZE), 8, 16, 29, 5, true),
          "480x320: 8-digit address, 16 bytes, 29 rows and the status line, characters");

    // Where the full-size row does not fit, the address is as wide as the
    // file needs: its last byte is at fileSize - 1.
    CHECK(hexViewLayout(oled.width, oled.height, 6, 8, 0).addressDigits == 4, "an empty file gets 4 address digits");
    CHECK(hexViewLayout(oled.width, oled.height, 6, 8, 0x10000ul).addressDigits == 4, "64 KB still fit 4 digits");
    CHECK(hexViewLayout(oled.width, oled.height, 6, 8, 0x10001ul).addressDigits == 6, "one byte more needs 6");
    CHECK(hexViewLayout(oled.width, oled.height, 6, 8, 0x1000000ul).addressDigits == 6, "16 MB still fit 6 digits");
    CHECK(hexViewLayout(oled.width, oled.height, 6, 8, 0x1000001ul).addressDigits == 8, "one byte more needs 8");
    CHECK(hexViewLayout(oled.width, oled.height, 6, 8, 0xFFFFFFFFul).addressDigits == 8, "the largest file needs 8");
    CHECK(hexViewLayout(tft320.width, tft320.height, 6, 8, 16).addressDigits == 8,
          "the full-size row keeps 8 digits for a small file");

    // A longer address takes its columns from the characters first, then from the bytes
    CHECK(sameLayout(hexViewLayout(tft240.width, tft240.height, 6, 8, 0x10001ul), 6, 8, 20, 2, false),
          "240 pixels, over 64 KB: 6-digit address, 8 bytes, no characters");
    CHECK(sameLayout(hexViewLayout(tft240.width, tft240.height, 6, 8, 0x1000001ul), 8, 8, 20, 2, false),
          "240 pixels, over 16 MB: 8-digit address, 8 bytes, no characters");
    CHECK(sameLayout(hexViewLayout(tft160.width, tft160.height, 6, 8, 0x10001ul), 6, 4, 13, 2, true),
          "160 pixels, over 64 KB: 6-digit address, 4 bytes, characters");
    CHECK(sameLayout(hexViewLayout(oled.width, oled.height, 6, 8, 0x10001ul), 6, 4, 6, 2, false),
          "128 pixels, over 64 KB: 6-digit address, 4 bytes, no characters");
    CHECK(sameLayout(hexViewLayout(oled.width, oled.height, 6, 8, 0x1000001ul), 8, 2, 6, 2, true),
          "128 pixels, over 16 MB: 8-digit address, 2 bytes, characters");
    CHECK(sameLayout(hexViewLayout(tft480.width, tft480.height, 6, 8, 0xFFFFFFFFul), 8, 16, 29, 5, true),
          "480 pixels: the same row for the largest file");

    // The cells of text sizes 2 and 3, which BinaryFileViewer::setTextSize() sets
    CHECK(sameLayout(hexViewLayout(tft480.width, tft480.height, 12, 16, ROM_SIZE), 4, 8, 14, 2, true),
          "480x320 at size 2: 4-digit address, 8 bytes, 14 rows and the status line, characters");
    CHECK(sameLayout(hexViewLayout(tft480.width, tft480.height, 18, 24, ROM_SIZE), 4, 4, 9, 2, true),
          "480x320 at size 3: 4-digit address, 4 bytes, 9 rows and the status line, characters");

    // Every area up to 700 x 300 pixels, for a file on each side of the
    // address widths
    const uint32_t fileSizes[] = {0, 1, 0x10000ul, 0x10001ul, 0x1000000ul, 0x1000001ul, 0xFFFFFFFFul};
    bool rowsFit = true;
    bool statusWhereItFits = true;
    bool rowFits = true;
    bool addressFits = true;
    bool bytesAligned = true;
    bool fullSizeWhereItFits = true;
    bool nothingWasted = true;
    for (uint16_t width = 0; width <= 700; width++)
    {
        for (uint16_t height = 0; height <= 300; height++)
        {
            for (uint32_t fileSize : fileSizes)
            {
                HexViewLayout layout = hexViewLayout(width, height, HEX_CELL_WIDTH, HEX_CELL_HEIGHT, fileSize);
                uint8_t bytes = layout.bytesPerRow;

                // Whole rows only, and as many as fit, the status line among
                // them; one row on an area too low for any
                uint32_t bottom = layout.margin + (uint32_t)(layout.rowsPerPage + (layout.statusRow ? 1u : 0u)) * HEX_CELL_HEIGHT;
                bool roomForOne = (uint32_t)layout.margin + HEX_CELL_HEIGHT <= height;
                if (roomForOne ? (bottom > height || bottom + HEX_CELL_HEIGHT <= height) : (layout.rowsPerPage != 1))
                {
                    rowsFit = false;
                }

                // The status line takes a row only where HEX_STATUS_ROWS fit
                if (layout.statusRow != (layout.margin + (uint32_t)HEX_STATUS_ROWS * HEX_CELL_HEIGHT <= height))
                {
                    statusWhereItFits = false;
                }

                // One byte with its address is the narrowest row there is
                bool roomForOneByte = layout.margin + (uint32_t)(layout.addressDigits + 5u) * HEX_CELL_WIDTH <= width;
                if (roomForOneByte ? (hexRowWidth(layout) > width) : (bytes != 1 || layout.showAscii))
                {
                    rowFits = false;
                }

                if (layout.addressDigits < 8 && fileSize > 0 && ((fileSize - 1) >> (4 * layout.addressDigits)) != 0)
                {
                    addressFits = false;
                }

                if (bytes != 1 && bytes != 2 && bytes != 4 && bytes != 8 && bytes != 16)
                {
                    bytesAligned = false;
                }

                // The full-size row needs 43 characters for 8 bytes after a
                // margin of 5 pixels. Where that fits, the row has an 8-digit
                // address, the characters and 8 bytes, or 16 where those fit:
                // the most that a row holds.
                if (width >= 5u + 43u * HEX_CELL_WIDTH)
                {
                    uint16_t eights = (uint16_t)((((width - 5u) / HEX_CELL_WIDTH - 11u) / 4u) / 8u);
                    uint8_t expected = (eights >= 2) ? HEX_ROW_BYTES : 8;
                    if (layout.addressDigits != 8 || !layout.showAscii || layout.margin != 5 || bytes != expected)
                    {
                        fullSizeWhereItFits = false;
                    }
                }
                else
                {
                    // Narrower: twice the bytes would not fit, even without
                    // the characters, and the characters are left out only
                    // where they do not fit beside the bytes
                    HexViewLayout wider = layout;
                    wider.bytesPerRow = (uint8_t)(bytes * 2u);
                    wider.showAscii = false;
                    HexViewLayout withAscii = layout;
                    withAscii.showAscii = true;
                    if ((bytes < 8 && hexRowWidth(wider) <= width) || bytes > 8 ||
                        (!layout.showAscii && hexRowWidth(withAscii) <= width))
                    {
                        nothingWasted = false;
                    }
                }
            }
        }
    }
    CHECK(rowsFit, "every area: the rows of a page and the status line fit, and no further row would");
    CHECK(statusWhereItFits, "every area: the last row is the status line where 8 rows fit, and a row of bytes where fewer do");
    CHECK(rowFits, "every area: a row ends inside it, down to one byte per row");
    CHECK(addressFits, "every area: the address column holds the last address of the file");
    CHECK(bytesAligned, "every area: 1, 2, 4, 8 or 16 bytes per row");
    CHECK(fullSizeWhereItFits, "every area of 263 pixels or wider: 8-digit address, characters, 8 bytes or 16 where they fit");
    CHECK(nothingWasted, "every narrower area: as many bytes as fit, and the characters where they fit too");

    // Nothing to lay out still gives a page of one byte, so paging terminates
    HexViewLayout none = hexViewLayout(0, 0, HEX_CELL_WIDTH, HEX_CELL_HEIGHT, 100);
    CHECK(none.rowsPerPage == 1 && none.bytesPerRow == 1, "an area of no size: one row of one byte");
    HexViewLayout noCell = hexViewLayout(318, 170, 0, 0, 100);
    CHECK(noCell.rowsPerPage >= 1 && noCell.bytesPerRow >= 1, "a character cell of no size does not divide by zero");
    HexViewLayout tall = hexViewLayout(318, 65535, HEX_CELL_WIDTH, 1, 100);
    CHECK(tall.rowsPerPage == 255, "rows stop at 255, so a page of 32-byte rows fits 16 bits");
}

// A step with only the buttons varying, for a page that has waited `elapsedMs`
// of a 5-second timeout
static PageWaitStep stepOf(bool usesTimeout, bool usesButtons, bool paused, uint32_t elapsedMs, bool left, bool right, bool other)
{
    return pageWaitStep(usesTimeout, usesButtons, paused, elapsedMs, 5000, left, right, other);
}

static void testPageWaitStep()
{
    printf("pageWaitStep\n");

    // A mode that waits for a timeout only (PAGING_WAIT_TIMEOUT)
    CHECK(stepOf(true, false, false, 0, false, false, false) == PAGE_WAIT_KEEP, "timeout mode: a page that has just filled waits");
    CHECK(stepOf(true, false, false, 4999, false, false, false) == PAGE_WAIT_KEEP, "timeout mode: it still waits one millisecond before the timeout");
    CHECK(stepOf(true, false, false, 5000, false, false, false) == PAGE_WAIT_TURN, "timeout mode: it is turned when the timeout is reached");
    CHECK(stepOf(true, false, false, 0xFFFFFFFFul, false, false, false) == PAGE_WAIT_TURN, "timeout mode: and after any longer wait");
    CHECK(stepOf(true, false, false, 100, true, false, false) == PAGE_WAIT_PAUSE, "timeout mode: LEFT holds the timeout");
    CHECK(stepOf(true, false, false, 100, false, true, false) == PAGE_WAIT_TURN, "timeout mode: RIGHT turns the page at once");
    CHECK(stepOf(true, false, false, 100, false, false, true) == PAGE_WAIT_KEEP, "timeout mode: no other button is a paging button");
    CHECK(stepOf(true, false, true, 60000, false, false, false) == PAGE_WAIT_KEEP, "timeout mode: a held timeout never turns the page");
    CHECK(stepOf(true, false, true, 60000, true, false, false) == PAGE_WAIT_KEEP, "timeout mode: LEFT on a held timeout changes nothing");
    CHECK(stepOf(true, false, true, 60000, false, false, true) == PAGE_WAIT_KEEP, "timeout mode: nor does another button");
    CHECK(stepOf(true, false, true, 60000, false, true, false) == PAGE_WAIT_TURN, "timeout mode: RIGHT turns a held page");
    CHECK(stepOf(true, false, false, 5000, true, false, false) == PAGE_WAIT_PAUSE, "timeout mode: LEFT pressed as the timeout runs out still holds it");

    // A mode that waits for a button only (PAGING_WAIT_BUTTON)
    CHECK(stepOf(false, true, false, 0, false, false, false) == PAGE_WAIT_KEEP, "button mode: a page waits");
    CHECK(stepOf(false, true, false, 0xFFFFFFFFul, false, false, false) == PAGE_WAIT_KEEP, "button mode: however long, no timeout turns it");
    CHECK(stepOf(false, true, false, 0, true, false, false) == PAGE_WAIT_TURN, "button mode: LEFT turns the page, there being no timeout to hold");
    CHECK(stepOf(false, true, false, 0, false, true, false) == PAGE_WAIT_TURN, "button mode: RIGHT turns the page");
    CHECK(stepOf(false, true, false, 0, false, false, true) == PAGE_WAIT_TURN, "button mode: any other button turns the page");
    CHECK(stepOf(false, true, true, 0, true, false, false) == PAGE_WAIT_TURN, "button mode: a hold left over from another mode does not keep LEFT from turning it");

    // A mode that waits for whichever comes first (PAGING_WAIT_BOTH)
    CHECK(stepOf(true, true, false, 4999, false, false, false) == PAGE_WAIT_KEEP, "both: a page waits until the timeout");
    CHECK(stepOf(true, true, false, 5000, false, false, false) == PAGE_WAIT_TURN, "both: and is turned by it");
    CHECK(stepOf(true, true, false, 100, true, false, false) == PAGE_WAIT_PAUSE, "both: LEFT holds the timeout");
    CHECK(stepOf(true, true, false, 100, false, true, false) == PAGE_WAIT_TURN, "both: RIGHT turns the page");
    CHECK(stepOf(true, true, false, 100, false, false, true) == PAGE_WAIT_TURN, "both: any other button turns the page");
    CHECK(stepOf(true, true, true, 60000, false, false, false) == PAGE_WAIT_KEEP, "both: a held timeout never turns the page");
    CHECK(stepOf(true, true, true, 60000, true, false, false) == PAGE_WAIT_KEEP, "both: LEFT on a held timeout changes nothing");
    CHECK(stepOf(true, true, true, 60000, false, false, true) == PAGE_WAIT_TURN, "both: any other button turns a held page");
    CHECK(stepOf(true, true, false, 100, true, false, true) == PAGE_WAIT_TURN, "both: LEFT together with another button turns the page");

    // A mode that waits for nothing (PAGING_AUTO_CLEAR) cannot end a wait, so
    // a page left waiting when the mode was chosen has to be turned
    bool turned = true;
    for (uint8_t bits = 0; bits < 16; bits++)
    {
        if (stepOf(false, false, (bits & 1) != 0, 0, (bits & 2) != 0, (bits & 4) != 0, (bits & 8) != 0) != PAGE_WAIT_TURN)
        {
            turned = false;
        }
    }
    CHECK(turned, "no timeout and no buttons: the page is turned whatever else holds");

    // The timeout is a 16-bit count of milliseconds, the wait a 32-bit one
    CHECK(pageWaitStep(true, false, false, 0, 0, false, false, false) == PAGE_WAIT_TURN, "a timeout of 0 turns the page at once");
    CHECK(pageWaitStep(true, false, false, 65534, 65535, false, false, false) == PAGE_WAIT_KEEP, "the longest timeout is not reached after 65534 ms");
    CHECK(pageWaitStep(true, false, false, 65535, 65535, false, false, false) == PAGE_WAIT_TURN, "and is reached after 65535 ms");
    CHECK(pageWaitStep(true, false, false, 65536, 100, false, false, false) == PAGE_WAIT_TURN, "a wait of 65536 ms is not taken for one of 0 ms");
}

// Whether a table gives a pin the use with this name; no name stands for a
// pin that is free
static bool usedAs(int pin, const PinUse *table, uint8_t count, const char *name)
{
    const char *use = pinUseOf((int8_t)pin, table, count);
    if (name == nullptr)
    {
        return use == nullptr;
    }
    return use != nullptr && strcmp(use, name) == 0;
}

static void testPinUseOf()
{
    printf("pinUseOf\n");

    // Laid out like the pins of the shield: runs of bus lines, single pins,
    // free pins between them, pin 0, the last pin of the board and the
    // numbers above it, which name no pin
    static const char control[] = "control";
    static const char buzzer[] = "buzzer";
    static const char address[] = "address";
    static const char data[] = "data";
    static const char serial[] = "serial";
    static const char cassette[] = "cassette";
    static const char none[] = "none";
    static const PinUse table[] = {
        {2, 3, control},
        {4, 4, buzzer},
        {22, 37, address},
        {54, 61, data},
        {0, 0, serial},
        {68, 69, cassette},
        {70, 127, none},
    };
    const uint8_t count = sizeof(table) / sizeof(table[0]);

    CHECK(usedAs(2, table, count, "control"), "the first pin of a run is in use");
    CHECK(usedAs(3, table, count, "control"), "the last pin of a run is in use");
    CHECK(usedAs(30, table, count, "address"), "a pin inside a run is in use");
    CHECK(usedAs(22, table, count, "address") && usedAs(37, table, count, "address"), "both ends of a long run are in use");
    CHECK(usedAs(4, table, count, "buzzer"), "a run of one pin is in use");
    CHECK(usedAs(54, table, count, "data") && usedAs(61, table, count, "data"), "a run later in the table is found");
    CHECK(usedAs(69, table, count, "cassette"), "the last run of the table is found");
    CHECK(usedAs(0, table, count, "serial"), "pin 0 is a pin like any other and can be in use");

    CHECK(usedAs(1, table, count, nullptr), "the pin below a run is free");
    CHECK(usedAs(5, table, count, nullptr), "the pin above a run is free");
    CHECK(usedAs(21, table, count, nullptr) && usedAs(38, table, count, nullptr), "so are the pins next to a long run");
    CHECK(usedAs(53, table, count, nullptr) && usedAs(62, table, count, nullptr), "and those next to a run later in the table");

    // The board has pins 0 to 69. The table closes the numbers above them
    // with a run of their own, so that none is taken for a pin that is free.
    CHECK(usedAs(70, table, count, "none") && usedAs(127, table, count, "none"), "a number past the last pin of the board is in use, as no pin at all");
    bool noneFree = true;
    for (int pin = 70; pin <= 127; pin++)
    {
        if (pinUseOf((int8_t)pin, table, count) == nullptr)
        {
            noneFree = false;
        }
    }
    CHECK(noneFree, "none of the numbers from 70 to 127 is free");
    CHECK(usedAs(69, table, count, "cassette") && usedAs(62, table, count, nullptr), "the pins of the board below them keep their own use, or none");

    CHECK(usedAs(-1, table, count, nullptr), "-1, a line that is not connected, is never in use");
    CHECK(usedAs(-128, table, count, nullptr), "nor is any other negative pin");

    // Exactly the listed pins are in use: 2 + 1 + 16 + 8 + 1 + 2, and the 58
    // numbers past the board
    int inUse = 0;
    for (int pin = -128; pin <= 127; pin++)
    {
        if (pinUseOf((int8_t)pin, table, count) != nullptr)
        {
            inUse++;
        }
    }
    CHECK(inUse == 88, "of all 256 values a pin can have, the 30 listed pins and the 58 numbers past the board are in use");

    // A negative pin is not taken for the pin its bits would be unsigned:
    // -1 has the bits of 255 and -128 those of 128
    static const PinUse high[] = {{128, 255, control}};
    CHECK(usedAs(-1, high, 1, nullptr), "-1 is not taken for pin 255");
    CHECK(usedAs(-128, high, 1, nullptr), "-128 is not taken for pin 128");
    CHECK(usedAs(127, high, 1, nullptr), "127 lies below a run from 128");

    // Where runs overlap, the first one that holds the pin answers
    static const PinUse overlapping[] = {{10, 20, control}, {15, 25, data}};
    CHECK(usedAs(15, overlapping, 2, "control") && usedAs(20, overlapping, 2, "control"), "overlapping runs: the first in the table answers");
    CHECK(usedAs(21, overlapping, 2, "data"), "overlapping runs: the second answers past the end of the first");
    CHECK(usedAs(26, overlapping, 2, nullptr) && usedAs(127, overlapping, 2, nullptr), "a pin past every run of a table is free");

    // The answer is the string of the table itself, not a copy
    CHECK(pinUseOf(4, table, count) == buzzer, "the use is the string the table points at");

    CHECK(usedAs(4, table, 0, nullptr), "an empty table has every pin free");
    CHECK(usedAs(4, nullptr, 0, nullptr), "so does no table at all");
    CHECK(usedAs(22, table, 2, nullptr), "runs past the count given are not looked at");

    // A run whose ends are the wrong way round holds no pin
    static const PinUse reversed[] = {{9, 8, control}};
    CHECK(usedAs(8, reversed, 1, nullptr) && usedAs(9, reversed, 1, nullptr), "a run that ends before it starts holds no pin");
}

// What ContentScreen draws of a label in its slot: the label is centered in
// the slot and cut to the whole characters the slot holds
struct DrawnLabel
{
    int32_t start;  // First pixel
    int32_t end;    // One past the last pixel
    uint16_t chars; // Characters drawn
};

static DrawnLabel drawnLabel(const LabelSlot &slot, const char *label, uint8_t charWidth)
{
    uint16_t length = (label != nullptr) ? (uint16_t)strlen(label) : 0;
    uint16_t fits = (uint16_t)(slot.width / charWidth);
    uint16_t chars = (length < fits) ? length : fits;
    int32_t width = (int32_t)chars * charWidth;
    int32_t start = (int32_t)slot.x + ((slot.width > width) ? (slot.width - width) / 2 : 0);

    return {start, start + width, chars};
}

static bool sameSlot(const LabelSlot &slot, uint16_t x, uint16_t width)
{
    return slot.x == x && slot.width == width;
}

// The slots of up to four labels across a footer of size-1 text
static bool slotsAre(const char *const *labels, uint8_t count, uint16_t panelWidth, const uint16_t (*expected)[2])
{
    for (uint8_t i = 0; i < count; i++)
    {
        if (!sameSlot(footerLabelSlot(labels, count, i, panelWidth, 6), expected[i][0], expected[i][1]))
        {
            return false;
        }
    }
    return true;
}

static void testFooterLabelSlot()
{
    printf("footerLabelSlot\n");

    // Footers of labels as a sketch sets them. Where the labels have room they are
    // centered at equal distances, panelWidth / (count + 1) apart, and a slot
    // is the label itself.
    const char *const menu[] = {"[M] Exit", "[<>] Select"};
    const uint16_t menu320[][2] = {{82, 48}, {179, 66}};
    const uint16_t menu480[][2] = {{136, 48}, {287, 66}};
    const uint16_t menu240[][2] = {{56, 48}, {127, 66}};
    CHECK(slotsAre(menu, 2, 320, menu320), "320 pixels, the menu footer: labels centered at 106 and 212");
    CHECK(slotsAre(menu, 2, 480, menu480), "480 pixels, the menu footer: labels centered at 160 and 320");
    CHECK(slotsAre(menu, 2, 240, menu240), "240 pixels, the menu footer: labels centered at 80 and 160");

    const char *const back[] = {"[M] Back"};
    CHECK(sameSlot(footerLabelSlot(back, 1, 0, 320, 6), 136, 48), "320 pixels, one label: centered on the panel");
    CHECK(sameSlot(footerLabelSlot(back, 1, 0, 480, 6), 216, 48), "480 pixels, one label: centered on the panel");
    CHECK(sameSlot(footerLabelSlot(back, 1, 0, 240, 6), 96, 48), "240 pixels, one label: centered on the panel");

    // The four labels of the text viewer: 48, 54, 66 and 48 pixels
    const char *const viewer[] = {"[M] Back", "[^v] Page", "[<>] Scroll", "[S] Auto"};
    const uint16_t viewer320[][2] = {{40, 48}, {101, 54}, {159, 66}, {232, 48}};
    const uint16_t viewer480[][2] = {{72, 48}, {165, 54}, {255, 66}, {360, 48}};
    CHECK(slotsAre(viewer, 4, 320, viewer320), "320 pixels, the viewer footer: four labels 64 pixels apart, 4 pixels between the closest two");
    CHECK(slotsAre(viewer, 4, 480, viewer480), "480 pixels, the viewer footer: four labels 96 pixels apart");

    // At 240 pixels they would be 48 pixels apart: "[^v] Page" would run from
    // 69 to 123 and "[<>] Scroll" from 111 to 177. Each gets a quarter of the
    // panel instead, and the label that is wider than that is cut.
    const uint16_t viewer240[][2] = {{0, 60}, {60, 60}, {120, 60}, {180, 60}};
    CHECK(slotsAre(viewer, 4, 240, viewer240), "240 pixels, the viewer footer: four slots of 60 pixels");
    DrawnLabel page = drawnLabel(footerLabelSlot(viewer, 4, 1, 240, 6), viewer[1], 6);
    DrawnLabel scroll = drawnLabel(footerLabelSlot(viewer, 4, 2, 240, 6), viewer[2], 6);
    DrawnLabel automatic = drawnLabel(footerLabelSlot(viewer, 4, 3, 240, 6), viewer[3], 6);
    CHECK(page.chars == 9 && page.start == 63 && page.end == 117, "\"[^v] Page\" is drawn whole, from 63 to 117");
    CHECK(scroll.chars == 10 && scroll.start == 120 && scroll.end == 180, "\"[<>] Scroll\" is cut to the 10 characters of its slot, from 120 to 180");
    CHECK(automatic.chars == 8 && automatic.start == 186 && automatic.end == 234, "\"[S] Auto\" is drawn whole, from 186 to 234");

    // A first label of 204 pixels. Centered at a third of the panel it would
    // start left of the panel at 240 pixels and reach the second label at 320.
    const char *const wide[] = {"A first label that is far too wide", "OK"};
    const uint16_t wide240[][2] = {{0, 120}, {120, 120}};
    const uint16_t wide320[][2] = {{0, 160}, {160, 160}};
    const uint16_t wide480[][2] = {{58, 204}, {314, 12}};
    CHECK(slotsAre(wide, 2, 240, wide240), "240 pixels, a label too wide for its place: two slots of half the panel");
    CHECK(slotsAre(wide, 2, 320, wide320), "320 pixels, the same labels would overlap by 2 pixels: two slots of half the panel");
    CHECK(slotsAre(wide, 2, 480, wide480), "480 pixels, the same labels have room: centered at 160 and 320");
    CHECK(drawnLabel(footerLabelSlot(wide, 2, 0, 240, 6), wide[0], 6).chars == 20, "in half of 240 pixels the label is cut to 20 characters");
    DrawnLabel ok = drawnLabel(footerLabelSlot(wide, 2, 1, 240, 6), wide[1], 6);
    CHECK(ok.chars == 2 && ok.start == 174 && ok.end == 186, "and \"OK\" sits whole in the middle of the other half");

    // A label wider than the panel has the whole panel and is cut to it
    const char *const lone[] = {"One label that is wider than any panel this library drives, eighty-odd characters"};
    CHECK(sameSlot(footerLabelSlot(lone, 1, 0, 480, 6), 0, 480), "480 pixels, one label of 81 characters: its slot is the panel");
    CHECK(drawnLabel(footerLabelSlot(lone, 1, 0, 480, 6), lone[0], 6).chars == 80, "it is cut to the 80 characters the panel holds");
    CHECK(sameSlot(footerLabelSlot(lone, 1, 0, 128, 6), 0, 128), "128 pixels: its slot is the panel there as well");

    // A label that is missing keeps its place in the row
    const char *const gap[] = {"Back", nullptr, "OK"};
    CHECK(sameSlot(footerLabelSlot(gap, 3, 0, 320, 6), 68, 24) && sameSlot(footerLabelSlot(gap, 3, 2, 320, 6), 234, 12),
          "320 pixels, the middle label of three missing: the others stay centered at 80 and 240");
    CHECK(footerLabelSlot(gap, 3, 1, 320, 6).width == 0, "the missing label has a slot of no width");
    const char *const gapWide[] = {"A first label that is far too wide", nullptr, "OK"};
    CHECK(sameSlot(footerLabelSlot(gapWide, 3, 0, 240, 6), 0, 80) && sameSlot(footerLabelSlot(gapWide, 3, 2, 240, 6), 160, 80),
          "240 pixels, slots of a third: the label after a missing one has the third slot");

    // Labels that would stand less than half a character apart take equal
    // slots where each fits its share; where one does not, the spread stays,
    // so that no label is cut for the gap. Only the gap to a label before
    // counts: a first label near the left edge keeps its place.
    const char *const near[] = {"[M] Back to menus", "[S] Save the notes"};
    const uint16_t near320[][2] = {{0, 160}, {160, 160}};
    CHECK(slotsAre(near, 2, 320, near320), "320 pixels, labels of 17 and 18 characters 1 pixel apart: each fits half the panel, so two slots of half the panel");
    const char *const nearLong[] = {"[M] Up", "[<>] Choose the next document"};
    const uint16_t nearLong320[][2] = {{88, 36}, {125, 174}};
    CHECK(slotsAre(nearLong, 2, 320, nearLong320), "320 pixels, labels of 6 and 29 characters 1 pixel apart: the second would not fit half the panel, so both stay whole at their distances");
    const char *const nearEdge[] = {"A first label of thirty-five chars.", nullptr};
    CHECK(sameSlot(footerLabelSlot(nearEdge, 2, 0, 320, 6), 1, 210), "320 pixels, a first label that starts 1 pixel from the left edge keeps its place");

    // Every row of one to four labels of mixed lengths on the panel widths in
    // use, against the pixels the labels cover
    static const char text[] = "A label of forty-five characters, to be cut..";
    const uint8_t lengths[] = {0, 1, 4, 8, 11, 16, 27, 45};
    const uint8_t lengthCount = sizeof(lengths) / sizeof(lengths[0]);
    const uint16_t widths[] = {128, 160, 240, 320, 480};
    bool onPanel = true;
    bool apart = true;
    bool spreadKept = true;
    bool whole = true;
    bool usesSlot = true;
    bool equalTaken = true;
    for (uint16_t width : widths)
    {
        for (uint8_t count = 1; count <= 4; count++)
        {
            uint16_t rows = 1;
            for (uint8_t i = 0; i < count; i++)
            {
                rows = (uint16_t)(rows * lengthCount);
            }
            for (uint16_t row = 0; row < rows; row++)
            {
                // The lengths of this row, and its labels as the tails of one text
                uint8_t length[4];
                const char *labels[4];
                uint16_t rest = row;
                for (uint8_t i = 0; i < count; i++)
                {
                    length[i] = lengths[rest % lengthCount];
                    rest = (uint16_t)(rest / lengthCount);
                    labels[i] = (length[i] == 0 && i % 2 == 0) ? nullptr : text + (sizeof(text) - 1 - length[i]);
                }

                // Where the labels lie when centered at equal distances, and
                // whether they have room there: on the panel and clear of each
                // other, and not within half a character of the label before
                // where every label would fit an equal share of the panel
                int32_t spread[4];
                bool spreadFits = true;
                bool tight = false;
                bool allFitShare = true;
                bool hasPrevious = false;
                int32_t spreadEnd = 0;
                for (uint8_t i = 0; i < count; i++)
                {
                    spread[i] = (int32_t)(width / (count + 1)) * (i + 1) - (length[i] * 6) / 2;
                    if (length[i] == 0)
                    {
                        continue;
                    }
                    if (spread[i] < spreadEnd || spread[i] + length[i] * 6 > width)
                    {
                        spreadFits = false;
                    }
                    if (hasPrevious && spread[i] - spreadEnd < 3)
                    {
                        tight = true;
                    }
                    if (length[i] * 6 > width / count)
                    {
                        allFitShare = false;
                    }
                    spreadEnd = spread[i] + length[i] * 6;
                    hasPrevious = true;
                }
                if (tight && allFitShare)
                {
                    spreadFits = false;
                }

                int32_t previousEnd = 0;
                for (uint8_t i = 0; i < count; i++)
                {
                    LabelSlot slot = footerLabelSlot(labels, count, i, width, 6);
                    DrawnLabel drawn = drawnLabel(slot, labels[i], 6);

                    if ((int32_t)slot.x + slot.width > width || drawn.end > width)
                    {
                        onPanel = false;
                    }
                    // Labels within half a character that all fit their share
                    // take equal slots
                    if (tight && allFitShare && (slot.x != (width / count) * i || slot.width != width / count))
                    {
                        equalTaken = false;
                    }
                    if (length[i] == 0)
                    {
                        continue;
                    }
                    if (drawn.start < previousEnd)
                    {
                        apart = false;
                    }
                    previousEnd = drawn.end;

                    if (spreadFits && (drawn.start != spread[i] || drawn.chars != length[i]))
                    {
                        spreadKept = false;
                    }
                    // A label that fits its share of the panel is never cut
                    if (length[i] * 6 <= width / count && drawn.chars != length[i])
                    {
                        whole = false;
                    }
                    // One that does not is cut to the characters its share holds
                    if (length[i] * 6 > width / count && !spreadFits && drawn.chars != (width / count) / 6)
                    {
                        usesSlot = false;
                    }
                }
            }
        }
    }
    CHECK(onPanel, "every row: each slot and each label lies on the panel");
    CHECK(apart, "every row: no label starts before the one to its left ends");
    CHECK(spreadKept, "every row that has room: each label is whole and centered at its distance");
    CHECK(equalTaken, "every row whose labels would stand less than half a character apart and each fit their share: equal slots");
    CHECK(whole, "every row: a label that fits its share of the panel is drawn whole");
    CHECK(usesSlot, "every row without that room: a label wider than its share is cut to the characters the share holds");

    // No labels, and questions that make no sense
    CHECK(sameSlot(footerLabelSlot(menu, 0, 0, 320, 6), 0, 0), "a row of no labels has no slot");
    CHECK(sameSlot(footerLabelSlot(menu, 2, 2, 320, 6), 0, 0), "an index past the row has no slot");
    CHECK(sameSlot(footerLabelSlot(nullptr, 2, 0, 320, 6), 0, 0), "no labels at all: no slot");
    CHECK(footerLabelSlot(menu, 2, 1, 0, 6).width == 0 && footerLabelSlot(menu, 2, 1, 0, 6).x == 0, "a panel of no width has slots of no width at 0");
    CHECK(footerLabelSlot(menu, 2, 1, 320, 0).width == 0, "characters of no width make slots of no width");
    CHECK(footerLabelSlot(menu, 2, 1, 320, 0).x <= 320, "which still start on the panel");

    // A label whose width passes 65535 pixels is too wide, not narrow again:
    // 10923 characters of 6 pixels are 65538, which 16 bits hold as 2
    std::vector<char> huge(10923 + 1, 'x');
    huge[10923] = '\0';
    const char *const hugeRow[] = {huge.data(), "OK"};
    CHECK(sameSlot(footerLabelSlot(hugeRow, 2, 0, 320, 6), 0, 160), "a label of 65538 pixels gets a slot of half the panel");
    CHECK(sameSlot(footerLabelSlot(hugeRow, 2, 1, 320, 6), 160, 160), "and the label beside it the other half");

    // 255 labels: more than one pixel each is not to be had
    const char *many[255];
    for (uint8_t i = 0; i < 255; i++)
    {
        many[i] = "x";
    }
    bool manyOnPanel = true;
    for (uint8_t i = 0; i < 255; i++)
    {
        LabelSlot slot = footerLabelSlot(many, 255, i, 320, 6);
        if ((int32_t)slot.x + slot.width > 320)
        {
            manyOnPanel = false;
        }
    }
    CHECK(manyOnPanel, "255 labels on 320 pixels: every slot lies on the panel");
}

// One character taken by a cursor on a page; the place it is shown at comes
// back in x and y, which are left alone when it is not shown
static ConsoleCharStep charStep(ConsoleCursor &cursor, const ConsolePage &page, char c, uint16_t &x, uint16_t &y)
{
    return consoleCharStep(cursor, page, c, x, y);
}

static bool cursorAt(const ConsoleCursor &cursor, uint16_t x, uint16_t y, bool full)
{
    return cursor.x == x && cursor.y == y && cursor.full == full;
}

static void testConsoleCharStep()
{
    printf("consoleCharStep\n");

    // 10 characters of 6 by 8 pixels to a line. A line has room while its
    // bottom edge does not lie below that of the page: 4 lines on 36 pixels.
    const ConsolePage page = {60, 36, 6, 8, 4};
    ConsoleCursor cursor = {0, 0, false};
    uint16_t x = 999, y = 999;

    CHECK(charStep(cursor, page, 'A', x, y) == CONSOLE_CHAR_DRAW && x == 0 && y == 0, "the first character is shown at the top left");
    CHECK(cursorAt(cursor, 6, 0, false), "and the cursor moves one character on");
    CHECK(charStep(cursor, page, 'B', x, y) == CONSOLE_CHAR_DRAW && x == 6 && y == 0, "the next one is shown beside it");

    x = 999;
    y = 999;
    CHECK(charStep(cursor, page, '\n', x, y) == CONSOLE_CHAR_MOVE && cursorAt(cursor, 0, 8, false), "a newline moves the cursor to the start of the next line");
    CHECK(x == 999 && y == 999, "and names no place, as nothing is shown");

    CHECK(charStep(cursor, page, '\r', x, y) == CONSOLE_CHAR_SKIP && cursorAt(cursor, 0, 8, false), "a carriage return does nothing");
    CHECK(charStep(cursor, page, '\0', x, y) == CONSOLE_CHAR_SKIP && charStep(cursor, page, 31, x, y) == CONSOLE_CHAR_SKIP, "nor does any other control character");
    CHECK(charStep(cursor, page, 127, x, y) == CONSOLE_CHAR_SKIP && charStep(cursor, page, (char)0x80, x, y) == CONSOLE_CHAR_SKIP && charStep(cursor, page, (char)0xFF, x, y) == CONSOLE_CHAR_SKIP, "nor DEL or a character past ASCII");
    CHECK(cursorAt(cursor, 0, 8, false), "none of them moved the cursor");
    CHECK(charStep(cursor, page, ' ', x, y) == CONSOLE_CHAR_DRAW && charStep(cursor, page, '~', x, y) == CONSOLE_CHAR_DRAW, "space and tilde, the ends of the printable range, are shown");

    // Tab stops every 4 characters
    cursor = {0, 0, false};
    CHECK(charStep(cursor, page, '\t', x, y) == CONSOLE_CHAR_MOVE && cursorAt(cursor, 24, 0, false), "a tab at the start of a line moves to the first stop");
    cursor = {6, 0, false};
    charStep(cursor, page, '\t', x, y);
    CHECK(cursorAt(cursor, 24, 0, false), "a tab from between two stops moves to the next one");
    charStep(cursor, page, '\t', x, y);
    CHECK(cursorAt(cursor, 48, 0, false), "a tab from a stop moves to the one after it");
    charStep(cursor, page, '\t', x, y);
    CHECK(cursorAt(cursor, 0, 8, false), "a tab whose stop is not on the line moves to the next line");
    cursor = {54, 0, false};
    charStep(cursor, page, '\t', x, y);
    CHECK(cursorAt(cursor, 0, 8, false), "a stop at the right edge itself is not on the line either");

    // The end of a line
    cursor = {54, 0, false};
    CHECK(charStep(cursor, page, 'J', x, y) == CONSOLE_CHAR_DRAW && x == 54 && y == 0 && cursorAt(cursor, 60, 0, false), "a character that ends at the right edge stays on its line");
    CHECK(charStep(cursor, page, 'K', x, y) == CONSOLE_CHAR_DRAW && x == 0 && y == 8 && cursorAt(cursor, 6, 8, false), "the one after it starts the next line");
    const ConsolePage ragged = {62, 36, 6, 8, 4};
    cursor = {60, 0, false};
    CHECK(charStep(cursor, ragged, 'K', x, y) == CONSOLE_CHAR_DRAW && x == 0 && y == 8, "a character that would reach past the right edge by a pixel starts the next line");

    // The end of the page
    cursor = {0, 16, false};
    CHECK(charStep(cursor, page, '\n', x, y) == CONSOLE_CHAR_MOVE && cursorAt(cursor, 0, 24, false), "the fourth of four lines has room");
    CHECK(charStep(cursor, page, 'x', x, y) == CONSOLE_CHAR_DRAW && x == 0 && y == 24, "and takes text");
    CHECK(charStep(cursor, page, '\n', x, y) == CONSOLE_CHAR_MOVE && cursorAt(cursor, 0, 32, true), "the newline after it is taken and leaves the cursor full");
    x = 999;
    y = 999;
    CHECK(charStep(cursor, page, 'y', x, y) == CONSOLE_CHAR_TURN && cursorAt(cursor, 0, 32, true) && x == 999 && y == 999, "a full cursor takes no printable character: the page is to be turned first");
    CHECK(charStep(cursor, page, '\n', x, y) == CONSOLE_CHAR_TURN && charStep(cursor, page, '\t', x, y) == CONSOLE_CHAR_TURN && cursorAt(cursor, 0, 32, true), "nor a newline or a tab");
    CHECK(charStep(cursor, page, '\r', x, y) == CONSOLE_CHAR_SKIP && cursorAt(cursor, 0, 32, true), "a character that does nothing needs no room and is taken");
    cursor = {0, 0, false};
    CHECK(charStep(cursor, page, 'y', x, y) == CONSOLE_CHAR_DRAW && x == 0 && y == 0, "on the turned page the character is shown at the top left");

    cursor = {60, 24, false};
    CHECK(charStep(cursor, page, 'z', x, y) == CONSOLE_CHAR_TURN && cursor.full, "a character past the end of the last line is not taken and leaves the cursor full");
    cursor = {48, 24, false};
    CHECK(charStep(cursor, page, '\t', x, y) == CONSOLE_CHAR_MOVE && cursor.full, "a tab past the end of the last line is taken and leaves the cursor full");
    const ConsolePage exact = {60, 32, 6, 8, 4};
    cursor = {0, 16, false};
    charStep(cursor, exact, '\n', x, y);
    CHECK(cursorAt(cursor, 0, 24, false), "a line that ends at the bottom edge itself has room: 4 lines on 32 pixels");
    CHECK(charStep(cursor, exact, 'x', x, y) == CONSOLE_CHAR_DRAW && x == 0 && y == 24, "and takes text");
    charStep(cursor, exact, '\n', x, y);
    CHECK(cursorAt(cursor, 0, 32, true), "the line below it has none");

    // The text grows within a page: the line the cursor stands on was given
    // room at the height of the lines before it
    const ConsolePage larger = {60, 36, 12, 16, 4};
    cursor = {0, 24, false};
    x = 999;
    y = 999;
    CHECK(charStep(cursor, larger, 'A', x, y) == CONSOLE_CHAR_TURN && cursorAt(cursor, 0, 24, true) && x == 999 && y == 999,
          "a character twice as high as the line it stands on, which would end 4 pixels below the page, is not taken and leaves the cursor full");
    cursor = {24, 24, false};
    CHECK(charStep(cursor, larger, 'A', x, y) == CONSOLE_CHAR_TURN && cursor.full, "also in the middle of the line");
    cursor = {0, 16, false};
    CHECK(charStep(cursor, larger, 'A', x, y) == CONSOLE_CHAR_DRAW && x == 0 && y == 16, "one that ends at pixel 32 of 36 is shown");
    cursor = {0, 20, false};
    CHECK(charStep(cursor, larger, 'A', x, y) == CONSOLE_CHAR_DRAW && x == 0 && y == 20, "and one that ends at the bottom edge itself");
    cursor = {0, 24, false};
    CHECK(charStep(cursor, larger, '\t', x, y) == CONSOLE_CHAR_MOVE && cursorAt(cursor, 48, 24, false), "a tab is left to the line it moves along, which shows nothing");
    const ConsolePage tallest = {60, 36, 30, 40, 4};
    cursor = {0, 0, false};
    CHECK(charStep(cursor, tallest, 'A', x, y) == CONSOLE_CHAR_DRAW && x == 0 && y == 0, "a fresh page still takes a character higher than itself");

    // Text larger than the page: every line still takes a character, so
    // that text always gets through
    const ConsolePage narrow = {4, 36, 6, 8, 4};
    cursor = {0, 0, false};
    CHECK(charStep(cursor, narrow, 'A', x, y) == CONSOLE_CHAR_DRAW && x == 0 && y == 0, "a page narrower than a character: the first character of a line stays on it");
    CHECK(charStep(cursor, narrow, 'B', x, y) == CONSOLE_CHAR_DRAW && x == 0 && y == 8, "and the second starts the next line");
    const ConsolePage low = {60, 5, 6, 8, 4};
    cursor = {0, 0, false};
    CHECK(charStep(cursor, low, 'A', x, y) == CONSOLE_CHAR_DRAW && !cursor.full, "a page lower than a line: a fresh page takes text on its first line");
    charStep(cursor, low, '\n', x, y);
    CHECK(cursor.full, "and is full after it");
    bool fresh = true;
    static const char firsts[] = {'A', '\n', '\t'};
    for (char first : firsts)
    {
        cursor = {0, 0, false};
        if (charStep(cursor, narrow, first, x, y) == CONSOLE_CHAR_TURN)
        {
            fresh = false;
        }
        cursor = {0, 0, false};
        if (charStep(cursor, low, first, x, y) == CONSOLE_CHAR_TURN)
        {
            fresh = false;
        }
    }
    CHECK(fresh, "a fresh page takes every character, however small it is");

    // Sizes that cannot occur in a console must not stop the layout
    const ConsolePage noChar = {60, 36, 0, 8, 4};
    cursor = {0, 0, false};
    CHECK(charStep(cursor, noChar, '\t', x, y) == CONSOLE_CHAR_MOVE, "characters of no width: a tab does not divide by zero");
    const ConsolePage noTab = {60, 36, 6, 8, 0};
    cursor = {0, 0, false};
    CHECK(charStep(cursor, noTab, '\t', x, y) == CONSOLE_CHAR_MOVE && cursorAt(cursor, 6, 0, false), "tab stops no characters apart: a tab moves one character on");

    // Sums that pass 16 bits: taken as 16-bit values they would come back
    // small and look as if they fitted
    const ConsolePage widest = {65535, 36, 6, 8, 4};
    cursor = {65530, 0, false};
    CHECK(charStep(cursor, widest, 'A', x, y) == CONSOLE_CHAR_DRAW && x == 0 && y == 8, "a character that would end at pixel 65536 starts the next line");
    cursor = {65529, 0, false};
    CHECK(charStep(cursor, widest, 'A', x, y) == CONSOLE_CHAR_DRAW && x == 65529 && y == 0 && cursor.x == 65535, "one that ends at pixel 65535 stays on its line");
    const ConsolePage highest = {60, 65535, 6, 8, 4};
    cursor = {0, 65512, false};
    charStep(cursor, highest, '\n', x, y);
    CHECK(cursorAt(cursor, 0, 65520, false), "a line that ends at pixel 65528 of 65535 has room");
    charStep(cursor, highest, '\n', x, y);
    CHECK(cursorAt(cursor, 0, 65528, true), "a line that would end at pixel 65536 has none");
    cursor = {0, 65530, false};
    charStep(cursor, highest, '\n', x, y);
    CHECK(cursorAt(cursor, 0, 65535, true), "a line top past 65535 stays there and does not come back to the top of the page");
    const ConsolePage wideTabs = {480, 320, 330, 8, 200};
    cursor = {0, 0, false};
    charStep(cursor, wideTabs, '\t', x, y);
    CHECK(cursorAt(cursor, 0, 8, false), "a tab stop at pixel 66000 is not taken for one at pixel 464");
}

// The top of the line of console text that holds a row of pixels, which an
// overlay that cut the line puts back from
static void testConsoleLineTop()
{
    printf("consoleLineTop\n");

    CHECK(consoleLineTop(36, 8, 192) == 188, "a row inside a line of 8 pixels from row 36 is rounded down to the top of that line, 188 for row 192");
    CHECK(consoleLineTop(36, 8, 188) == 188 && consoleLineTop(36, 8, 195) == 188 && consoleLineTop(36, 8, 196) == 196, "the top of a line is its own top, its last row has it as well, and the row below starts the next line");
    CHECK(consoleLineTop(36, 8, 36) == 36 && consoleLineTop(36, 8, 20) == 36, "the top of the page is the top of the first line, and so is a row above the page");
    CHECK(consoleLineTop(36, 0, 100) == 100, "lines of no height leave the row as it is");
    CHECK(consoleLineTop(65000, 16, 65535) == 65528, "the last row of 16 bits is in the line from 65528");

    bool grid = true;
    for (uint16_t pageTop = 0; pageTop <= 40; pageTop++)
    {
        for (uint16_t lineHeight = 1; lineHeight <= 24; lineHeight++)
        {
            for (uint16_t row = 0; row <= 300; row++)
            {
                const uint16_t top = consoleLineTop(pageTop, lineHeight, row);
                const uint16_t from = (row > pageTop) ? row : pageTop;
                grid = grid && top >= pageTop && top <= from && from - top < lineHeight && (top - pageTop) % lineHeight == 0;
            }
        }
    }
    CHECK(grid, "for every page top up to 40, line height up to 24 and row up to 300 it is on the grid of the lines, at or above the row and less than a line above it");
}

static void testPageFullStep()
{
    printf("pageFullStep\n");

    CHECK(pageFullStep(true, false, false) == PAGE_FULL_KEEP, "timeout mode: a page that has filled stays, without its prompt, while nothing needs room on it");
    CHECK(pageFullStep(true, false, true) == PAGE_FULL_WAIT, "timeout mode: it shows its prompt and waits when a character needs room");
    CHECK(pageFullStep(false, true, false) == PAGE_FULL_KEEP && pageFullStep(false, true, true) == PAGE_FULL_WAIT, "button mode: the same");
    CHECK(pageFullStep(true, true, false) == PAGE_FULL_KEEP && pageFullStep(true, true, true) == PAGE_FULL_WAIT, "both: the same");

    CHECK(pageFullStep(false, false, false) == PAGE_FULL_KEEP, "no timeout and no buttons: a full page stays while nothing needs room on it");
    CHECK(pageFullStep(false, false, true) == PAGE_FULL_TURN, "no timeout and no buttons: it is turned when a character needs room");
}

// A console as ConsoleScreen runs the two kernels: text is taken until it
// ends or a character finds the page full, and a full page is then dealt with
// as its paging mode asks. What the page shows is kept line by line.
struct ModelConsole
{
    ConsolePage page;
    ConsoleCursor cursor;
    bool usesTimeout;
    bool usesButtons;
    bool waiting;                   // The prompt is shown and the page waits to be turned
    int turns;                      // Pages turned so far
    int prompts;                    // Times the prompt was shown
    std::vector<std::string> lines; // The lines the page shows, from the top

    ModelConsole(uint8_t rows, bool timeout, bool buttons)
    {
        // Ten characters to a line; four spare pixels below the last line
        page = {60, (uint16_t)(rows * 8u + 4u), 6, 8, 4};
        cursor = {0, 0, false};
        usesTimeout = timeout;
        usesButtons = buttons;
        waiting = false;
        turns = 0;
        prompts = 0;
    }

    void turn()
    {
        lines.clear();
        cursor = {0, 0, false};
        waiting = false;
        turns++;
    }

    void write(const std::string &text)
    {
        size_t written = 0;
        while (written < text.size())
        {
            // A page that waits is turned by a button or its timeout before
            // write() goes on
            if (waiting)
            {
                turn();
            }

            while (written < text.size())
            {
                uint16_t x = 0, y = 0;
                const ConsoleCharStep step = consoleCharStep(cursor, page, text[written], x, y);
                if (step == CONSOLE_CHAR_TURN)
                {
                    break;
                }
                if (step == CONSOLE_CHAR_DRAW)
                {
                    const size_t row = y / page.lineHeight;
                    const size_t column = x / page.charWidth;
                    if (lines.size() <= row)
                    {
                        lines.resize(row + 1);
                    }
                    if (lines[row].size() <= column)
                    {
                        lines[row].resize(column + 1, ' ');
                    }
                    lines[row][column] = text[written];
                }
                written++;
            }

            if (cursor.full)
            {
                switch (pageFullStep(usesTimeout, usesButtons, written < text.size()))
                {
                case PAGE_FULL_TURN:
                    turn();
                    break;
                case PAGE_FULL_WAIT:
                    waiting = true;
                    prompts++;
                    break;
                case PAGE_FULL_KEEP:
                    break;
                }
            }
        }
    }
};

static std::string consoleLine(int number)
{
    char line[16];
    snprintf(line, sizeof(line), "Line %d", number);
    return line;
}

// Lines first to last, as a page shows them
static std::vector<std::string> consoleLines(int first, int last)
{
    std::vector<std::string> lines;
    for (int number = first; number <= last; number++)
    {
        lines.push_back(consoleLine(number));
    }
    return lines;
}

static void testConsolePaging()
{
    printf("console paging\n");

    const int rows = 4;

    // A paging mode that waits for nothing (PAGING_AUTO_CLEAR)
    {
        ModelConsole console(rows, false, false);
        for (int number = 1; number <= rows; number++)
        {
            console.write(consoleLine(number) + "\n");
        }
        CHECK(console.lines == consoleLines(1, rows), "auto clear: exactly one page written, and every line of it is still shown");
        CHECK(console.turns == 0 && console.prompts == 0, "auto clear: nothing was turned and nothing asked");
        CHECK(console.cursor.full, "auto clear: the page is full");

        console.write("\r");
        CHECK(console.lines == consoleLines(1, rows) && console.turns == 0, "auto clear: a carriage return needs no room and leaves the full page alone");
        console.write("");
        CHECK(console.lines == consoleLines(1, rows) && console.turns == 0, "auto clear: so does writing nothing");

        console.write("N");
        CHECK(console.turns == 1 && console.lines == std::vector<std::string>(1, "N"), "auto clear: the next character turns the page and is alone on the new one");
    }
    {
        ModelConsole console(rows, false, false);
        for (int number = 1; number <= rows; number++)
        {
            console.write(consoleLine(number) + "\n");
        }
        console.write("\n");
        CHECK(console.turns == 1 && console.lines.empty() && console.cursor.y == 8 && !console.cursor.full, "auto clear: a newline on a full page turns it and leaves the first line of the new one empty");
    }

    // N lines on a page of R show the last ((N - 1) mod R) + 1 of them,
    // written line by line and in one piece, with either line ending
    static const char *const endings[] = {"\n", "\r\n"};
    for (const char *ending : endings)
    {
        bool lineByLine = true;
        bool inOnePiece = true;
        bool turnsCounted = true;
        for (int count = 1; count <= 3 * rows; count++)
        {
            const int shown = ((count - 1) % rows) + 1;
            const std::vector<std::string> expected = consoleLines(count - shown + 1, count);

            ModelConsole byLine(rows, false, false);
            std::string all;
            for (int number = 1; number <= count; number++)
            {
                byLine.write(consoleLine(number) + ending);
                all += consoleLine(number) + ending;
            }
            ModelConsole atOnce(rows, false, false);
            atOnce.write(all);

            if (byLine.lines != expected)
            {
                lineByLine = false;
            }
            if (atOnce.lines != expected)
            {
                inOnePiece = false;
            }
            if (byLine.turns != (count - 1) / rows || atOnce.turns != (count - 1) / rows)
            {
                turnsCounted = false;
            }
        }
        const bool crlf = (ending[0] == '\r');
        CHECK(lineByLine, crlf ? "auto clear: 1 to 12 lines ending CR LF on a page of 4, line by line: the last ((N - 1) mod 4) + 1 are shown" : "auto clear: 1 to 12 lines on a page of 4, line by line: the last ((N - 1) mod 4) + 1 are shown");
        CHECK(inOnePiece, crlf ? "auto clear: and the same when they are written in one piece" : "auto clear: the same when they are written in one piece");
        CHECK(turnsCounted, crlf ? "auto clear: with a page turned once per full page before them" : "auto clear: a page is turned once per full page before them");
    }

    // A page filled to its last cell without a newline
    {
        ModelConsole console(rows, false, false);
        console.write(std::string(rows * 10, 'x'));
        CHECK(console.turns == 0 && (int)console.lines.size() == rows && console.lines[rows - 1] == std::string(10, 'x'), "auto clear: text that ends in the last cell of the page is all shown");
        console.write("y");
        CHECK(console.turns == 1 && console.lines == std::vector<std::string>(1, "y"), "auto clear: the character after it turns the page");
    }

    // The paging modes that wait: the prompt comes when the page fills
    static const struct
    {
        bool usesTimeout;
        bool usesButtons;
        const char *full;
        const char *next;
    } waits[] = {
        {true, false, "timeout mode: the line that fills the page leaves every line shown, without the prompt", "timeout mode: what is written next brings the prompt, waits, and goes on a fresh page"},
        {false, true, "button mode: the line that fills the page leaves every line shown, without the prompt", "button mode: what is written next brings the prompt, waits, and goes on a fresh page"},
        {true, true, "both: the line that fills the page leaves every line shown, without the prompt", "both: what is written next brings the prompt, waits, and goes on a fresh page"},
    };
    for (const auto &mode : waits)
    {
        ModelConsole console(rows, mode.usesTimeout, mode.usesButtons);
        for (int number = 1; number < rows; number++)
        {
            console.write(consoleLine(number) + "\n");
        }
        const bool quietBefore = (!console.waiting && console.prompts == 0);
        console.write(consoleLine(rows) + "\n");
        CHECK(quietBefore && !console.waiting && console.prompts == 0 && console.turns == 0 && console.lines == consoleLines(1, rows), mode.full);
        console.write(consoleLine(rows + 1) + "\n");
        CHECK(console.turns == 1 && console.prompts == 1 && !console.waiting && console.lines == consoleLines(rows + 1, rows + 1), mode.next);
    }
    {
        ModelConsole console(rows, true, true);
        std::string all;
        for (int number = 1; number <= 2 * rows + 1; number++)
        {
            all += consoleLine(number) + "\n";
        }
        console.write(all);
        CHECK(console.prompts == 2 && console.turns == 2 && console.lines == consoleLines(2 * rows + 1, 2 * rows + 1), "both: two pages and a line in one piece ask twice and end with the line alone");
    }
}

static void testAreaTextPosition()
{
    printf("areaTextPosition\n");

    // The secondary content area of a 320x240 panel, 40 rows high
    const uint16_t left = 1, top = 163, width = 318, height = 40;
    uint16_t x = 5, y = 5;
    CHECK(areaTextPosition(left, top, width, height, x, y) && x == 6 && y == 168, "a position inside the area is moved by the corner of the area");
    x = 0;
    y = 0;
    CHECK(areaTextPosition(left, top, width, height, x, y) && x == 1 && y == 163, "0,0 is the top left pixel of the area");
    x = 317;
    y = 39;
    CHECK(areaTextPosition(left, top, width, height, x, y) && x == 318 && y == 202, "the last column and row of the area are inside");

    x = 318;
    y = 5;
    CHECK(!areaTextPosition(left, top, width, height, x, y) && x == 318 && y == 5, "the column behind the area is outside, and the position stays as it was");
    x = 5;
    y = 40;
    CHECK(!areaTextPosition(left, top, width, height, x, y) && x == 5 && y == 40, "the row below the area is outside, and the position stays as it was");

    // An area without a size, as on a screen or a display that has none
    x = 0;
    y = 0;
    CHECK(!areaTextPosition(left, top, width, 0, x, y), "nothing lies inside an area without a height");
    CHECK(!areaTextPosition(left, top, 0, height, x, y), "nor inside one without a width");

    // Sums that do not fit 16 bits. Added first and compared after, as an
    // inline expression would on the ATmega, these wrap around to a position
    // inside the area or left of it.
    x = 65535;
    y = 5;
    CHECK(!areaTextPosition(left, top, width, height, x, y) && x == 65535, "a column that wraps around when the left edge is added is outside");
    x = 5;
    y = 65400;
    CHECK(!areaTextPosition(left, top, width, height, x, y) && y == 65400, "a row that wraps around into the area when the top edge is added is outside");
    x = 65535;
    y = 0;
    CHECK(!areaTextPosition(left, top, 0, height, x, y), "and nothing wraps around into an area without a width");

    // An area at the far end of the range still takes its own positions
    x = 499;
    y = 9;
    CHECK(areaTextPosition(65000, 65500, 500, 10, x, y) && x == 65499 && y == 65509, "an area that ends at 65500 and 65510 holds its last column and row");
}

// What a FileBrowser lists of a folder before any filter of a subclass is
// asked. The rule is on the name alone, apart from one thing: a folder is an
// entry of the listing whatever its name is.
static void testIsListedEntryName()
{
    printf("isListedEntryName\n");

    CHECK(isListedEntryName("README.TXT", false), "a file with a name is listed");
    CHECK(isListedEntryName("GAME.CAS", false) && isListedEntryName("DUMP.BIN", false), "whatever its extension is");
    CHECK(isListedEntryName("NOTES", false) && isListedEntryName("A.B.C", false), "and with none or with several dots in it");
    CHECK(isListedEntryName("LOGS", true), "a folder is listed");

    // A name with a leading dot is hidden, for files and folders alike. The
    // SD library reports no such name: it leaves out . and .., and a long
    // name such as .Trashes comes as its 8.3 short name, TRASHE~1.
    CHECK(!isListedEntryName(".HIDDEN", false), "a file whose name starts with a dot is not listed");
    CHECK(!isListedEntryName(".TRASH", true), "nor is a folder whose name starts with one");
    CHECK(!isListedEntryName(".", true) && !isListedEntryName(".", false), "the folder itself is not an entry of its own listing");
    CHECK(!isListedEntryName("..X", false) && !isListedEntryName("...", true), "two leading dots hide a name as one does");

    // ".." alone is the way up, not a hidden name
    CHECK(isListedEntryName("..", true), "the folder above is listed");

    // A file is opened by its name. One without a name could not be, so it
    // is left out. A folder without one stays an entry: it is for the
    // browser to say that it could not show it.
    CHECK(!isListedEntryName("", false), "a file without a name is not listed");
    CHECK(!isListedEntryName(nullptr, false), "and neither is one with no name at all");
    CHECK(isListedEntryName("", true) && isListedEntryName(nullptr, true), "a folder without a name is still an entry");

    // Only the first character decides what is hidden
    CHECK(isListedEntryName("A.", false) && isListedEntryName("A..", false) && isListedEntryName("X.HID", true), "a dot further into the name hides nothing");
}

// fitPathTail() into a buffer with a guard behind it. What comes back is the
// text, or a word in angle brackets when the buffer was not left as it has to
// be: written past its size, or without a terminator inside it.
static std::string fitPath(const char *path, size_t size)
{
    char buffer[80];
    memset(buffer, '#', sizeof(buffer));

    fitPathTail(path, buffer, size);

    for (size_t i = size; i < sizeof(buffer); i++)
    {
        if (buffer[i] != '#')
        {
            return "<written past its size>";
        }
    }
    if (size == 0)
    {
        return "<untouched>";
    }
    if (memchr(buffer, '\0', size) == nullptr)
    {
        return "<not terminated>";
    }
    return buffer;
}

// What the header of a FileBrowser shows of the folder it is in. A header
// holds 17 characters on a 320 pixel panel and 20 on a 128 pixel one, so the
// buffers below are 18 and 21. The end of a path says where the browser is,
// and that is the part that has to stay.
static void testFitPathTail()
{
    printf("fitPathTail\n");

    // A path that fits is shown as it is
    CHECK(fitPath("/", 18) == "/", "the top folder fits");
    CHECK(fitPath("/GAMES", 18) == "/GAMES", "one level down fits a 320 pixel header");
    CHECK(fitPath("/GAMES/ARCADE/SET1", 21) == "/GAMES/ARCADE/SET1", "18 characters fit the 20 of a 128 pixel header");
    CHECK(fitPath("/GAMES/ARCADE/SET1", 19) == "/GAMES/ARCADE/SET1", "and a buffer that has exactly room for them and the terminator");

    // One that does not keeps its end, from a folder boundary
    CHECK(fitPath("/GAMES/ARCADE/SET1", 18) == ".../ARCADE/SET1", "one character too long for 17: the deepest two folders stay");
    CHECK(fitPath("/LONGNAME.DIR/SECOND.DIR/THIRDDIR.EXT/FOURTH.DIR", 18) == ".../FOURTH.DIR", "four levels of long names in 17 characters: the folder the browser is in");
    CHECK(fitPath("/LONGNAME.DIR/SECOND.DIR/THIRDDIR.EXT/FOURTH.DIR", 21) == ".../FOURTH.DIR", "in 20 characters the folder above still does not fit whole, so it is not shown in part");
    CHECK(fitPath("/LONGNAME.DIR/SECOND.DIR/THIRDDIR.EXT/FOURTH.DIR", 28) == ".../THIRDDIR.EXT/FOURTH.DIR", "in 27 it does");
    CHECK(fitPath("/LONGNAME.DIR/SECOND.DIR/THIRDDIR.EXT/FOURTH.DIR", 27) == ".../FOURTH.DIR", "and in 26 it is one character short");

    // The boundary that is just in reach, and just out of it
    CHECK(fitPath("/GAMES/ARCADE/SET1", 16) == ".../ARCADE/SET1", "a tail that fills the room to the last character");
    CHECK(fitPath("/GAMES/ARCADE/SET1", 15) == ".../SET1", "one character less leaves the next boundary");
    CHECK(fitPath("/GAMES/ARCADE/SET1", 9) == ".../SET1", "which fits 8 characters exactly");

    // A last folder that does not fit behind the dots is cut inside its name
    CHECK(fitPath("/GAMES/ARCADE/SET1", 8) == "...SET1", "no boundary in reach: the end of the name");
    CHECK(fitPath("/VERYLONGFOLDERNAME", 12) == "...LDERNAME", "a single long folder keeps the end of its name");
    CHECK(fitPath("/A/VERYLONGFOLDERNAME", 12) == "...LDERNAME", "as does one below another folder");
    CHECK(fitPath("/AB/CD", 6) == "...CD", "five characters hold the dots and two of the name");

    // A slash that ends the path leads to no folder, so it is no place to start
    CHECK(fitPath("/GAMES/ARCADE/", 10) == "...RCADE/", "a slash at the very end is not taken for a boundary");
    CHECK(fitPath("/GAMES/ARCADE/", 15) == "/GAMES/ARCADE/", "and a path that fits is not looked into at all");

    // Too little room for the dots and a character: the end of the path alone
    CHECK(fitPath("/GAMES/ARCADE/SET1", 5) == "...1", "four characters hold the dots and one character");
    CHECK(fitPath("/GAMES/ARCADE/SET1", 4) == "ET1", "three hold the last three of the path");
    CHECK(fitPath("/GAMES/ARCADE/SET1", 2) == "1", "one holds the last");
    CHECK(fitPath("/GAMES/ARCADE/SET1", 1) == "", "a buffer for the terminator alone is left empty");
    CHECK(fitPath("/GAMES/ARCADE/SET1", 0) == "<untouched>", "and one without a size is not written to");

    // Nothing to fit
    CHECK(fitPath("", 18) == "", "an empty path is an empty text");
    CHECK(fitPath(nullptr, 18) == "", "and so is no path at all");

    // Without a buffer there is nothing to write to. The call has to come
    // back; a write through the null pointer ends the test.
    fitPathTail("/GAMES", nullptr, 18);

    // Every size against paths of every depth: the text fits, a path that
    // fits is unchanged, and whatever is cut is the end of the path behind
    // the dots, the longest one that starts at a boundary
    const char *paths[] = {"/", "/A", "/GAMES", "/GAMES/ARCADE", "/GAMES/ARCADE/SET1", "/LOGS/2024/11/21/BOOT.LOG",
                           "/LONGNAME.DIR/SECOND.DIR/THIRDDIR.EXT/FOURTH.DIR", "NOSLASH", "/TRAILING/"};
    bool fits = true, whole = true, tail = true, longest = true;
    for (const char *path : paths)
    {
        const std::string full = path;
        for (size_t size = 1; size <= 60; size++)
        {
            const std::string text = fitPath(path, size);
            const size_t room = size - 1;

            fits = fits && text.size() <= room;
            if (full.size() <= room)
            {
                whole = whole && text == full;
                continue;
            }

            const bool dots = room > 3;
            const std::string kept = dots ? text.substr(text.size() < 3 ? text.size() : 3) : text;
            tail = tail && (!dots || text.compare(0, 3, "...") == 0);
            tail = tail && kept.size() <= full.size() && full.compare(full.size() - kept.size(), kept.size(), kept) == 0;

            // The longest end that fits and starts at a slash which leads
            // somewhere, looked for from the other side; without one, as
            // much of the path as there is room for
            const size_t most = dots ? room - 3 : room;
            size_t expected = most;
            for (size_t n = 2; dots && n <= most; n++)
            {
                if (full[full.size() - n] == '/')
                {
                    expected = n;
                }
            }
            longest = longest && kept.size() == expected;
        }
    }
    CHECK(fits, "at every size from 1 to 60 the text fits the buffer");
    CHECK(whole, "a path that fits comes back unchanged");
    CHECK(tail, "a path that does not is the dots and an end of the path, or that end alone where the dots have no room");
    CHECK(longest, "and that end is the longest one from a boundary, or fills the room when there is none");
}

// The copy a menu or a footer keeps of each string it is given. A string keeps
// the index it has in the array; what has no text there gives no copy. A menu
// keeps an empty string as an item with an empty label, a footer does not.
static void testCopyStringAt()
{
    printf("copyStringAt\n");

    char text[] = "Delta";
    const char *strings[] = {"Alpha", nullptr, "", text};
    char *stale = text; // What a copy points to before a call; never a result
    char *copy = stale;

    CHECK(copyStringAt(strings, 0, false, true, copy) && copy != nullptr && strcmp(copy, "Alpha") == 0, "the string at an index is copied");
    CHECK(copy != strings[0], "into a block of its own");
    free(copy);

    copy = stale;
    CHECK(copyStringAt(strings, 3, false, true, copy) && copy != nullptr && copy != text && strcmp(copy, "Delta") == 0, "each index gives its own string");
    text[0] = 'X';
    CHECK(strcmp(copy, "Delta") == 0, "and a later change of the string does not reach the copy");
    text[0] = 'D';

    // A string that points into a copy made before, as a label taken from
    // the footer does: it is read before that copy is freed
    const char *fromCopy[] = {copy + 2};
    char *second = stale;
    CHECK(copyStringAt(fromCopy, 0, false, true, second) && second != nullptr && second != copy + 2, "a part of an earlier copy is copied like any string");
    free(copy);
    CHECK(second != nullptr && strcmp(second, "lta") == 0, "and outlives the copy it was taken from");
    free(second);

    copy = stale;
    CHECK(copyStringAt(strings, 1, false, true, copy) && copy == nullptr, "a null entry gives a null copy and is not a failure");
    copy = stale;
    CHECK(copyStringAt(strings, 1, false, false, copy) && copy == nullptr, "whether or not empty strings are kept");

    copy = stale;
    CHECK(copyStringAt(strings, 2, false, true, copy) && copy != nullptr && copy != strings[2] && copy[0] == '\0', "an empty string is copied where empty strings are kept");
    free(copy);
    copy = stale;
    CHECK(copyStringAt(strings, 2, false, false, copy) && copy == nullptr, "and gives a null copy where they are not");

    // Flash strings are read with the flash functions, under the same rules
    const __FlashStringHelper *flash[] = {F("One"), nullptr, F(""), F("Four")};
    copy = stale;
    CHECK(copyStringAt(flash, 3, true, false, copy) && copy != nullptr && strcmp(copy, "Four") == 0, "a flash string is copied the same way");
    CHECK(copy != (const char *)flash[3], "into a block of its own");
    free(copy);
    copy = stale;
    CHECK(copyStringAt(flash, 1, true, true, copy) && copy == nullptr, "a null flash entry gives a null copy");
    copy = stale;
    CHECK(copyStringAt(flash, 2, true, true, copy) && copy != nullptr && copy[0] == '\0', "an empty flash string is copied where empty strings are kept");
    free(copy);
    copy = stale;
    CHECK(copyStringAt(flash, 2, true, false, copy) && copy == nullptr, "and gives a null copy where they are not");
}

// The release of the list a menu keeps of its items and a footer of its
// labels: each text and then the list, every one a block from malloc(). A
// free() of anything else, or a read of a slot it has no business with, ends
// the test, as does a double free under SANITIZE=1.
static void testFreeStringList()
{
    printf("freeStringList\n");

    const char *strings[] = {"Alpha", nullptr, ""};
    char outside[] = "Delta"; // Not from malloc(): a free() of it ends the test
    char **list = (char **)malloc(4 * sizeof(char *));
    CHECK(list != nullptr, "a list of four slots is allocated for the test");
    if (list == nullptr)
    {
        return;
    }
    for (uint8_t i = 0; i < 3; i++)
    {
        copyStringAt(strings, i, false, true, list[i]);
    }
    list[3] = outside;

    freeStringList(list, 3);
    CHECK(strcmp(outside, "Delta") == 0, "the texts of the slots it is given, a slot without text among them, and the list are freed, and the slot past them is left alone");

    list = (char **)malloc(sizeof(char *));
    CHECK(list != nullptr, "a list of one slot is allocated for the test");
    if (list == nullptr)
    {
        return;
    }
    list[0] = outside;
    freeStringList(list, 0);
    CHECK(strcmp(outside, "Delta") == 0, "a list without texts frees only itself");

    list = nullptr;
    freeStringList(list, 3);
    CHECK(list == nullptr, "no list frees nothing and reads no slot, whatever the count");
}

// The copy a screen keeps of its title and of the text of a notification: a
// text in RAM or in flash, read where it lies into one block of its own
static void testCopyText()
{
    printf("copyText\n");

    char text[] = "Saved";
    char *stale = text; // What a copy points to before a call; never a result
    char *copy = stale;

    CHECK(copyText(text, false, false, copy) && copy != nullptr && copy != text && strcmp(copy, "Saved") == 0, "a text in RAM is copied into a block of its own");
    text[0] = 'X';
    CHECK(strcmp(copy, "Saved") == 0, "and a later change of the text does not reach the copy");
    text[0] = 'S';

    char *part = stale;
    CHECK(copyText(copy + 2, false, false, part) && part != nullptr && strcmp(part, "ved") == 0, "a part of an earlier copy is copied like any text");
    free(copy);
    CHECK(strcmp(part, "ved") == 0, "and outlives the copy it was taken from, which a title set from getTitle() + 2 needs");
    free(part);

    const char *flash = (const char *)F("File saved");
    copy = stale;
    CHECK(copyText(flash, true, false, copy) && copy != nullptr && copy != flash && strcmp(copy, "File saved") == 0, "a text in flash is copied straight into its block, with the flash functions");
    free(copy);

    copy = stale;
    CHECK(copyText(nullptr, false, true, copy) && copy == nullptr, "no text gives a null copy and is not a failure");
    copy = stale;
    CHECK(copyText(nullptr, true, false, copy) && copy == nullptr, "nor in flash");
    copy = stale;
    CHECK(copyText("", false, true, copy) && copy != nullptr && copy[0] == '\0', "an empty text is copied where empty texts are kept, as a notification keeps one");
    free(copy);
    copy = stale;
    CHECK(copyText("", false, false, copy) && copy == nullptr, "and gives a null copy where they are not, as a title does");
    copy = stale;
    CHECK(copyText((const char *)F(""), true, true, copy) && copy != nullptr && copy[0] == '\0', "the same holds for an empty text in flash");
    free(copy);
    copy = stale;
    CHECK(copyText((const char *)F(""), true, false, copy) && copy == nullptr, "where empty texts are kept and where they are not");
}

// The size the row of a file shows in a file browser: whole bytes below 1 KB,
// then whole kilobytes and whole megabytes, each rounded down and marked B, K
// or M, written into a buffer of the browser rather than into a String
static void testFormatFileSize()
{
    printf("formatFileSize\n");

    static const struct
    {
        uint32_t size;
        const char *text;
    } PINNED[] = {{0, "0B"}, {1, "1B"}, {600, "600B"}, {1023, "1023B"}, {1024, "1K"}, {2047, "1K"}, {2048, "2K"}, {1048575, "1023K"}, {1048576, "1M"}, {4294967295u, "4095M"}};

    bool pinned = true;
    for (const auto &item : PINNED)
    {
        char buffer[FILE_SIZE_TEXT_SIZE + 2];
        memset(buffer, '#', sizeof(buffer));
        formatFileSize(item.size, buffer);
        pinned = pinned && strcmp(buffer, item.text) == 0 && buffer[FILE_SIZE_TEXT_SIZE] == '#' && buffer[FILE_SIZE_TEXT_SIZE + 1] == '#';
    }
    CHECK(pinned, "0B, 1023B, 1K up to 1023K, 1M up to 4095M for the largest size: rounded down, and never more than FILE_SIZE_TEXT_SIZE bytes with the terminator");

    // The number the String of the browser was built from, and its mark,
    // around every boundary of a unit and over the first 3000 sizes
    bool asBefore = true;
    std::vector<uint32_t> sizes;
    for (uint32_t size = 0; size < 3000; size++)
    {
        sizes.push_back(size);
    }
    for (uint32_t unit : {1024ul, 1048576ul})
    {
        for (uint64_t boundary = unit; boundary <= 4294967296ull; boundary *= 2)
        {
            sizes.push_back((uint32_t)(boundary - 1));
            if (boundary <= 4294967295ull)
            {
                sizes.push_back((uint32_t)boundary);
            }
        }
    }
    for (uint32_t size : sizes)
    {
        char expected[16];
        if (size < 1024)
        {
            snprintf(expected, sizeof(expected), "%luB", (unsigned long)size);
        }
        else if (size < 1048576ul)
        {
            snprintf(expected, sizeof(expected), "%luK", (unsigned long)(size / 1024));
        }
        else
        {
            snprintf(expected, sizeof(expected), "%luM", (unsigned long)(size / 1048576ul));
        }

        char buffer[FILE_SIZE_TEXT_SIZE];
        formatFileSize(size, buffer);
        asBefore = asBefore && strcmp(buffer, expected) == 0;
    }
    CHECK(asBefore, "every size is the number and the mark the row showed before, around each boundary of a unit");
}

// What a row shows of a text that has to fit a width: the title in a header,
// a label in a footer or in a button, an item in a menu row. A text that is
// too long ends in "..." rather than being cut in the middle of a word
// without a sign.
static void testTextFit()
{
    printf("textFit\n");

    TextFit fit = textFit(5, 60, 6);
    CHECK(fit.length == 5 && fit.dots == 0, "a text that fits is shown whole");
    fit = textFit(10, 60, 6);
    CHECK(fit.length == 10 && fit.dots == 0, "also when it fills the width to the pixel");
    fit = textFit(0, 60, 6);
    CHECK(fit.length == 0 && fit.dots == 0, "an empty text shows nothing and is not cut");
    fit = textFit(0, 0, 6);
    CHECK(fit.length == 0 && fit.dots == 0, "not even in no width at all");

    // Ten characters of room: seven of the text, then the dots
    fit = textFit(11, 60, 6);
    CHECK(fit.length == 7 && fit.dots == 3, "a text one character too long loses four characters to three dots");
    fit = textFit(200, 60, 6);
    CHECK(fit.length == 7 && fit.dots == 3, "however long it is");
    fit = textFit(11, 65, 6);
    CHECK(fit.length == 7 && fit.dots == 3, "pixels that do not make up a character hold none");
    fit = textFit(10, 59, 6);
    CHECK(fit.length == 6 && fit.dots == 3, "a text is cut as soon as it is a pixel too wide");

    // The dots need three characters of room
    fit = textFit(20, 24, 6);
    CHECK(fit.length == 1 && fit.dots == 3, "with room for four characters, one is left of the text");
    fit = textFit(20, 18, 6);
    CHECK(fit.length == 0 && fit.dots == 3, "with room for three, the dots stand alone");
    fit = textFit(20, 17, 6);
    CHECK(fit.length == 0 && fit.dots == 0, "with room for two, nothing is shown");
    fit = textFit(20, 6, 6);
    CHECK(fit.length == 0 && fit.dots == 0, "nor with room for one");
    fit = textFit(20, 0, 6);
    CHECK(fit.length == 0 && fit.dots == 0, "nor with none");
    fit = textFit(2, 17, 6);
    CHECK(fit.length == 2 && fit.dots == 0, "a text of two characters still fits where the dots would not");

    // The other text sizes
    fit = textFit(30, 320, 12);
    CHECK(fit.length == 23 && fit.dots == 3, "characters 12 pixels wide: 26 fit 320 pixels, 23 of them from the text");
    fit = textFit(26, 320, 12);
    CHECK(fit.length == 26 && fit.dots == 0, "and a text of 26 fits");
    fit = textFit(30, 316, 18);
    CHECK(fit.length == 14 && fit.dots == 3, "characters 18 pixels wide: 17 fit 316 pixels");

    // Without a character width there is nothing to measure with
    fit = textFit(20, 10, 0);
    CHECK(fit.length == 20 && fit.dots == 0, "a character width of 0 cuts nothing");

    // Texts whose width passes 16 bits: taken as a 16-bit product it would
    // come back small and look as if it fitted
    fit = textFit(10923, 100, 6);
    CHECK(fit.length == 13 && fit.dots == 3, "10923 characters of 6 pixels, 65538 pixels, do not fit 100 pixels: 16 characters do, 13 of the text");
    fit = textFit(65535, 316, 255);
    CHECK(fit.length == 0 && fit.dots == 0, "65535 characters of 255 pixels do not fit 316 pixels, which hold one of them");
    fit = textFit(257, 65535, 255);
    CHECK(fit.length == 257 && fit.dots == 0, "257 characters of 255 pixels fit 65535 pixels exactly");

    // What is shown always fits, and nothing is cut that would have fitted
    bool shownFits = true, cutOnlyWhenNeeded = true, dotsWhereverCut = true;
    // Lengths up to 90, and some whose width passes 16 bits
    std::vector<uint16_t> lengths;
    for (uint16_t length = 0; length <= 90; length++)
    {
        lengths.push_back(length);
    }
    for (uint16_t length : {10922, 10923, 21846, 32768, 65535})
    {
        lengths.push_back(length);
    }
    for (uint8_t charWidth = 6; charWidth <= 18; charWidth = (uint8_t)(charWidth + 6))
    {
        for (uint16_t width = 0; width <= 500; width++)
        {
            for (uint16_t length : lengths)
            {
                fit = textFit(length, width, charWidth);
                const uint16_t shown = (uint16_t)(fit.length + fit.dots);
                const bool whole = fit.length == length && fit.dots == 0;
                if ((uint32_t)shown * charWidth > width) shownFits = false;
                if (((uint32_t)length * charWidth <= width) != whole && length > 0) cutOnlyWhenNeeded = false;
                if (!whole && fit.dots == 0 && shown != 0) dotsWhereverCut = false;
            }
        }
    }
    CHECK(shownFits, "what is shown never takes more than the width");
    CHECK(cutOnlyWhenNeeded, "a text is cut exactly when it does not fit");
    CHECK(dotsWhereverCut, "and a text that is cut either ends in the dots or is not shown");
}

// The window of a row of buttons, slid to show the buttons at the end that
// cannot be selected
static void testButtonWindowOf()
{
    printf("buttonWindowOf\n");

    // Six buttons, the last of them disabled, as in SimpleButtonScreen
    ListWindow window = buttonWindowOf(2, 4, 6, 3, 4);
    CHECK(window.firstIndex == 3 && window.itemCount == 3 && window.hasBefore && !window.hasAfter, "three cells with the last button that can be selected show the disabled one behind it");
    window = buttonWindowOf(3, 4, 6, 2, 4);
    CHECK(window.firstIndex == 4 && window.itemCount == 2 && window.hasBefore && !window.hasAfter, "and so do two");
    window = buttonWindowOf(0, 4, 6, 1, 4);
    CHECK(window.firstIndex == 4 && window.itemCount == 1 && window.hasBefore && !window.hasAfter, "one cell keeps the selected button and has no mark for a button after it that cannot be selected");
    window = buttonWindowOf(0, 1, 6, 3, 4);
    CHECK(window.firstIndex == 0 && window.hasAfter, "a window with a button after it that can be selected is that of listWindowOf()");
    window = buttonWindowOf(0, 2, 6, 3, 2);
    CHECK(window.firstIndex == 2 && window.itemCount == 3 && !window.hasAfter, "with the selected button the last that can be selected, the window slides as far as it stays in it");

    bool asRule = true;
    for (uint8_t count = 0; count <= 10; count++)
    {
        for (uint8_t visible = 0; visible <= 11; visible++)
        {
            for (uint8_t start = 0; start <= 10; start++)
            {
                for (uint8_t index = 0; index < 11; index++)
                {
                    for (uint8_t last = 0; last < 11; last++)
                    {
                        const ListWindow plain = listWindowOf(start, index, count, visible);
                        const ListWindow slid = buttonWindowOf(start, index, count, visible, last);
                        const uint8_t selected = (count == 0) ? 0 : ((index < count) ? index : (uint8_t)(count - 1u));
                        const bool beyond = last >= plain.firstIndex + plain.itemCount && last < count;
                        if (!plain.hasAfter || beyond)
                        {
                            asRule = asRule && slid.firstIndex == plain.firstIndex && slid.itemCount == plain.itemCount && slid.hasBefore == plain.hasBefore && slid.hasAfter == plain.hasAfter;
                        }
                        else
                        {
                            asRule = asRule && slid.itemCount == plain.itemCount && slid.firstIndex >= plain.firstIndex && slid.firstIndex <= selected &&
                                     selected < slid.firstIndex + slid.itemCount && !slid.hasAfter && slid.hasBefore == (slid.firstIndex > 0) &&
                                     (slid.firstIndex + slid.itemCount == count || slid.firstIndex == selected);
                        }
                    }
                }
            }
        }
    }
    CHECK(asRule, "for every list up to 10 buttons it is the window of listWindowOf() where a button after that can be selected, and otherwise slid towards the end as far as the selected button stays in it, without a mark for what lies beyond");
}

// The width a value takes at the right of a menu row beside its label
static void testRowValueWidth()
{
    printf("rowValueWidth\n");

    CHECK(rowValueWidth(203, 84, 24) == 24 && rowValueWidth(108, 60, 48) == 48, "a value that fits beside the label takes what it needs, also to the last pixel");
    CHECK(rowValueWidth(203, 84, 180) == 119, "a value too wide for it takes what the label leaves: here the label keeps its 84 pixels, less than half of 203");
    CHECK(rowValueWidth(200, 160, 180) == 100 && rowValueWidth(201, 200, 200) == 101, "a long label keeps half the room, rounded down, and the value takes the rest");
    CHECK(rowValueWidth(200, 160, 60) == 60, "a value narrower than its half is shown whole, and the label is cut instead");
    CHECK(rowValueWidth(200, 0, 300) == 200, "beside an empty label the value takes the room");
    CHECK(rowValueWidth(0, 30, 30) == 0 && rowValueWidth(1, 30, 30) == 1, "a room of 0 leaves the value nothing");
    CHECK(rowValueWidth(65535, 65535, 65535) == 32768, "widths near 16 bits do not wrap");

    bool asRule = true;
    for (uint16_t room = 0; room <= 64; room++)
    {
        for (uint16_t label = 0; label <= 80; label++)
        {
            for (uint16_t value = 0; value <= 80; value++)
            {
                const uint16_t width = rowValueWidth(room, label, value);
                const uint16_t keeps = (label < room / 2) ? label : (uint16_t)(room / 2);
                const bool both = label + value <= room;
                asRule = asRule && width <= value && (both ? width == value : (width + keeps <= room && (width == value || width + keeps == room)));
            }
        }
    }
    CHECK(asRule, "for every room up to 64 and widths up to 80 the value never takes more than it needs, all of it where both fit, and otherwise leaves the label its width up to half the room and takes all that is left up to its own width");
}

// The lines a text is wrapped to, each with the dots it ends in
static std::vector<std::string> wrapOf(const char *text, uint16_t columns, uint8_t maxLines)
{
    std::vector<std::string> lines;
    const uint8_t count = wrappedLineCount(text, columns, maxLines);

    for (uint8_t i = 0; i < count; i++)
    {
        const WrappedLine line = wrappedLine(text, columns, maxLines, i);
        lines.push_back(std::string(text + line.start, line.length) + std::string(line.dots, '.'));
    }

    return lines;
}

static bool sameLines(const std::vector<std::string> &lines, const std::vector<std::string> &expected)
{
    return lines == expected;
}

// A dialog shows its whole message. The band it is drawn in has as many rows
// as the message takes at the width of the panel, so the message is wrapped
// where it is drawn, from the text itself and without a copy: where does a
// line start, how long is it, and is the text cut on it.
static void testWrappedLine()
{
    printf("wrappedLine\n");

    const char *reset = "Reset all settings to defaults?";

    // Breaks at spaces
    CHECK(sameLines(wrapOf(reset, 17, 9), {"Reset all", "settings to", "defaults?"}), "a text breaks at the last space a line has room up to");
    CHECK(wrappedLineCount(reset, 17, 9) == 3, "and takes as many lines as that makes");
    CHECK(sameLines(wrapOf(reset, 40, 9), {reset}), "a text that fits a line is one line");
    WrappedLine line = wrappedLine(reset, 17, 9, 1);
    CHECK(line.start == 10 && line.length == 11 && line.dots == 0, "a line says where it starts in the text and how long it is");
    CHECK(sameLines(wrapOf("aa   bbbb", 6, 9), {"aa", "bbbb"}), "all the spaces at a break go with it");
    CHECK(sameLines(wrapOf("a  b c", 10, 9), {"a  b c"}), "spaces inside a line stay");
    CHECK(sameLines(wrapOf("  ab cd", 5, 9), {"  ab", "cd"}), "and so do those a text starts with");

    // Exact fits
    CHECK(sameLines(wrapOf(reset, 21, 9), {"Reset all settings to", "defaults?"}), "words that fill a line to its last column stay on it");
    CHECK(sameLines(wrapOf("abcdef", 6, 9), {"abcdef"}), "a word as long as a line is one line");
    CHECK(sameLines(wrapOf("abc def", 7, 9), {"abc def"}), "two words that fill the line are one line");
    CHECK(sameLines(wrapOf("abc def", 6, 9), {"abc", "def"}), "a column less, and the second word moves down");

    // Words longer than a line
    CHECK(sameLines(wrapOf("abcdefgh", 3, 9), {"abc", "def", "gh"}), "a word longer than a line is split at the end of each line");
    CHECK(sameLines(wrapOf("ab cdefghij", 5, 9), {"ab", "cdefg", "hij"}), "a long word starts on a line of its own before it is split");
    CHECK(sameLines(wrapOf("abcdef gh", 3, 9), {"abc", "def", "gh"}), "a space behind a split word starts no line");

    // Line feeds
    CHECK(sameLines(wrapOf("one\ntwo", 10, 9), {"one", "two"}), "a line feed ends a line");
    CHECK(sameLines(wrapOf("one\n\ntwo", 10, 9), {"one", "", "two"}), "two of them leave an empty line between");
    CHECK(sameLines(wrapOf("one\n", 10, 9), {"one"}), "a line feed that ends the text starts no line");
    CHECK(sameLines(wrapOf("one\n\n", 10, 9), {"one", ""}), "a second one there is an empty line");
    CHECK(sameLines(wrapOf("\none", 10, 9), {"", "one"}), "a text can start with an empty line");
    CHECK(sameLines(wrapOf("abc\ndef", 3, 9), {"abc", "def"}), "a line feed behind a full line ends that line, not an empty one");
    CHECK(sameLines(wrapOf("abc \ndef", 3, 9), {"abc", "def"}), "nor does one behind the spaces of a break");
    line = wrappedLine("one\ntwo", 10, 9, 1);
    CHECK(line.start == 4 && line.length == 3, "the line behind a line feed starts behind it");

    // Trailing spaces
    CHECK(sameLines(wrapOf("abc   ", 3, 9), {"abc"}), "spaces that end the text behind a full line start no line");
    CHECK(sameLines(wrapOf("abc   ", 10, 9), {"abc   "}), "on a line with room they stay, as a text on one line always had them");

    // Nothing to show, nowhere to show it
    CHECK(wrappedLineCount("", 10, 9) == 0, "an empty text takes no line");
    line = wrappedLine("", 10, 9, 0);
    CHECK(line.length == 0 && line.dots == 0, "its first line shows nothing");
    CHECK(wrappedLineCount(nullptr, 10, 9) == 0, "no text takes no line");
    line = wrappedLine(reset, 0, 9, 0);
    CHECK(wrappedLineCount(reset, 0, 9) == 0 && line.length == 0 && line.dots == 0, "without a column there is no line, and nothing on it");
    CHECK(wrappedLineCount(reset, 17, 0) == 0, "nor where no line is allowed");
    CHECK(sameLines(wrapOf("ab c", 1, 9), {"a", "b", "c"}), "one column: a character a line, and none for a space");

    // More lines than allowed
    CHECK(wrappedLineCount(reset, 17, 2) == 2, "a text never takes more lines than allowed");
    CHECK(sameLines(wrapOf(reset, 17, 2), {"Reset all", "settings to de..."}), "the last line allowed ends in the dots, with as much text as leaves them room");
    line = wrappedLine(reset, 17, 2, 1);
    CHECK(line.start == 10 && line.length == 14 && line.dots == 3, "it says that the text is cut, and how much of it is left to show");
    CHECK(sameLines(wrapOf(reset, 17, 3), {"Reset all", "settings to", "defaults?"}), "a text that just fits the lines allowed is not cut");
    const TextFit fit = textFit(31, 17 * 6, 6);
    line = wrappedLine(reset, 17, 1, 0);
    CHECK(sameLines(wrapOf(reset, 17, 1), {"Reset all sett..."}) && line.length == fit.length && line.dots == fit.dots, "on one line it is cut as textFit() cuts it");
    CHECK(sameLines(wrapOf("one\ntwo", 10, 1), {"one..."}), "a text cut at a line feed has the dots behind that line");
    CHECK(sameLines(wrapOf("abcd efgh ijkl", 8, 1), {"abcd..."}), "the dots follow the text, not a space");
    CHECK(sameLines(wrapOf("abcdef", 3, 1), {"..."}), "with room for three characters the dots stand alone");
    CHECK(sameLines(wrapOf("abcdef", 2, 2), {"ab", "cd"}), "with room for fewer there are no dots, and the lines show what fits");
    line = wrappedLine(reset, 17, 9, 3);
    CHECK(line.length == 0 && line.dots == 0, "a line the text does not have shows nothing");
    line = wrappedLine(reset, 17, 2, 2);
    CHECK(line.length == 0 && line.dots == 0, "nor does one past the last line allowed");
    CHECK(wrappedLineCount("abcdefghijkl", 1, 255) == 12, "the most lines there can be is 255");

    // 16-bit lengths: 6000 words of 9 characters, 60000 characters with the
    // space behind each. An index into that text is past 32767 for half of it.
    std::string longText;
    for (int i = 0; i < 6000; i++)
    {
        longText += "abcdefghi ";
    }
    CHECK(wrappedLineCount(longText.c_str(), 300, 255) == 200, "60000 characters at 30 words a line are 200 lines");
    line = wrappedLine(longText.c_str(), 300, 255, 110);
    CHECK(line.start == 33000 && line.length == 299 && line.dots == 0, "line 110 starts at character 33000");
    line = wrappedLine(longText.c_str(), 300, 255, 199);
    CHECK(line.start == 59700 && line.length == 300 && line.dots == 0, "and the last one at 59700, which has room for the space the text ends in");
    line = wrappedLine(longText.c_str(), 300, 150, 149);
    CHECK(line.start == 44700 && line.length == 297 && line.dots == 3, "cut at line 149, it ends in the dots there");
    CHECK(wrappedLineCount(longText.c_str(), 65535, 255) == 1, "65535 columns hold all of it");
    line = wrappedLine(longText.c_str(), 65535, 255, 0);
    CHECK(line.start == 0 && line.length == 60000 && line.dots == 0, "as one line of 60000 characters");
    const std::string longWord(40000, 'x');
    line = wrappedLine(longWord.c_str(), 30000, 255, 1);
    CHECK(line.start == 30000 && line.length == 10000, "a word of 40000 characters is split at column 30000");

    // At every width, the lines follow each other through the text, and all
    // that lies between two of them is spaces and line feeds
    bool fits = true, inOrder = true, onlyBreaksSkipped = true, shownWhole = true, cutHasDots = true;
    const char *const texts[] = {"Reset all settings to defaults?", "a bb ccc dddd eeeee ffffff ggggggg", "one\ntwo three\n\nfour", "supercalifragilistic word",
                                 "  two  spaces  between  words  ", "x", "tail \n", "The quick brown fox jumps over the lazy dog, twice over."};
    for (const char *text : texts)
    {
        const uint16_t textLength = (uint16_t)strlen(text);
        for (uint16_t columns = 1; columns <= 60; columns++)
        {
            const uint8_t all = wrappedLineCount(text, columns, 255);
            uint16_t position = 0;
            for (uint8_t i = 0; i < all; i++)
            {
                line = wrappedLine(text, columns, 255, i);
                if (line.length > columns || line.dots != 0) fits = false;
                if (line.start < position) inOrder = false;
                for (uint16_t skipped = position; skipped < line.start; skipped++)
                {
                    if (text[skipped] != ' ' && text[skipped] != '\n') onlyBreaksSkipped = false;
                }
                position = (uint16_t)(line.start + line.length);
            }
            for (uint16_t skipped = position; skipped < textLength; skipped++)
            {
                if (text[skipped] != ' ' && text[skipped] != '\n') shownWhole = false;
            }

            // One line fewer than it takes: the last one is cut, within its columns
            if (all > 1 && columns >= 3)
            {
                line = wrappedLine(text, columns, (uint8_t)(all - 1), (uint8_t)(all - 2));
                if (line.dots != 3 || (uint16_t)(line.length + line.dots) > columns) cutHasDots = false;
            }
        }
    }
    CHECK(fits, "no line is wider than the columns");
    CHECK(inOrder, "the lines follow each other through the text");
    CHECK(onlyBreaksSkipped, "between two lines there are only spaces and line feeds");
    CHECK(shownWhole, "a text that is not cut is shown to its last character");
    CHECK(cutHasDots, "a text that is cut says so on its last line, within the columns");

    // A line end of CR LF, as a text from a file or a terminal has it: the
    // display draws no column for the carriage return
    bool asLineFeed = true;
    static const char *const PAIRS[][2] = {{"one\r\ntwo", "one\ntwo"}, {"one\r\n", "one\n"}, {"a\r\n\r\nb", "a\n\nb"}, {"aaaa bbbb   \r\ncc", "aaaa bbbb   \ncc"}};
    for (const auto &pair : PAIRS)
    {
        for (uint16_t columns = 1; columns <= 12; columns++)
        {
            const uint8_t lines = wrappedLineCount(pair[0], columns, 20);
            asLineFeed = asLineFeed && lines == wrappedLineCount(pair[1], columns, 20);
            for (uint8_t i = 0; i < lines; i++)
            {
                const WrappedLine crlf = wrappedLine(pair[0], columns, 20, i);
                const WrappedLine lf = wrappedLine(pair[1], columns, 20, i);
                asLineFeed = asLineFeed && crlf.length == lf.length && crlf.dots == lf.dots &&
                             strncmp(pair[0] + crlf.start, pair[1] + lf.start, lf.length) == 0;
            }
        }
    }
    CHECK(asLineFeed, "a CR LF ends a line as a line feed alone does: the same lines with the same characters, also where the CR stands right behind a full line and behind the spaces of a break");
    line = wrappedLine("one\r\ntwo", 3, 5, 1);
    CHECK(wrappedLineCount("one\r\ntwo", 3, 5) == 2 && line.start == 5 && line.length == 3, "3 columns: one, then two, which starts behind the line feed; the carriage return was a line of its own");
    line = wrappedLine("one\r\ntwo\r\nthree", 10, 1, 0);
    CHECK(line.start == 0 && line.length == 3 && line.dots == 3, "the last line allowed ends before a CR LF and has the dots behind it");
    line = wrappedLine("a\rb", 10, 5, 0);
    CHECK(wrappedLineCount("a\rb", 10, 5) == 1 && line.length == 3, "a carriage return without a line feed stays a character of its line");
}

// The two labels of a confirmation stand at either end of one row. Labels
// that are together longer than the row were drawn across each other.
static void testLabelPairFit()
{
    printf("labelPairFit\n");

    LabelPair pair = labelPairFit(18, 6, 2);
    CHECK(pair.left == 6 && pair.right == 2, "two labels that fit the row keep their length");
    pair = labelPairFit(8, 6, 2);
    CHECK(pair.left == 6 && pair.right == 2, "also when they fill it to the last column");

    pair = labelPairFit(18, 6, 25);
    CHECK(pair.left == 6 && pair.right == 12, "a short left label keeps its length and the right one has the rest");
    pair = labelPairFit(18, 25, 6);
    CHECK(pair.left == 12 && pair.right == 6, "a short right label keeps its length and the left one has the rest");
    pair = labelPairFit(18, 30, 25);
    CHECK(pair.left == 9 && pair.right == 9, "two long labels have half the row each");
    pair = labelPairFit(17, 30, 25);
    CHECK(pair.left == 8 && pair.right == 9, "of an odd row the right one has the column more");
    pair = labelPairFit(18, 9, 10);
    CHECK(pair.left == 9 && pair.right == 9, "a label of exactly half the row counts as short");
    pair = labelPairFit(7, 6, 2);
    CHECK(pair.left == 5 && pair.right == 2, "a column short, the longer label gives it up");
    pair = labelPairFit(18, 0, 25);
    CHECK(pair.left == 0 && pair.right == 18, "a label alone has the whole row and no more");

    pair = labelPairFit(0, 6, 2);
    CHECK(pair.left == 0 && pair.right == 0, "a row without a column has room for neither");
    pair = labelPairFit(1, 6, 2);
    CHECK(pair.left == 0 && pair.right == 1, "a row of one column has room for one character");

    // Lengths whose sum passes 65535
    pair = labelPairFit(18, 40000, 40000);
    CHECK(pair.left == 9 && pair.right == 9, "two labels that together pass 65535 characters have half each");
    pair = labelPairFit(65535, 65535, 65535);
    CHECK(pair.left == 32767 && pair.right == 32768, "also in the widest row there is");

    bool withinRow = true, cutOnlyWhenNeeded = true, neverLonger = true, rowUsed = true;
    for (uint16_t columns = 0; columns <= 40; columns++)
    {
        for (uint16_t left = 0; left <= 45; left++)
        {
            for (uint16_t right = 0; right <= 45; right++)
            {
                pair = labelPairFit(columns, left, right);
                const bool together = (uint16_t)(left + right) <= columns;
                if ((uint16_t)(pair.left + pair.right) > columns) withinRow = false;
                if (together != (pair.left == left && pair.right == right)) cutOnlyWhenNeeded = false;
                if (pair.left > left || pair.right > right) neverLonger = false;
                if (!together && (uint16_t)(pair.left + pair.right) != columns) rowUsed = false;
            }
        }
    }
    CHECK(withinRow, "together the labels never have more than the row");
    CHECK(cutOnlyWhenNeeded, "a label is cut exactly when the two do not fit");
    CHECK(neverLonger, "and none has more characters than it is long");
    CHECK(rowUsed, "labels that are cut have the whole row between them");
}

// The texts hintTexts() writes for a set of hints, with '|' between them
static std::string hintsOf(UIHintSet hints, bool compact = false)
{
    char buffer[160];
    hintTexts(hints, compact, '|', buffer, sizeof(buffer));
    return buffer;
}

// A row of hints as ContentScreen draws it into a footer of size-1 text, in
// full or compact, through footerLabelSlot(). False when the row does not get
// into the buffer of the footer, when a hint is cut, or when one lies over
// the one before it or off the panel. `closest` takes the fewest pixels found
// between two hints.
static bool hintRowFits(UIHintSet hints, uint16_t panelWidth, bool compact, int32_t &closest)
{
    uint8_t wanted = 0;
    for (uint8_t hint = 0; hint < UI_HINT_COUNT; hint++)
    {
        if (hints & uiHintBit((UIHint)hint)) wanted++;
    }

    char text[UI_HINT_ROW_SIZE];
    const char *labels[UI_HINT_ROW_COUNT];
    const uint8_t count = hintTexts(hints, compact, '\0', text, sizeof(text));
    if (count != wanted || count > UI_HINT_ROW_COUNT)
    {
        return false;
    }

    const char *label = text;
    for (uint8_t i = 0; i < count; i++)
    {
        labels[i] = label;
        label += strlen(label) + 1;
    }

    int32_t previousEnd = 0;
    for (uint8_t i = 0; i < count; i++)
    {
        const DrawnLabel drawn = drawnLabel(footerLabelSlot(labels, count, i, panelWidth, 6), labels[i], 6);
        if (drawn.chars != strlen(labels[i]) || drawn.start < previousEnd || drawn.end > panelWidth)
        {
            return false;
        }
        if (i > 0 && drawn.start - previousEnd < closest)
        {
            closest = drawn.start - previousEnd;
        }
        previousEnd = drawn.end;
    }
    return true;
}

static void testHints()
{
    printf("control hints\n");

    // The vocabulary: one text for each hint, "[key] Verb"
    CHECK(hintsOf(uiHintBit(UI_HINT_BACK)) == "[M] Back", "the menu button leads back: [M] Back");
    CHECK(hintsOf(uiHintBit(UI_HINT_UP)) == "[M] Up", "the menu button goes to the folder above: [M] Up");
    CHECK(hintsOf(uiHintBit(UI_HINT_MOVE)) == "[^v] Move", "up and down move the selection: [^v] Move");
    CHECK(hintsOf(uiHintBit(UI_HINT_PAGE)) == "[^v] Page", "up and down turn the page: [^v] Page");
    CHECK(hintsOf(uiHintBit(UI_HINT_REREAD)) == "[^v] Retry", "up and down read the file again: [^v] Retry");
    CHECK(UI_HINT_REREAD == UI_HINT_PAGE + 1, "and it comes right behind [^v] Page, which it stands in place of");
    CHECK(hintsOf(uiHintBit(UI_HINT_SCROLL)) == "[<>] Scroll", "left and right scroll sideways: [<>] Scroll");
    CHECK(hintsOf(uiHintBit(UI_HINT_ENDS)) == "[<>] Ends", "left and right go to the first and the last page: [<>] Ends");
    CHECK(hintsOf(uiHintBit(UI_HINT_SELECT)) == "[S] Select", "the select button activates an item: [S] Select");
    CHECK(hintsOf(uiHintBit(UI_HINT_OPEN)) == "[S] Open", "the select button opens a file or a folder: [S] Open");
    CHECK(hintsOf(uiHintBit(UI_HINT_RETRY)) == "[S] Retry", "the select button reads the card again: [S] Retry");
    CHECK(hintsOf(uiHintBit(UI_HINT_AUTO)) == "[S] Auto", "the select button switches auto-paging: [S] Auto");
    CHECK(hintsOf(uiHintBit(UI_HINT_PAUSE)) == "[<] Pause", "left holds the timeout of a console page: [<] Pause");
    CHECK(hintsOf(uiHintBit(UI_HINT_NEXT)) == "[>] Next", "right turns a console page: [>] Next");
    CHECK(hintsOf(uiHintBit(UI_HINT_ANY)) == "[Any] Next", "any button turns a console page: [Any] Next");
    CHECK(UI_HINT_COUNT == 14 && sizeof(UIHintSet) * 8 >= UI_HINT_COUNT, "fourteen hints, and a set has a bit for each");

    bool shaped = true, compacted = true;
    for (uint8_t hint = 0; hint < UI_HINT_COUNT; hint++)
    {
        const std::string full = hintsOf(uiHintBit((UIHint)hint));
        const size_t close = full.find("] ");
        if (full.empty() || full[0] != '[' || close == std::string::npos || close < 2 ||
            close + 2 >= full.size() || full[close + 2] < 'A' || full[close + 2] > 'Z' ||
            full.find(' ') != close + 1 || full.find(' ', close + 2) != std::string::npos)
        {
            shaped = false;
            compacted = false;
        }
        else if (hintsOf(uiHintBit((UIHint)hint), true) != full.substr(0, close + 1) + full.substr(close + 2))
        {
            compacted = false;
        }
    }
    CHECK(shaped, "every hint is a key in brackets, one space and a verb that starts with a capital");
    CHECK(compacted, "the compact form of every hint is the same text without that space");
    CHECK(hintsOf(uiHintBit(UI_HINT_BACK), true) == "[M]Back" && hintsOf(uiHintBit(UI_HINT_ANY), true) == "[Any]Next",
          "compact: [M]Back, [Any]Next");

    // hintTexts(): a set comes out in the order of UIHint
    const UIHintSet backAndMove = (UIHintSet)(uiHintBit(UI_HINT_MOVE) | uiHintBit(UI_HINT_BACK));
    char buffer[32];
    memset(buffer, 'x', sizeof(buffer));
    CHECK(hintTexts(backAndMove, false, ' ', buffer, sizeof(buffer)) == 2 && strcmp(buffer, "[M] Back [^v] Move") == 0,
          "two hints with a space between them make one line, in the order of UIHint");
    memset(buffer, 'x', sizeof(buffer));
    CHECK(hintTexts(backAndMove, false, '\0', buffer, sizeof(buffer)) == 2 &&
              memcmp(buffer, "[M] Back\0[^v] Move\0x", 20) == 0,
          "with a terminator between them each is a text of its own, one behind the other");
    CHECK(hintTexts(backAndMove, true, ' ', buffer, sizeof(buffer)) == 2 && strcmp(buffer, "[M]Back [^v]Move") == 0,
          "compact, both lose the space behind the key and keep the one between them");
    CHECK(hintTexts(0, false, ' ', buffer, sizeof(buffer)) == 0 && buffer[0] == '\0', "no hint gives an empty text");
    CHECK(hintTexts(0xFFFF, false, '|', buffer, sizeof(buffer)) == 3 && strcmp(buffer, "[M] Back|[M] Up|[^v] Move") == 0,
          "hints the buffer has no room for are left out, whole");

    // Room: 8 and 9 characters, one between them and a terminator
    memset(buffer, 'x', sizeof(buffer));
    CHECK(hintTexts(backAndMove, false, ' ', buffer, 19) == 2 && buffer[18] == '\0' && buffer[19] == 'x',
          "19 characters hold \"[M] Back [^v] Move\" and its terminator, and nothing is written behind them");
    memset(buffer, 'x', sizeof(buffer));
    CHECK(hintTexts(backAndMove, false, ' ', buffer, 18) == 1 && strcmp(buffer, "[M] Back") == 0 && buffer[9] == 'x',
          "18 characters hold the first hint alone");
    CHECK(hintTexts(backAndMove, true, ' ', buffer, 18) == 2 && strcmp(buffer, "[M]Back [^v]Move") == 0,
          "compact, 18 characters hold both: the first one took 7");
    CHECK(hintTexts(backAndMove, true, ' ', buffer, 17) == 1 && strcmp(buffer, "[M]Back") == 0,
          "17 do not, although the two would fit: room is asked for the full text of the hint that is next");
    CHECK(hintTexts(backAndMove, false, ' ', buffer, 9) == 1 && hintTexts(backAndMove, false, ' ', buffer, 8) == 0 && buffer[0] == '\0',
          "9 characters hold \"[M] Back\", 8 hold no hint and an empty text");
    memset(buffer, 'x', sizeof(buffer));
    CHECK(hintTexts(backAndMove, false, ' ', buffer, 0) == 0 && buffer[0] == 'x' && hintTexts(backAndMove, false, ' ', nullptr, 32) == 0,
          "a buffer without a size is not written to, and none is no buffer");
    CHECK(hintsOf(0xFFFF).size() == sizeof(UI_HINT_TEXTS) - 1, "a set with every bit holds the fourteen hints and nothing else");

    // The menu button: back only where it leads back
    CHECK(hintsOf(backHint(true)) == "[M] Back", "a back screen is set: [M] Back");
    CHECK(backHint(false) == 0, "no back screen: the menu button is not advertised");

    // A menu: [S] Select for the selected item, [^v] Move where there is another one
    CHECK(hintsOf(menuHints(true, true, true, UI_HINT_SELECT)) == "[M] Back|[^v] Move|[S] Select", "a menu with a back screen: back, move, select");
    CHECK(hintsOf(menuHints(false, true, true, UI_HINT_SELECT)) == "[^v] Move|[S] Select", "a menu without a back screen: move and select, no back");
    CHECK(hintsOf(menuHints(true, false, true, UI_HINT_SELECT)) == "[M] Back|[S] Select", "a menu with one item that can be selected: nowhere to move to");
    CHECK(hintsOf(menuHints(false, true, false, UI_HINT_SELECT)) == "[^v] Move", "the selected item is disabled and another one is not: move alone");
    CHECK(hintsOf(menuHints(true, false, false, UI_HINT_SELECT)) == "[M] Back", "an empty menu with a back screen: back alone");
    CHECK(menuHints(false, false, false, UI_HINT_SELECT) == 0, "an empty menu without one: no control does anything, no hint");
    CHECK(hintsOf(menuHints(true, true, true, UI_HINT_OPEN)) == "[M] Back|[^v] Move|[S] Open", "a list whose items are opened says so");

    // A file browser, around the hints of its listing
    const UIHintSet listing = menuHints(true, true, true, UI_HINT_OPEN);
    const UIHintSet listingAlone = menuHints(false, true, true, UI_HINT_OPEN);
    CHECK(hintsOf(fileBrowserHints(false, false, true, listing)) == "[M] Back|[^v] Move|[S] Open", "browser, a folder listed: back, move, open");
    CHECK(hintsOf(fileBrowserHints(false, false, false, listingAlone)) == "[^v] Move|[S] Open", "browser without a back screen: move and open");
    CHECK(fileBrowserHints(true, false, true, listing) == 0 && fileBrowserHints(true, true, true, listing) == 0,
          "browser while the card is read: no button is polled, no hint");
    CHECK(hintsOf(fileBrowserHints(false, true, true, menuHints(true, false, false, UI_HINT_OPEN))) == "[M] Back|[S] Retry",
          "browser, the card could not be read: back and retry");
    CHECK(hintsOf(fileBrowserHints(false, true, false, 0)) == "[S] Retry", "the same without a back screen: retry alone");
    CHECK(hintsOf(fileBrowserHints(false, false, true, menuHints(true, false, false, UI_HINT_OPEN))) == "[M] Back",
          "browser, invalid root or out of memory, or an empty folder at the root: back alone");
    CHECK(fileBrowserHints(false, false, false, menuHints(false, false, false, UI_HINT_OPEN)) == 0,
          "the same without a back screen: no hint");
    CHECK(hintsOf(fileBrowserHints(false, false, false, listingAlone, true)) == "[M] Up|[^v] Move|[S] Open",
          "browser without a back screen in a folder with one above: up, move and open");
    CHECK(hintsOf(fileBrowserHints(false, true, false, 0, true)) == "[M] Up|[S] Retry", "and while the card could not be read: up and retry");
    CHECK(hintsOf(fileBrowserHints(false, false, true, listing, true)) == "[M] Back|[^v] Move|[S] Open",
          "with a back screen the menu button leads back, also where a folder is above");
    CHECK(fileBrowserHints(true, false, false, listingAlone, true) == 0, "while the card is read: no hint");

    // The text viewer
    CHECK(hintsOf(textViewerHints(true, true, true)) == "[M] Back|[^v] Page|[<>] Scroll|[S] Auto", "text viewer, pages and long lines: back, page, scroll, auto");
    CHECK(hintsOf(textViewerHints(false, true, true)) == "[^v] Page|[<>] Scroll|[S] Auto", "without a back screen: no back");
    CHECK(hintsOf(textViewerHints(true, false, true)) == "[M] Back|[<>] Scroll|[S] Auto", "a file of one page: no page hint");
    CHECK(hintsOf(textViewerHints(true, true, false)) == "[M] Back|[^v] Page|[S] Auto", "no line longer than the view: no scroll hint");
    CHECK(hintsOf(textViewerHints(false, false, false)) == "[S] Auto", "one short page and no back screen: the select button alone");
    CHECK(hintsOf(textViewerHints(true, true, false, true)) == "[M] Back|[^v] Retry|[S] Auto", "a file without a page, which up and down read again: [^v] Retry in place of the page hint");
    CHECK(hintsOf(textViewerHints(false, false, false, true)) == "[^v] Retry|[S] Auto", "also where no page is to be turned to, and without a back screen");
    CHECK(hintsOf(textViewerHints(true, true, true, true)) == "[M] Back|[^v] Retry|[S] Auto", "and no scroll hint: a file without a page has nothing to scroll");
    CHECK(textViewerHints(true, true, true, false) == textViewerHints(true, true, true), "the fourth argument is false unless given");

    // The hex viewer
    CHECK(hintsOf(binaryViewerHints(true, true)) == "[M] Back|[^v] Page|[<>] Ends", "hex viewer, several pages or an error: back, page, ends");
    CHECK(hintsOf(binaryViewerHints(false, true)) == "[^v] Page|[<>] Ends", "without a back screen: no back");
    CHECK(hintsOf(binaryViewerHints(true, false)) == "[M] Back", "a file of one page: back alone");
    CHECK(binaryViewerHints(false, false) == 0, "and without a back screen no hint");
    CHECK(hintsOf(binaryViewerHints(true, true, true)) == "[M] Back|[^v] Page|[<>] Ends|[S] Retry", "hex viewer with an error: the select button reads the file again, beside the directions");
    CHECK(hintsOf(binaryViewerHints(true, false, true)) == "[M] Back|[S] Retry", "an empty file: back and retry");
    CHECK(hintsOf(binaryViewerHints(false, false, true)) == "[S] Retry", "and without a back screen retry alone");
    CHECK(binaryViewerHints(true, true, false) == binaryViewerHints(true, true), "the third argument is false unless given");

    // A console page that waits to be turned
    CHECK(hintsOf(pagingHints(true, false, false)) == "[<] Pause|[>] Next", "timeout mode: left holds, right turns");
    CHECK(hintsOf(pagingHints(true, true, false)) == "[<] Pause|[>] Next", "timeout or button mode: the same two");
    CHECK(hintsOf(pagingHints(true, false, true)) == "[>] Next" && hintsOf(pagingHints(true, true, true)) == "[>] Next",
          "a held timeout: left does nothing more, right turns");
    CHECK(hintsOf(pagingHints(false, true, false)) == "[Any] Next" && hintsOf(pagingHints(false, true, true)) == "[Any] Next",
          "button mode: any button turns");
    CHECK(pagingHints(false, false, false) == 0, "a mode that listens to nothing has no page waiting and no hint");

    // Every row of hints a screen can show, in every state; the rows of the hex
    // viewer with the select button are measured on their own below
    std::vector<UIHintSet> rows;
    for (uint8_t flags = 0; flags < 8; flags++)
    {
        const bool back = (flags & 1) != 0, first = (flags & 2) != 0, second = (flags & 4) != 0;
        const UIHintSet browserListing = menuHints(back, first, second, UI_HINT_OPEN);
        rows.push_back(backHint(back));
        rows.push_back(menuHints(back, first, second, UI_HINT_SELECT));
        rows.push_back(fileBrowserHints(false, false, back, browserListing));
        rows.push_back(fileBrowserHints(false, true, back, browserListing));
        rows.push_back(fileBrowserHints(false, false, back, browserListing, true));
        rows.push_back(fileBrowserHints(false, true, back, browserListing, true));
        rows.push_back(fileBrowserHints(true, false, back, browserListing));
        rows.push_back(textViewerHints(back, first, second));
        rows.push_back(textViewerHints(back, first, second, true));
        rows.push_back(binaryViewerHints(back, first));
    }

    // From 240 pixels on, no hint is cut and none lies over its neighbor
    bool fits = true;
    int32_t closest240 = 0x7FFF, closest320 = 0x7FFF, closest480 = 0x7FFF, closestOther = 0x7FFF;
    for (uint16_t width = 240; width <= 480; width++)
    {
        for (size_t i = 0; i < rows.size(); i++)
        {
            int32_t &closest = (width == 240) ? closest240 : (width == 320) ? closest320 : (width == 480) ? closest480 : closestOther;
            if (!hintRowFits(rows[i], width, width < UI_HINT_FULL_WIDTH, closest))
            {
                fits = false;
            }
        }
    }
    CHECK(fits, "240 to 480 pixels: every row fits its footer, compact below UI_HINT_FULL_WIDTH and in full from there on");
    CHECK(closest240 == 6, "240 pixels, compact: the closest two hints of any of these rows are a character apart");
    CHECK(closest320 == 4, "320 pixels, in full: 4 pixels, between the same two labels of the text viewer as before");
    CHECK(closest480 == 36, "480 pixels, in full: 36 pixels");

    // The rows of the hex viewer with the select button. At their distances
    // on a footer of 240 pixels the four compact hints of its error state,
    // "[M]Back", "[^v]Page", "[<>]Ends" and "[S]Retry", would stand 48
    // pixels apart, as wide as the last three are, and touch; each fits a
    // quarter of the footer, so they take equal slots of 60 pixels instead.
    bool retryFits = true;
    int32_t retry240 = 0x7FFF, retry320 = 0x7FFF;
    for (uint8_t flags = 0; flags < 4; flags++)
    {
        const UIHintSet row = binaryViewerHints((flags & 1) != 0, (flags & 2) != 0, true);
        for (uint16_t width = 240; width <= 480; width++)
        {
            int32_t otherWidth = 0x7FFF;
            int32_t &closest = (width == 240) ? retry240 : (width == 320) ? retry320 : otherWidth;
            if (!hintRowFits(row, width, width < UI_HINT_FULL_WIDTH, closest))
            {
                retryFits = false;
            }
        }
    }
    CHECK(retryFits, "the rows of the hex viewer with [S] Retry fit every footer from 240 to 480 pixels as well");
    CHECK(retry240 == 12, "240 pixels, compact: its four hints of an error state take equal slots, the closest two 12 pixels apart");
    CHECK(retry320 == 10, "320 pixels, in full: 10 pixels between the closest two");

    int32_t ignored = 0x7FFF;
    bool fullFitsBelow = true;
    for (size_t i = 0; i < rows.size(); i++)
    {
        if (!hintRowFits(rows[i], UI_HINT_FULL_WIDTH - 1, false, ignored)) fullFitsBelow = false;
    }
    CHECK(!fullFitsBelow, "one pixel below UI_HINT_FULL_WIDTH a row in full would be cut: that is where the compact form starts");
    CHECK(hintRowFits(textViewerHints(true, true, true), 240, true, ignored) && !hintRowFits(textViewerHints(true, true, true), 239, true, ignored),
          "the four compact hints of the text viewer fit 240 pixels and are cut at 239");
    CHECK(hintRowFits(menuHints(true, true, true, UI_HINT_SELECT), 162, true, ignored) && !hintRowFits(menuHints(true, true, true, UI_HINT_SELECT), 161, true, ignored),
          "the three of a menu fit 162 pixels; a narrower footer cuts them to its slots, as it does any label");
}

// Whether a title of that length is drawn whole at a text size, the way
// ContentScreen draws it: centered in, and cut to, the part of the line that
// headerSplit() gives it
static bool titleIsWhole(uint16_t width, uint16_t titleLength, uint8_t size, uint8_t count, uint8_t perPage, uint8_t positionCharWidth)
{
    const uint8_t cell = (uint8_t)(6 * size);
    const HeaderSplit split = headerSplit(width, titleLength, cell, count, perPage, positionCharWidth);
    return (uint32_t)titleLength * cell <= split.titleWidth;
}

// The header line is the panel less 2 pixels at either end. A title is tried
// from the size the display has for it down to 1: from 3 in a header of 34
// pixels, from 2 in the 20 pixels of a short display, and at 1 alone on a
// small one. The position beside it is size 2, or 1 on a small display.
static void testHeaderTextSize()
{
    printf("headerTextSize\n");

    // 320 pixels, no position: 17 characters at size 3, 26 at size 2, 52 at size 1
    CHECK(headerTextSize(316, 12, 6, 3, 0, 0, 12) == 3, "320 pixels: \"File Browser\" is size 3");
    CHECK(headerTextSize(316, 17, 6, 3, 0, 0, 12) == 3, "17 characters fill the line at size 3");
    CHECK(headerTextSize(316, 18, 6, 3, 0, 0, 12) == 2, "\"Binary File Viewer\", 18 characters, is size 2");
    CHECK(headerTextSize(316, 26, 6, 3, 0, 0, 12) == 2, "26 characters fill the line at size 2");
    CHECK(headerTextSize(316, 27, 6, 3, 0, 0, 12) == 1, "27 are size 1");
    CHECK(headerTextSize(316, 52, 6, 3, 0, 0, 12) == 1 && titleIsWhole(316, 52, 1, 0, 0, 12), "52 characters fill the line at size 1");
    CHECK(headerTextSize(316, 53, 6, 3, 0, 0, 12) == 1 && !titleIsWhole(316, 53, 1, 0, 0, 12), "53 do not fit at any size: size 1, where they are cut");

    // 240 pixels: 13, 19 and 39 characters
    CHECK(headerTextSize(236, 13, 6, 3, 0, 0, 12) == 3 && headerTextSize(236, 14, 6, 3, 0, 0, 12) == 2, "240 pixels: 13 characters are size 3, 14 size 2");
    CHECK(headerTextSize(236, 16, 6, 3, 0, 0, 12) == 2, "\"Text File Viewer\" is size 2 there");
    CHECK(headerTextSize(236, 19, 6, 3, 0, 0, 12) == 2 && headerTextSize(236, 20, 6, 3, 0, 0, 12) == 1, "19 characters are size 2, 20 size 1");

    // 480 pixels: 26, 39 and 79 characters
    CHECK(headerTextSize(476, 26, 6, 3, 0, 0, 12) == 3 && headerTextSize(476, 27, 6, 3, 0, 0, 12) == 2, "480 pixels: 26 characters are size 3, 27 size 2");
    CHECK(headerTextSize(476, 18, 6, 3, 0, 0, 12) == 3 && headerTextSize(316, 18, 6, 3, 0, 0, 12) == 2, "the same title is size 3 on 480 pixels and size 2 on 320");

    // Displays whose largest size is not 3
    CHECK(headerTextSize(124, 20, 6, 1, 0, 0, 6) == 1 && headerTextSize(124, 4, 6, 1, 0, 0, 6) == 1, "a small panel has size 1 for a title of any length");
    CHECK(headerTextSize(316, 4, 6, 2, 0, 0, 12) == 2, "a short display starts at size 2 and does not use size 3");
    CHECK(headerTextSize(316, 26, 6, 2, 0, 0, 12) == 2 && headerTextSize(316, 27, 6, 2, 0, 0, 12) == 1, "320x170: 26 characters are size 2, 27 size 1");
    CHECK(headerTextSize(316, 20, 6, 2, 20, 4, 12) == 2 && headerTextSize(316, 21, 6, 2, 20, 4, 12) == 1, "and beside \"20/20\" 20 characters are size 2, 21 size 1");
    CHECK(headerTextSize(316, 4, 6, 0, 0, 0, 12) == 1, "no size at all is size 1");
    CHECK(headerTextSize(316, 0, 6, 3, 0, 0, 12) == 3, "an empty title is the largest size, where nothing is drawn");
    CHECK(headerTextSize(316, 30, 0, 3, 0, 0, 12) == 3, "characters without a width fit at the largest size");
    CHECK(headerTextSize(0, 5, 6, 3, 0, 0, 12) == 1, "a line of no width has size 1");

    // 320 pixels beside the position of 20 items, "20/20" at size 2: 60
    // pixels of room and 12 of gap leave 244
    CHECK(headerTextSize(316, 9, 6, 3, 20, 6, 12) == 3, "beside \"20/20\": 9 characters stay centered in the line at size 3");
    CHECK(headerTextSize(316, 13, 6, 3, 20, 6, 12) == 3, "13 characters fit the 244 pixels left of it at size 3");
    CHECK(headerTextSize(316, 14, 6, 3, 20, 6, 12) == 2, "14 do not: size 2");
    CHECK(headerTextSize(316, 20, 6, 3, 20, 6, 12) == 2 && headerTextSize(316, 21, 6, 3, 20, 6, 12) == 1, "20 characters are size 2 beside it, 21 size 1");
    CHECK(headerTextSize(316, 40, 6, 3, 20, 6, 12) == 1 && titleIsWhole(316, 40, 1, 20, 6, 12), "40 characters are whole at size 1");
    CHECK(headerTextSize(316, 41, 6, 3, 20, 6, 12) == 1 && !titleIsWhole(316, 41, 1, 20, 6, 12), "41 are cut at size 1");
    CHECK(headerTextSize(316, 17, 6, 3, 5, 6, 12) == 3, "a list that fits its page takes no room: 17 characters are size 3");

    // Widths past 8 and 16 bits
    CHECK(headerTextSize(65535, 255, 255, 3, 0, 0, 12) == 1, "a character of 255 pixels has no size 2 or 3 within 255 pixels a cell");
    CHECK(headerTextSize(316, 3641, 6, 3, 0, 0, 12) == 1 && headerTextSize(316, 65535, 6, 3, 0, 0, 12) == 1, "a title whose width is past 16 bits is too long at every size, not as short as the low bits say");

    // Every line up to 480 pixels: the size is the largest at which the title
    // is whole, and a size at which it is whole is never passed over
    bool largestThatFits = true;
    bool sameAsBefore = true;
    bool smallerOnlyWhenNeeded = true;
    static const uint8_t COUNTS[] = {0, 6, 9, 20, 100, 255};
    for (uint16_t width = 0; width <= 480; width++)
    {
        for (uint16_t titleLength = 0; titleLength <= 90; titleLength++)
        {
            for (uint8_t count : COUNTS)
            {
                for (uint8_t largest = 1; largest <= 3; largest++)
                {
                    const uint8_t positionCharWidth = (largest == 1) ? 6 : 12;
                    const uint8_t size = headerTextSize(width, titleLength, 6, largest, count, 5, positionCharWidth);
                    if (size < 1 || size > largest) largestThatFits = false;
                    if (size > 1 && !titleIsWhole(width, titleLength, size, count, 5, positionCharWidth)) largestThatFits = false;
                    for (uint8_t larger = (uint8_t)(size + 1); larger <= largest; larger++)
                    {
                        if (titleIsWhole(width, titleLength, larger, count, 5, positionCharWidth)) smallerOnlyWhenNeeded = false;
                    }
                    // A title that was whole at the largest size, the one
                    // size a header had, keeps that size
                    if (titleIsWhole(width, titleLength, largest, count, 5, positionCharWidth) && size != largest) sameAsBefore = false;
                }
            }
        }
    }
    CHECK(largestThatFits, "on every line up to 480 pixels the title is whole at the size chosen, unless that is size 1");
    CHECK(smallerOnlyWhenNeeded, "and it is not whole at any larger size the header has");
    CHECK(sameAsBefore, "a title that is whole at the largest size has the largest size");
}

static void testPathBaseName()
{
    printf("pathBaseName\n");

    CHECK(strcmp(pathBaseName("/LOGS/BOOT.LOG"), "BOOT.LOG") == 0, "the name behind the last slash");
    CHECK(strcmp(pathBaseName("/ROOT.TXT"), "ROOT.TXT") == 0 && strcmp(pathBaseName("A/B/C.BIN"), "C.BIN") == 0, "at any depth, with or without a slash in front");
    CHECK(strcmp(pathBaseName("NOTES.TXT"), "NOTES.TXT") == 0, "a path without a slash is the name");
    CHECK(pathBaseName("/LOGS/")[0] == '\0' && pathBaseName("/")[0] == '\0', "a path that ends in a slash has no file name");
    CHECK(pathBaseName("")[0] == '\0' && pathBaseName(nullptr)[0] == '\0', "nor has an empty or a null path");

    const char *path = "/LOGS/BOOT.LOG";
    CHECK(pathBaseName(path) == path + 6, "the name is the end of the path itself, not a copy");
}

// textWholeColumns() counts the columns of text whose glyph shows whole
static void testTextWholeColumns()
{
    printf("textWholeColumns\n");

    CHECK(textWholeColumns(318, 5, 1) == 52, "318 pixels behind a margin of 5 show 52 whole columns at size 1, where 318 / 6 counts 53");
    CHECK(textWholeColumns(478, 5, 1) == 79 && textWholeColumns(318, 5, 2) == 26, "79 on 478 pixels, and 26 at size 2 on 318");
    CHECK(textWholeColumns(9, 5, 1) == 0 && textWholeColumns(10, 5, 1) == 1, "a glyph of 5 pixels shows in the 5 pixels behind the margin, and not in 4");
    CHECK(textWholeColumns(4, 5, 1) == 0 && textWholeColumns(100, 5, 0) == 0, "a width inside the margin has no column, and neither has text of size 0");

    bool whole = true;
    for (uint16_t width = 0; width <= 500; width++)
    {
        for (uint8_t size = 1; size <= 4; size++)
        {
            const uint32_t columns = textWholeColumns(width, 5, size);
            const uint32_t cell = 6u * size;
            const bool lastFits = columns == 0 || 5u + columns * cell - size <= width;
            const bool nextDoesNot = 5u + (columns + 1u) * cell - size > width;
            whole = whole && lastFits && nextDoesNot;
        }
    }
    CHECK(whole, "on every width up to 500 at sizes 1 to 4 the last column counted shows its glyph whole, and one more would not");
}

// viewerStatusSize() gives the status helpers of the viewers the size of their line
static void testViewerStatusSize()
{
    printf("viewerStatusSize\n");

    CHECK(viewerStatusSize(318, 5, VIEWER_STATUS_SIZE) == 53, "318 pixels behind a margin of 5: 52 whole columns and the terminator");
    CHECK(viewerStatusSize(316, 5, VIEWER_STATUS_SIZE) == 52 && viewerStatusSize(311, 5, VIEWER_STATUS_SIZE) == 52 && viewerStatusSize(310, 5, VIEWER_STATUS_SIZE) == 51,
          "a column more for every 6 pixels");
    CHECK(viewerStatusSize(478, 5, VIEWER_STATUS_SIZE) == VIEWER_STATUS_SIZE, "a wide panel gets no more than the buffer holds");
    CHECK(viewerStatusSize(126, 2, VIEWER_STATUS_SIZE) == 21, "the content area of a 128-pixel panel behind a margin of 2: 21");
    CHECK(viewerStatusSize(4, 5, VIEWER_STATUS_SIZE) == 1 && viewerStatusSize(0, 0, VIEWER_STATUS_SIZE) == 1, "no room behind the margin: the terminator alone, an empty line");
    CHECK(viewerStatusSize(318, 5, 0) == 0 && viewerStatusSize(318, 5, 10) == 10, "and never more than the buffer, which may hold nothing");
}

static std::string uiTextOf(uint8_t value); // The text of the table that a value stands for, below

static void testViewerStatus()
{
    printf("formatTextViewerStatus, formatHexViewerStatus\n");

    char buffer[VIEWER_STATUS_SIZE + 2];
    auto text = [&](uint8_t size, uint32_t page, uint32_t pages, uint16_t scrolled, bool autoPaging, bool more, bool compact) {
        memset(buffer, '#', sizeof(buffer));
        const uint8_t length = formatTextViewerStatus(buffer, size, page, pages, scrolled, autoPaging, more, compact);
        return (length == strlen(buffer) && buffer[size] == '#') ? std::string(buffer) : std::string("(length or bounds)");
    };
    auto hex = [&](uint8_t size, uint32_t page, uint32_t pages, uint32_t first, uint16_t shown, uint32_t fileSize, uint8_t digits, bool compact) {
        memset(buffer, '#', sizeof(buffer));
        const uint8_t length = formatHexViewerStatus(buffer, size, page, pages, first, shown, fileSize, digits, compact);
        return (length == strlen(buffer) && buffer[size] == '#') ? std::string(buffer) : std::string("(length or bounds)");
    };
    const uint8_t FULL = VIEWER_STATUS_SIZE;

    CHECK(text(FULL, 3, 12, 0, false, false, false) == "Page 3/12", "text: the page of pages");
    CHECK(text(FULL, 3, 12, 10, false, false, false) == "Page 3/12  Col 11", "scrolled by 10 columns: the first column shown is 11");
    CHECK(text(FULL, 3, 12, 10, true, true, false) == "Page 3/12  Col 11  Auto", "auto-paging; a line that goes on is marked on the line, not here");
    CHECK(text(FULL, 12, 12, 0, true, false, false) == "Page 12/12  Auto", "auto-paging without a scroll");
    CHECK(text(FULL, 3, 12, 0, false, false, true) == "3/12" && text(FULL, 3, 12, 10, true, false, true) == "3/12 C11 A", "the compact form of the same");
    CHECK(text(FULL, 3, 12, 0, false, true, true) == "3/12 >" && text(FULL, 3, 12, 10, true, true, true) == "3/12 C11 A >", "which ends in a mark when a line goes on to the right");
    CHECK(text(FULL, 4294967295ul, 4294967295ul, 65535, true, true, false) == "Page 4294967295/4294967295  Col 65536  Auto", "the longest text status fits the buffer whole");
    CHECK(text(21, 12345, 12345, 500, true, true, true) == "12345/12345 C501 A >", "20 columns hold the compact form of a file of 12345 pages");
    CHECK(text(20, 12345, 12345, 500, true, true, true) == "12345/12345 C501 A", "one column fewer drops the last part whole");
    CHECK(text(17, 12345, 12345, 500, true, true, true) == "12345/12345 C501" && text(16, 12345, 12345, 500, true, true, true) == "12345/12345", "a part that does not fit goes whole, and what is behind it with it");
    CHECK(text(11, 12345, 12345, 500, true, true, true) == "" && text(1, 3, 12, 0, false, false, true) == "", "a line never ends inside the page count");
    CHECK(formatTextViewerStatus(nullptr, 20, 1, 1, 0, false, false, false) == 0 && formatTextViewerStatus(buffer, 0, 1, 1, 0, false, false, false) == 0, "no buffer, no text");

    CHECK(hex(FULL, 3, 74, 0x150, 168, 0x3000, 4, false) == "Page 3/74  0150-01F7 of 3000", "hex: the page of pages, the bytes shown and the size, in upper case as the address column writes them");
    CHECK(hex(FULL, 3, 74, 0x150, 168, 0x3000, 4, true) == "3/74 0150-01F7/3000", "the compact form of the same, 19 characters");
    CHECK(hex(FULL, 1, 1, 0, 1, 1, 8, false) == "Page 1/1  00000000-00000000 of 00000001", "a file of one byte, with 8 digits");
    CHECK(hex(FULL, 2, 2, 0xfff0, 16, 0x10000, 4, false) == "Page 2/2  FFF0-FFFF of 10000", "a size that needs a digit more has it");
    CHECK(hex(FULL, 4294967295ul, 4294967295ul, 0xfffffff0ul, 16, 0xfffffffful, 8, false) == "Page 4294967295/4294967295  FFFFFFF0-FFFFFFFF of FFFFFFFF", "the longest hex status fits the buffer whole");
    CHECK(hex(FULL, 1, 0, 0, 0, 0, 4, false) == "File is empty" && hex(FULL, 1, 0, 0, 0, 0, 4, true) == "Empty",
          "a file without bytes has no page to count: the words of the viewer's note, \"File is empty\", or \"Empty\" in the compact form");
    CHECK(hex(FULL, 1, 0, 0, 0, 0, 4, false) == uiTextOf(UI_TEXT_FILE_EMPTY), "the full form is the text of UITexts itself");
    CHECK(hex(FULL, 3, 74, 0x150, 0, 0x3000, 4, false) == "Page 3/74", "a page whose bytes could not be read shows no range");
    CHECK(hex(21, 12, 512, 0x150, 168, 0x13000, 6, true) == "12/512 000150-0001F7", "20 columns and 6 digits: the size is left out, the range is whole");
    CHECK(hex(20, 12, 512, 0x150, 168, 0x13000, 6, true) == "12/512" && hex(6, 12, 512, 0x150, 168, 0x13000, 6, true) == "", "a range that does not fit goes whole; so does the page count");
}

// A row of a hex view as formatHexRow() writes it: its three texts, joined by '|'
static std::string hexRowOf(uint32_t address, uint8_t digits, const uint8_t *bytes, uint8_t count, uint8_t perRow, bool chars)
{
    char buffer[HEX_ROW_SIZE + 2];
    memset(buffer, '#', sizeof(buffer));
    const HexRowLengths lengths = formatHexRow(buffer, address, digits, bytes, count, perRow, chars);
    const char *bytesText = buffer + lengths.address + 1;
    const char *charsText = bytesText + lengths.bytes + 1;
    if (buffer[HEX_ROW_SIZE] != '#' || strlen(buffer) != lengths.address || strlen(bytesText) != lengths.bytes || strlen(charsText) != lengths.chars)
    {
        return "(lengths or bounds)";
    }
    return std::string(buffer) + "|" + bytesText + "|" + charsText;
}

// formatHexRow() writes the address, the bytes and their characters of a row of the hex viewer
static void testHexRow()
{
    printf("formatHexRow\n");

    const uint8_t text[] = {'H', 'e', 'l', 'l', 'o', ',', ' ', 'M'};
    CHECK(hexRowOf(0, 8, text, 8, 8, true) == "00000000: |48 65 6C 6C 6F 2C 20 4D | Hello, M", "a full row: the address and \": \", the bytes in upper-case hex, a space and their characters");
    const uint8_t edges[] = {0x00, 0x1F, 0x20, 0x7E, 0x7F, 0x80, 0xAB, 0xFF};
    CHECK(hexRowOf(0x10, 4, edges, 8, 8, true) == "0010: |00 1F 20 7E 7F 80 AB FF | .. ~....", "0x20 to 0x7E are their characters; control bytes, DEL and bytes above it are dots");
    CHECK(hexRowOf(0x1F8, 6, text, 3, 4, true) == "0001F8: |48 65 6C -- | Hel ", "past the end of the file a place shows -- and no character");
    CHECK(hexRowOf(0xABCDEF01ul, 8, text, 2, 2, false) == "ABCDEF01: |48 65 |", "without characters the third text is empty");
    CHECK(hexRowOf(0x10000, 4, text, 1, 1, false) == "10000: |48 |", "an address that needs more digits than asked for has them");

    uint8_t full[16];
    for (uint8_t i = 0; i < 16; i++)
    {
        full[i] = (uint8_t)(0x30 + i);
    }
    CHECK(hexRowOf(0xFFFFFFF0ul, 8, full, 16, 16, true) == "FFFFFFF0: |30 31 32 33 34 35 36 37 38 39 3A 3B 3C 3D 3E 3F | 0123456789:;<=>?", "the longest row, 8 digits and 16 bytes with their characters, fits HEX_ROW_SIZE");
    CHECK(hexRowOf(0, 8, full, 16, 40, true).substr(0, 10) == "00000000: ", "more places than a row holds are cut to 16, inside the buffer");

    // A row as the layout asks for it shows every byte the page advances by,
    // however wide the area: a RenderTarget can be of any size
    CHECK(hexViewLayout(1000, 250, 6, 8, 0x3000).bytesPerRow == 16, "an area of 1000 pixels gets rows of 16 bytes, the most a row holds");
    bool everyByte = true;
    for (uint16_t width = 0; width <= 1200; width++)
    {
        const HexViewLayout layout = hexViewLayout(width, 250, 6, 8, 0x3000);
        char row[HEX_ROW_SIZE];
        const HexRowLengths lengths = formatHexRow(row, 0, layout.addressDigits, full, layout.bytesPerRow, layout.bytesPerRow, layout.showAscii);
        if (lengths.bytes != 3u * layout.bytesPerRow || lengths.chars != (layout.showAscii ? 1u + layout.bytesPerRow : 0u))
        {
            everyByte = false;
        }
    }
    CHECK(everyByte, "on every width up to 1200 pixels a row of the layout shows each of its bytes and their characters");

    CHECK(hexRowOf(0x1F8, 6, nullptr, 3, 4, true) == "0001F8: |-- -- -- -- |     ", "no bytes count as none, whatever the count: every place is past the end");
    const HexRowLengths none = formatHexRow(nullptr, 0x1F8, 6, text, 3, 4, true);
    CHECK(none.address == 0 && none.bytes == 0 && none.chars == 0, "without a buffer nothing is written and every length is 0");
}

// A row of a memory dump as formatDumpRow() writes it, or a note when the length
// it returns is not that of the text or the text ran past its terminator
static std::string dumpRowOf(uint16_t address, const uint8_t *bytes, uint16_t count, uint16_t perLine, bool hex, bool ascii)
{
    char buffer[300];
    memset(buffer, '#', sizeof(buffer));
    const uint16_t length = formatDumpRow(buffer, address, bytes, count, perLine, hex, ascii);
    if (strlen(buffer) != length || buffer[length + 1] != '#')
    {
        return "(length or bounds)";
    }
    return buffer;
}

// formatDumpRow() writes a row as Model1.printMemoryContents() prints it. The
// expected texts are what printMemoryContents() printed before it called
// formatDumpRow(): its sprintf_P() loop, run on the host with these bytes.
static void testDumpRow()
{
    printf("formatDumpRow\n");

    const uint8_t text[] = {'H', 'e', 'l', 'l', 'o', ',', ' ', 'M'};
    CHECK(dumpRowOf(0x3C00, text, 8, 8, true, true) == "3C00: 48 65 6C 6C 6F 2C 20 4D  |Hello, M|", "both: the address, the bytes in upper-case hex, \" |\", the characters and \"|\"");
    CHECK(dumpRowOf(0x3C08, text, 3, 8, true, true) == "3C08: 48 65 6C                 |Hel|", "both, the last short row: three spaces for each missing byte, the characters not padded");
    CHECK(dumpRowOf(0x3C00, text, 8, 8, true, false) == "3C00: 48 65 6C 6C 6F 2C 20 4D ", "hex alone: each byte with a space behind it, no bars");
    CHECK(dumpRowOf(0x3C08, text, 3, 8, true, false) == "3C08: 48 65 6C                ", "hex alone, the last short row: padded to the width of a full row");
    CHECK(dumpRowOf(0x3C00, text, 8, 8, false, true) == "3C00: Hello, M", "ASCII alone: the address and the characters");
    CHECK(dumpRowOf(0x3C08, text, 3, 8, false, true) == "3C08: Hel", "ASCII alone, the last short row: not padded");

    const uint8_t edges[] = {0x00, 0x1F, 0x20, 0x7E, 0x7F, 0x80, 0xAB, 0xFF};
    CHECK(dumpRowOf(0x0000, edges, 8, 8, true, true) == "0000: 00 1F 20 7E 7F 80 AB FF  |.. ~....|", "0x20 to 0x7E are their characters; control bytes, DEL and bytes above it are dots");
    CHECK(dumpRowOf(0xFFFF, text, 1, 1, true, true) == "FFFF: 48  |H|", "one byte per row, at the last address");

    uint8_t wide[60];
    for (uint8_t i = 0; i < 60; i++)
    {
        wide[i] = (uint8_t)(0x20 + i);
    }
    const std::string widest = dumpRowOf(0x1234, wide, 60, 60, true, true);
    CHECK(widest.size() == 249 && widest.substr(0, 9) == "1234: 20 " && widest.substr(widest.size() - 66) == "5B  | !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[|", "60 bytes per row, the most printMemoryContents() takes: 249 characters");
    CHECK(dumpRowOf(0x1234, wide, 1, 60, true, true).size() == 190, "a short row of the widest layout keeps the width of its bytes");

    CHECK(dumpRowOf(0x3C08, nullptr, 3, 8, true, true) == "3C08: " + std::string(24, ' ') + " ||", "no bytes count as none, whatever the count: a row without bytes");
    CHECK(formatDumpRow(nullptr, 0x3C00, text, 8, 8, true, true) == 0, "without a buffer nothing is written and the length is 0");

    // A count above perLine is cut to perLine, in every style, so that the
    // row stays in the 4 * perLine + 10 bytes the declaration promises
    CHECK(dumpRowOf(0x3C00, text, 8, 4, true, true) == "3C00: 48 65 6C 6C  |Hell|", "both, a count above perLine: the row of the first perLine bytes");
    CHECK(dumpRowOf(0x3C00, text, 8, 4, true, false) == "3C00: 48 65 6C 6C ", "hex alone, a count above perLine: the row of the first perLine bytes");
    CHECK(dumpRowOf(0x3C00, text, 8, 4, false, true) == "3C00: Hell", "ASCII alone, a count above perLine: the row of the first perLine bytes");
    char *exact = (char *)malloc(4 * 4 + 10);
    const uint16_t cut = formatDumpRow(exact, 0x1234, wide, 4 + 5, 4, true, true);
    CHECK(cut == 25 && strlen(exact) == 25, "a count of perLine + 5 fits a block of exactly 4 * perLine + 10 bytes, terminator included");
    free(exact);
}

// The bytes Model1Class::printMemoryContents(Print &, ...) in src/Model1.cpp
// allocates for a row before formatDumpRow() fills it: its lineLength, worked
// out there from the style, here from the hex and ascii the style passes on.
// The host does not build Model1.cpp, so this is a copy: a change to the one
// is a change to the other.
static uint16_t printMemoryContentsLineLength(uint16_t bytesPerLine, bool hex, bool ascii)
{
    uint16_t lineLength = 6; // "0000: "
    if (hex)
    {
        lineLength += 3 * bytesPerLine;
    }
    if (hex && ascii)
    {
        lineLength += 3; // " |" and closing '|'
    }
    if (ascii)
    {
        lineLength += bytesPerLine;
    }
    lineLength += 1;
    return lineLength;
}

// Every row formatDumpRow() writes for printMemoryContents() fits the block
// that function allocates for it, the terminator included, and a full row
// fills it: a layout that outgrew the block would write past it on the Mega
static void testDumpRowLength()
{
    printf("formatDumpRow in the row block of printMemoryContents()\n");

    uint8_t bytes[60];
    for (uint8_t i = 0; i < 60; i++)
    {
        bytes[i] = (uint8_t)(0x1E + i);
    }

    static const struct
    {
        bool hex;
        bool ascii;
        const char *style;
    } STYLES[] = {{true, true, "BOTH"}, {true, false, "HEXADECIMAL"}, {false, true, "ASCII"}, {false, false, "neither hex nor ASCII"}};

    for (const auto &style : STYLES)
    {
        bool fits = true;
        bool fills = true;
        for (uint16_t perLine = 1; perLine <= 60; perLine++)
        {
            const uint16_t lineLength = printMemoryContentsLineLength(perLine, style.hex, style.ascii);
            for (uint16_t count = 1; count <= perLine; count++)
            {
                char row[300];
                formatDumpRow(row, 0x3C00, bytes, count, perLine, style.hex, style.ascii);
                const size_t used = strlen(row) + 1;
                fits = fits && used <= lineLength;
                fills = fills && (count < perLine || used == lineLength);
            }
        }
        CHECK(fits, (std::string(style.style) + ": each row of 1 to 60 bytes per row, full or short, fits the block printMemoryContents() allocates, terminator included").c_str());
        CHECK(fills, (std::string(style.style) + ": a full row fills that block to its last byte").c_str());
    }
}

// isPrintableAscii() is true from 0x20 to 0x7E, and for a char it answers what
// the tests of 32 to 126 it replaces answered
static void testIsPrintableAscii()
{
    printf("isPrintableAscii\n");

    CHECK(!isPrintableAscii(0x1F) && isPrintableAscii(0x20) && isPrintableAscii(0x7E) && !isPrintableAscii(0x7F), "0x20, the space, to 0x7E, the tilde");
    CHECK(!isPrintableAscii(0x00) && !isPrintableAscii(0x80) && !isPrintableAscii(0xFF), "neither a control byte nor a byte above DEL");
    bool same = true;
    for (int value = -128; value < 128; value++)
    {
        const char c = (char)value;
        same = same && (isPrintableAscii((uint8_t)c) == (c >= 32 && c <= 126));
    }
    CHECK(same, "for every char, the answer of c >= 32 && c <= 126");
}

// actionAlongStrongerAxis() takes a diagonal of the stick for the straight direction of the axis it is further out on
static void testActionAlongStrongerAxis()
{
    printf("actionAlongStrongerAxis\n");

    CHECK(actionAlongStrongerAxis(JOYSTICK_UP_RIGHT, 127, -53) == JOYSTICK_RIGHT, "up-right, further out to the right: right");
    CHECK(actionAlongStrongerAxis(JOYSTICK_UP_RIGHT, 53, -127) == JOYSTICK_UP, "up-right, further out upward: up");
    CHECK(actionAlongStrongerAxis(JOYSTICK_DOWN_LEFT, -128, 100) == JOYSTICK_LEFT && actionAlongStrongerAxis(JOYSTICK_DOWN_LEFT, -100, 127) == JOYSTICK_DOWN,
          "down-left: left or down, also with the offset of -128 that has no positive twin in 8 bits");
    CHECK(actionAlongStrongerAxis(JOYSTICK_UP_LEFT, -90, -90) == 0 && actionAlongStrongerAxis(JOYSTICK_DOWN_RIGHT, 90, 90) == 0,
          "as far out on both axes: neither, as a menu takes it");
    CHECK(actionAlongStrongerAxis(JOYSTICK_UP, 10, -127) == JOYSTICK_UP && actionAlongStrongerAxis(JOYSTICK_LEFT, -127, 90) == JOYSTICK_LEFT,
          "a straight direction stays what it is, whatever the offsets");
    CHECK(actionAlongStrongerAxis(BUTTON_UP | BUTTON_SELECT, 0, 0) == (BUTTON_UP | BUTTON_SELECT), "buttons stay what they are");
    CHECK(actionAlongStrongerAxis(BUTTON_SELECT | JOYSTICK_DOWN_RIGHT, 120, 40) == (BUTTON_SELECT | JOYSTICK_RIGHT), "and only the diagonal beside them changes");
}

// pageHasNext() tells whether a page follows the one at an offset, also for a file near 4 GiB
static void testPageHasNext()
{
    printf("pageHasNext\n");

    CHECK(pageHasNext(0, 152, 600) && pageHasNext(447, 152, 600), "a page whose last byte lies before the last of the file has one behind it");
    CHECK(!pageHasNext(448, 152, 600) && !pageHasNext(456, 152, 600), "a page that reaches the end of the file, or passes it, has none");
    CHECK(!pageHasNext(600, 152, 600) && !pageHasNext(700, 152, 600) && !pageHasNext(0, 152, 0), "nor does a page at or past the end, or one of an empty file");
    CHECK(pageHasNext(0xFFFFFF00ul, 152, 0xFFFFFFFFul), "a file of 4 GiB less a byte: 255 bytes behind an offset are more than a page");
    CHECK(!pageHasNext(0xFFFFFFA0ul, 152, 0xFFFFFFFFul), "95 bytes are less than a page, where the offset and the page size together pass 32 bits");
    CHECK(!pageHasNext(0xFFFFFF67ul, 152, 0xFFFFFFFFul) && pageHasNext(0xFFFFFF66ul, 152, 0xFFFFFFFFul), "the page that ends on the last byte has none behind it, the one a byte before has");
    CHECK(pageHasNext(5, 0, 6) && !pageHasNext(6, 0, 6), "a page of no bytes has bytes behind it while it lies inside the file");
}

// The text of the table that a value stands for
static std::string uiTextOf(uint8_t value)
{
    return std::string((const char *)uiText((UIText)value));
}

static void testUITexts()
{
    printf("UI texts: one wording for what the screens cannot show, have nothing to show for, or notify\n");

    // What each value says. The table lies in flash as one block, so a text
    // that is added in the wrong place moves every text behind it.
    static const char *const wording[UI_TEXT_COUNT] = {
        "Loading...", "No SD card", "Cannot open folder", "Cannot open file", "Cannot read file", "Out of memory",
        "Invalid root folder", "Outside root folder", "Folder is empty", "File is empty", "Page is empty",
        "Auto-paging on", "Auto-paging off", "Not all files shown", "No items", "No matching files", "SD card not working", "Card not FAT16/32", "Showing %u of %u"};

    bool reached = true;
    size_t longest = 0;
    size_t bytes = 0;
    for (uint8_t value = 0; value < UI_TEXT_COUNT; value++)
    {
        reached = reached && uiTextOf(value) == wording[value];
        bytes += uiTextOf(value).size() + 1;
        if (value != UI_TEXT_SHOWN_OF && uiTextOf(value).size() > longest)
        {
            longest = uiTextOf(value).size();
        }
    }
    CHECK(reached, "every value gives its own text, in the order of UIText");
    CHECK(bytes == sizeof(UI_TEXTS), "the table holds these texts and nothing else");
    CHECK(uiTextOf(UI_TEXT_COUNT) == "Showing %u of %u" && uiTextOf(255) == "Showing %u of %u", "a value that is none of them gives the last text and reads nothing behind the table");
    CHECK(longest + 1 == UI_TEXT_SIZE, "UI_TEXT_SIZE holds the longest text and its terminator");

    // An error state and the placeholders are drawn in the content area, two
    // pixels narrower than the panel, and a notification in a band four
    // pixels narrower: in size 2, 12 pixels a character, from 240 pixels on
    // and in size 1, 6 pixels a character, on a panel of 128 pixels.
    const size_t columns = (240 - 4) / 12;
    const size_t smallColumns = (128 - 4) / 6;
    CHECK(columns == 19 && smallColumns == 20 && longest <= columns && longest <= smallColumns, "the longest text is whole on a panel of 240 pixels at size 2 and on one of 128 pixels at size 1");

    char notice[32];
    snprintf(notice, sizeof(notice), (const char *)uiText(UI_TEXT_SHOWN_OF), 255u, 9999u);
    CHECK(std::string(notice) == "Showing 255 of 9999" && strlen(notice) <= columns, "the count of a listing that is cut short is whole there up to 9999 entries");
    snprintf(notice, sizeof(notice), (const char *)uiText(UI_TEXT_SHOWN_OF), 255u, 10000u);
    CHECK(strlen(notice) == 20 && strlen(notice) == smallColumns && strlen(notice) == columns + 1,
          "from 10000 entries on it has 20 characters: whole on 128 pixels, one too many on 240, as UITexts.h says");

    bool plain = true;
    for (uint8_t value = 0; value < UI_TEXT_COUNT; value++)
    {
        const std::string text = uiTextOf(value);
        plain = plain && text.find("Error") == std::string::npos && text.find("error") == std::string::npos;
    }
    CHECK(plain, "no text names itself an error");

    // The same failure reads the same in both viewers
    CHECK(fileOpenText(true, false) == UI_TEXT_NO_CARD, "a file that did not open without a mounted card: there is no card");
    CHECK(fileOpenText(true, true) == UI_TEXT_NO_FILE, "on a mounted card: the file cannot be opened");
    CHECK(fileOpenText(false, false) == UI_TEXT_NO_FILE && fileOpenText(false, true) == UI_TEXT_NO_FILE, "a viewer that names no file has none to open, whatever the card");

    // What the file screens say of a card that nothing had mounted, from
    // what SDCard.getStatus() answered: the browser and both viewers alike
    CHECK(cardStatusText(SD_CARD_STATUS_OK) == UI_TEXT_COUNT, "a card the question mounted stands in no way");
    CHECK(cardStatusText(SD_CARD_STATUS_NO_CARD) == UI_TEXT_NO_CARD, "an empty slot: there is no card");
    CHECK(cardStatusText(SD_CARD_STATUS_CARD_ERROR) == UI_TEXT_CARD_ERROR, "a card that gives up in its initialisation does not work");
    CHECK(cardStatusText(SD_CARD_STATUS_NO_FAT_VOLUME) == UI_TEXT_NO_FAT, "a card without a FAT volume, as an exFAT one, is named so");
    CHECK(cardStatusText(4) == UI_TEXT_NO_CARD && cardStatusText(255) == UI_TEXT_NO_CARD, "a value that is no status reads as no card");
}

// Where page `page` of the test files starts: any offset that grows with the page
static uint32_t pageStartOf(uint32_t page) { return page * 1000u + (page % 7u); }

// Count a text in blocks of `blockSize` bytes, from where the index left off
static void countText(TextPageIndex &index, const std::string &text, size_t blockSize)
{
    for (size_t at = index.lineStart; at < text.size(); at += blockSize)
    {
        const size_t length = (text.size() - at < blockSize) ? text.size() - at : blockSize;
        textPageIndexCount(index, (uint32_t)at, (const uint8_t *)text.data() + at, (uint16_t)length);
    }
}

static bool sameIndex(const TextPageIndex &a, const TextPageIndex &b)
{
    if (a.lines != b.lines || a.lineStart != b.lineStart || a.readEnd != b.readEnd || a.count != b.count || a.shift != b.shift) return false;
    for (uint8_t i = 0; i < a.count; i++) if (a.offsets[i] != b.offsets[i]) return false;
    return true;
}

// The sparse index TextFileViewer pages a file by: 32 page starts, whatever
// the length of the file
// Count a text into an index in blocks that end where the text has a '|'
static void countBlocks(TextPageIndex &index, const char *text)
{
    std::string block;
    uint32_t position = index.lineStart;
    for (const char *c = text;; c++)
    {
        if (*c == '|' || *c == '\0')
        {
            textPageIndexCount(index, position, reinterpret_cast<const uint8_t *>(block.data()), (uint16_t)block.size());
            position += (uint32_t)block.size();
            block.clear();
            if (*c == '\0')
            {
                return;
            }
        }
        else
        {
            block += *c;
        }
    }
}

// textPageIndexCount() ends a line at a line feed, at a carriage return and at the two together
static void testTextPageIndexLineEnds()
{
    printf("textPageIndexCount and the line ends\n");

    TextPageIndex index;
    uint32_t offset = 0;
    textPageIndexReset(index, 20);
    countBlocks(index, "First\rSecond\rThird\r");
    CHECK(textPageIndexLines(index) == 3 && index.lineStart == 19, "a carriage return that no line feed follows ends a line");

    textPageIndexReset(index, 20);
    countBlocks(index, "One\r\nTwo\rThree\nFour");
    CHECK(textPageIndexLines(index) == 4 && index.lineStart == 15, "CR LF, a lone CR and a lone LF end one line each, and a last line without an end counts");

    textPageIndexReset(index, 20);
    countBlocks(index, "a\r|\nb\n");
    CHECK(textPageIndexLines(index) == 2 && index.lineStart == 5, "a CR at the end of a block and the LF at the start of the next are one line end");

    textPageIndexReset(index, 2);
    countBlocks(index, "1\r\n2\r\n3\r\n4\r\n5");
    CHECK(textPageIndexFind(index, 2, offset) == 2 && offset == 12, "a page starts behind the LF of CR LF");
    textPageIndexReset(index, 2);
    countBlocks(index, "1\r\n2\r|\n3\r\n4\r|\n5");
    CHECK(textPageIndexFind(index, 2, offset) == 2 && offset == 12, "also where the CR ends one block and the LF starts the next");
    textPageIndexReset(index, 2);
    countBlocks(index, "1\r2\r3\r4\r5");
    CHECK(textPageIndexFind(index, 2, offset) == 2 && offset == 8, "and behind a lone CR");

    textPageIndexReset(index, 20);
    countBlocks(index, "a\r");
    countBlocks(index, "\nb\n");
    CHECK(textPageIndexLines(index) == 2 && index.lineStart == 5, "a count that goes on from the line start after a CR takes a line feed there for the end of CR LF");
}

static void testTextPageIndex()
{
    printf("textPageIndex\n");

    TextPageIndex index;
    uint32_t offset = 99;
    memset(&index, 0xFF, sizeof(index));
    textPageIndexReset(index, 20);
    CHECK(textPageIndexFind(index, 0, offset) == 0 && offset == 0, "a fresh index knows that page 0 starts at 0");
    offset = 99;
    CHECK(textPageIndexFind(index, 500, offset) == 0 && offset == 0, "and nothing nearer to any other page");
    CHECK(textPageIndexLines(index) == 0 && index.linesPerPage == 20, "no line is counted");

    // Page starts are taken in order, without a gap
    textPageIndexNote(index, 2, 2222);
    CHECK(textPageIndexFind(index, 2, offset) == 0, "a page start that is not the next one is passed over");
    for (uint32_t page = 1; page <= 31; page++) textPageIndexNote(index, page, pageStartOf(page));
    textPageIndexNote(index, 7, 1);
    textPageIndexNote(index, 0, 1);
    bool exact = true;
    for (uint32_t page = 0; page <= 31; page++) if (textPageIndexFind(index, page, offset) != page || offset != pageStartOf(page)) exact = false;
    CHECK(exact && index.count == 32 && index.shift == 0, "32 page starts are held one for one, and a page noted again changes nothing");
    CHECK(textPageIndexFind(index, 40, offset) == 31 && offset == pageStartOf(31), "a page behind them is found from the last one held");

    // Insert policy when full: every second page start goes, the step doubles
    textPageIndexNote(index, 32, pageStartOf(32));
    CHECK(index.count == 17 && index.shift == 1, "the 33rd page start halves the index: 17 held, every second page");
    CHECK(textPageIndexFind(index, 32, offset) == 32 && offset == pageStartOf(32), "the page start that did not fit is held");
    CHECK(textPageIndexFind(index, 31, offset) == 30 && offset == pageStartOf(30), "page 31 is found from page 30");
    CHECK(textPageIndexFind(index, 1, offset) == 0 && offset == 0, "and page 1 from page 0");
    textPageIndexNote(index, 33, pageStartOf(33));
    CHECK(index.count == 17, "an odd page is passed over at step 2");
    textPageIndexNote(index, 34, pageStartOf(34));
    CHECK(index.count == 18 && textPageIndexFind(index, 35, offset) == 34 && offset == pageStartOf(34), "the next even one is taken");

    // Files of every length up to 5000 pages, and some far longer
    bool held = true, near = true, bounded = true;
    for (uint32_t pages = 1; pages <= 300000; pages = (pages < 5000) ? pages + 1 : pages * 3)
    {
        textPageIndexReset(index, 20);
        for (uint32_t page = 1; page < pages; page++) textPageIndexNote(index, page, pageStartOf(page));
        const uint32_t step = (uint32_t)1 << index.shift;
        if (index.count > TEXT_PAGE_INDEX_SIZE || (pages > TEXT_PAGE_INDEX_SIZE && index.count <= TEXT_PAGE_INDEX_SIZE / 2)) bounded = false;
        if (pages > TEXT_PAGE_INDEX_SIZE && step * 16u >= pages) bounded = false; // Less than a 16th of the file from a page start to any page
        for (uint32_t page = 0; page < pages; page += (pages < 2000) ? 1 : 97)
        {
            const uint32_t found = textPageIndexFind(index, page, offset);
            if (found > page || found % step != 0 || offset != pageStartOf(found)) held = false;
            if (page - found >= step) near = false;
        }
    }
    CHECK(held, "for files of 1 to 300000 pages, a page is found from a page at or before it, at the offset noted for that one");
    CHECK(near, "which is less than one step away");
    CHECK(bounded, "with 17 to 32 page starts held once there are more pages than that, a step under a 16th of the file");

    // Counting: a line feed ends a line, and the bytes behind the last one are a line
    static const struct { const char *text; uint32_t lines; } TEXTS[] = {{"", 0}, {"\n", 1}, {"a", 1}, {"a\n", 1}, {"a\nb", 2}, {"a\r\nb\r\n", 2}, {"\n\n\n", 3}, {"a\n\nb", 3}};
    bool counted = true;
    for (auto &t : TEXTS)
    {
        textPageIndexReset(index, 20);
        countText(index, t.text, 3);
        if (textPageIndexLines(index) != t.lines || index.readEnd != strlen(t.text)) counted = false;
    }
    CHECK(counted, "lines are counted as the viewer shows them: one for each line feed, and one for text behind the last");

    // 45 lines of 10 bytes, 4 lines to a page: page p starts at byte 40 * p
    std::string text;
    for (int i = 0; i < 45; i++) { char line[16]; snprintf(line, sizeof(line), "line %03d\r\n", i); text += line; }
    TextPageIndex whole;
    textPageIndexReset(whole, 4);
    countText(whole, text, 64);
    bool starts = whole.count == 12;
    for (uint32_t page = 0; page < 12; page++) if (textPageIndexFind(whole, page, offset) != page || offset != 40u * page) starts = false;
    CHECK(textPageIndexLines(whole) == 45 && starts, "a count notes the start of every page: 45 lines, 12 pages, page p at byte 40 * p");

    bool anyBlocks = true;
    for (size_t blockSize = 1; blockSize <= 70; blockSize++)
    {
        textPageIndexReset(index, 4);
        countText(index, text, blockSize);
        if (!sameIndex(index, whole)) anyBlocks = false;
    }
    CHECK(anyBlocks, "whatever the size of the blocks the file is read in");

    // The file grows: only what is behind the last line start is read again
    bool grows = true;
    for (size_t firstSize = 0; firstSize <= text.size(); firstSize++)
    {
        textPageIndexReset(index, 4);
        countText(index, text.substr(0, firstSize), 64);
        const uint32_t resumeAt = index.lineStart;
        if (!textPageIndexContinues(index, (uint32_t)text.size()) || resumeAt > firstSize || firstSize - resumeAt >= 10) grows = false;
        countText(index, text, 64);
        if (!sameIndex(index, whole)) grows = false;
    }
    CHECK(grows, "a file counted at any length and then at its full one gives the count of one pass, reading again less than a line");
    textPageIndexReset(index, 4);
    countText(index, "abc\ndef", 64);
    countText(index, "abc\ndefghi\n", 64);
    CHECK(textPageIndexLines(index) == 2 && index.lineStart == 11, "a last line that gets its line feed later is not counted twice");

    // Invalidation: a shorter file is another file, another layout has other page starts
    CHECK(textPageIndexContinues(whole, 450) && textPageIndexContinues(whole, 451) && !textPageIndexContinues(whole, 449), "a file as long as counted or longer goes on; a shorter one does not");
    index = whole;
    textPageIndexSetLayout(index, 4);
    CHECK(sameIndex(index, whole), "the same lines per page leave the index as it is");
    textPageIndexSetLayout(index, 5);
    CHECK(index.count == 1 && index.shift == 0 && textPageIndexFind(index, 11, offset) == 0 && offset == 0, "other lines per page forget the page starts");
    CHECK(textPageIndexLines(index) == 45 && index.lineStart == 450 && index.linesPerPage == 5, "and keep the lines counted");
    countText(index, text + "1\n2\n3\n4\n5\n", 64);
    CHECK(textPageIndexLines(index) == 50 && index.count == 1, "a count that goes on behind pages it did not see notes none of them, not the page that starts at line 50 either");
    for (uint32_t line = 5; line <= 45; line += 5) textPageIndexNote(index, line / 5, 10u * line);
    CHECK(index.count == 10 && textPageIndexFind(index, 9, offset) == 9 && offset == 450, "they are noted in order as pages are read");

    // 16-bit targets: offsets and line counts past 65535, and a page size of 0
    std::string big(70000, '\n');
    textPageIndexReset(index, 1000);
    for (size_t at = 0; at < big.size(); at += 50000) textPageIndexCount(index, (uint32_t)at, (const uint8_t *)big.data() + at, (uint16_t)((big.size() - at < 50000) ? big.size() - at : 50000));
    CHECK(textPageIndexLines(index) == 70000 && textPageIndexFind(index, 69, offset) == 68 && offset == 68000, "70000 lines, 70 pages at step 4: page 69 is found from page 68, at byte 68000");
    textPageIndexReset(index, 0);
    countText(index, text, 64);
    CHECK(textPageIndexLines(index) == 45 && index.count == 1, "no lines per page: lines are counted and no page start is noted");
}

static void testPercentOf()
{
    printf("percentOf\n");

    CHECK(percentOf(0, 200) == 0 && percentOf(50, 200) == 25 && percentOf(199, 200) == 99 && percentOf(200, 200) == 100, "a part of a whole, rounded down");
    CHECK(percentOf(1, 3) == 33 && percentOf(2, 3) == 66, "thirds");
    CHECK(percentOf(300, 200) == 100 && percentOf(0, 0) == 0 && percentOf(5, 0) == 0, "never more than 100, and 0 of nothing");
    CHECK(percentOf(42949672ul, 85899344ul) == 50 && percentOf(42949673ul, 85899346ul) == 50, "50 on either side of the largest part that can be multiplied by 100");
    CHECK(percentOf(2147483648ul, 4294967295ul) == 50 && percentOf(4294967294ul, 4294967295ul) == 99, "a file of 4 GB: where position * 100 wrapped, half is 50 and the last byte but one 99");

    bool rising = true;
    uint8_t last = 0;
    for (uint32_t part = 0; part < 4000000000ul; part += 9999991ul)
    {
        const uint8_t percent = percentOf(part, 4000000000ul);
        if (percent < last || percent > 100 || percent != (uint8_t)(((uint64_t)part * 100u) / 4000000000ul)) rising = false;
        last = percent;
    }
    CHECK(rising, "through a file of 4 GB the percentage is the exact one and never falls");
}

// The filled part of a progress bar across a panel: a product of the width
// and the value that passes 16 bits on a panel wider than 655 pixels
static void testProgressBarWidth()
{
    printf("progressBarWidth\n");

    CHECK(progressBarWidth(320, 0) == 0 && progressBarWidth(320, 40) == 128 && progressBarWidth(320, 100) == 320, "none, 40 and 100 percent of 320 pixels");
    CHECK(progressBarWidth(800, 100) == 800 && progressBarWidth(800, 82) == 656, "a panel of 800 pixels: a full bar is 800 pixels, where 800 * 100 wrapped to 14464 and gave 144");
    CHECK(progressBarWidth(65535, 100) == 65535 && progressBarWidth(65535, 50) == 32767, "and the widest panel there can be");
    CHECK(progressBarWidth(480, 101) == 480 && progressBarWidth(480, 255) == 480, "a value past 100 fills the bar and no more");
    CHECK(progressBarWidth(0, 100) == 0, "a panel of no width has no bar");

    bool exact = true;
    for (uint32_t width = 0; width <= 2000; width += 7)
    {
        for (uint16_t value = 0; value <= 100; value++)
        {
            exact = exact && progressBarWidth((uint16_t)width, (uint8_t)value) == (uint16_t)(width * value / 100u);
        }
    }
    CHECK(exact, "for widths up to 2000 pixels and every value the bar is the width times the value, divided by 100 and rounded down");
}

// The counts a prompt shows over the first `untilMs` of a wait, as the console
// asks for them: when the wait starts and then every 10 ms. `redraws` takes
// how often the prompt had to be drawn.
static std::string countsShown(uint16_t timeoutMs, uint32_t untilMs, uint16_t &redraws)
{
    std::string shown;
    uint8_t seconds = 0;
    redraws = 0;

    for (uint32_t elapsed = 0; elapsed < untilMs; elapsed += 10)
    {
        if (pageCountdownStep(true, false, elapsed, timeoutMs, seconds))
        {
            if (!shown.empty()) shown += ",";
            shown += std::to_string(seconds);
            redraws++;
        }
    }
    return shown;
}

static void testPageCountdown()
{
    printf("pageWaitSeconds and pageCountdownStep\n");

    // What is left is rounded up to whole seconds
    CHECK(pageWaitSeconds(0, 5000) == 5, "a wait of 5 seconds starts at 5, not at 6");
    CHECK(pageWaitSeconds(1, 5000) == 5 && pageWaitSeconds(999, 5000) == 5, "and shows 5 for all of its first second");
    CHECK(pageWaitSeconds(1000, 5000) == 4 && pageWaitSeconds(1001, 5000) == 4, "4 from the moment 4 seconds are left");
    CHECK(pageWaitSeconds(3999, 5000) == 2 && pageWaitSeconds(4000, 5000) == 1, "1 from the moment 1 second is left");
    CHECK(pageWaitSeconds(4999, 5000) == 1, "still 1 a millisecond before the page turns, never 0");
    CHECK(pageWaitSeconds(5000, 5000) == 1 && pageWaitSeconds(5001, 5000) == 1, "a prompt drawn after its time is up stays at 1");
    CHECK(pageWaitSeconds(0xFFFFFFFFul, 5000) == 1, "however late: 1, where a wrapped difference would give 4294968");

    // The timeout is a 16-bit count of milliseconds, the wait a 32-bit one
    CHECK(pageWaitSeconds(0, 0) == 1, "a timeout of 0 shows 1 until the page is turned, which is at once");
    CHECK(pageWaitSeconds(0, 1) == 1 && pageWaitSeconds(0, 1000) == 1 && pageWaitSeconds(0, 1001) == 2, "1 ms and 1000 ms show 1, 1001 ms shows 2");
    CHECK(pageWaitSeconds(0, 65535) == 66, "the longest timeout, 65535 ms, starts at 66");
    CHECK(pageWaitSeconds(535, 65535) == 65 && pageWaitSeconds(534, 65535) == 66, "and shows 65 from the moment 65 seconds are left");
    CHECK(pageWaitSeconds(65534, 65535) == 1, "1 at its last millisecond");
    CHECK(pageWaitSeconds(65536, 65535) == 1 && pageWaitSeconds(65536ul + 100, 65535) == 1, "a wait of 65536 ms is not taken for one of 0 ms");
    CHECK(pageWaitSeconds(70000, 100) == 1, "nor is one of 70000 ms taken for one of 4464 ms");

    // Every moment of waits of every kind of length, against the rule in 64 bits
    bool rounded = true, falling = true, bounded = true;
    static const uint16_t TIMEOUTS[] = {0, 1, 999, 1000, 1001, 4999, 5000, 5001, 9999, 10000, 32767, 32768, 60000, 65000, 65535};
    for (uint16_t timeout : TIMEOUTS)
    {
        uint8_t previous = 255;
        for (uint32_t elapsed = 0; elapsed <= (uint32_t)timeout + 2000u; elapsed++)
        {
            const int64_t left = (int64_t)timeout - (int64_t)elapsed;
            const int64_t wanted = (left <= 1000) ? 1 : (left + 999) / 1000;
            const uint8_t seconds = pageWaitSeconds(elapsed, timeout);
            if (seconds != wanted) rounded = false;
            if (seconds > previous) falling = false;
            if (seconds < 1 || seconds > 66) bounded = false;
            previous = seconds;
        }
    }
    CHECK(rounded, "every millisecond of 15 timeouts from 0 to 65535 ms: what is left, rounded up, and 1 at the least");
    CHECK(falling, "the count never goes up during a wait");
    CHECK(bounded, "and stays between 1 and 66, so it has two digits at most");

    // The prompt is drawn when the second it shows changes, and only then
    uint16_t redraws = 0;
    CHECK(countsShown(5000, 5000, redraws) == "5,4,3,2,1", "a wait of 5 seconds, asked every 10 ms: the prompt shows 5, 4, 3, 2, 1");
    CHECK(redraws == 5, "and is drawn 5 times in those 5 seconds: once as it starts and once for each second after");
    CHECK(countsShown(3000, 3000, redraws) == "3,2,1" && countsShown(1500, 1500, redraws) == "2,1", "3 seconds: 3, 2, 1; a second and a half: 2, 1");
    CHECK(countsShown(0, 100, redraws) == "1" && redraws == 1, "a timeout of 0: 1, drawn once");
    const std::string longest = countsShown(65535, 65535, redraws);
    CHECK(redraws == 66 && longest.compare(0, 9, "66,65,64,") == 0 && longest.compare(longest.size() - 6, 6, ",3,2,1") == 0,
          "65535 ms: every second from 66 down to 1, each drawn once");

    uint8_t seconds = 0;
    CHECK(pageCountdownStep(true, false, 0, 5000, seconds) && seconds == 5, "a wait that starts: the prompt is drawn with 5");
    CHECK(!pageCountdownStep(true, false, 990, 5000, seconds) && seconds == 5, "the same second: nothing to draw");
    CHECK(pageCountdownStep(true, false, 1000, 5000, seconds) && seconds == 4, "the next second: drawn with 4");
    CHECK(!pageCountdownStep(true, false, 1000, 5000, seconds), "and not a second time for the same moment");
    CHECK(pageCountdownStep(true, false, 3500, 5000, seconds) && seconds == 2, "seconds that went by unseen are skipped: drawn with 2");
    CHECK(pageCountdownStep(true, false, 0, 5000, seconds) && seconds == 5, "a wait that starts again is drawn with 5 again");

    // A held timeout does not count
    seconds = 3;
    CHECK(pageCountdownStep(true, true, 2100, 5000, seconds) && seconds == 0, "LEFT holds the timeout: the prompt is drawn once more, without a count");
    bool still = true;
    for (uint32_t elapsed = 2100; elapsed < 200000ul; elapsed += 10)
    {
        if (pageCountdownStep(true, true, elapsed, 5000, seconds) || seconds != 0) still = false;
    }
    CHECK(still, "and never again while it is held, however long");

    // No timeout, no count
    seconds = 0;
    bool none = true;
    for (uint32_t elapsed = 0; elapsed < 20000; elapsed += 10)
    {
        if (pageCountdownStep(false, false, elapsed, 5000, seconds) || pageCountdownStep(false, true, elapsed, 5000, seconds) || seconds != 0) none = false;
    }
    CHECK(none, "a mode without a timeout shows no count and is never drawn again for the time");
    seconds = 4;
    CHECK(pageCountdownStep(false, false, 100, 5000, seconds) && seconds == 0, "a mode that lost its timeout while it counted is drawn once more, without the count");
}

// The prompt pagePromptText() writes for a band of that many columns; `fits`
// takes whether it has the room
static std::string promptOf(bool usesTimeout, bool usesButtons, bool paused, uint8_t seconds, uint16_t timeoutMs, uint16_t columns, bool &fits)
{
    char buffer[PAGE_PROMPT_SIZE + 1];
    memset(buffer, '#', sizeof(buffer));
    fits = pagePromptText(usesTimeout, usesButtons, paused, seconds, timeoutMs, columns, buffer, PAGE_PROMPT_SIZE);
    if (buffer[PAGE_PROMPT_SIZE] != '#' || memchr(buffer, '\0', PAGE_PROMPT_SIZE) == nullptr)
    {
        return "WRITTEN PAST THE BUFFER";
    }
    return buffer;
}

// The same for a timeout that runs and shows `seconds`
static std::string countingPrompt(uint8_t seconds, uint16_t timeoutMs, uint16_t columns, bool &fits)
{
    return promptOf(true, true, false, seconds, timeoutMs, columns, fits);
}

static void testPagePromptText()
{
    printf("pagePromptText\n");

    // The columns of the band: 4 pixels clear of either edge, 12 pixels a
    // character in large text and 6 in small
    bool fits = false;
    CHECK(countingPrompt(5, 5000, 39, fits) == "Next in 5s - [<] Pause [>] Next" && fits, "480 pixels, large text, 39 columns: the whole message");
    CHECK(countingPrompt(5, 5000, 26, fits) == "5s [<] Pause [>] Next" && fits, "320 pixels, 26 columns: the count and both hints in full");
    CHECK(countingPrompt(5, 5000, 19, fits) == "5s [<]Pause [>]Next" && fits, "240 pixels, 19 columns: the count and both hints, compact");
    CHECK(countingPrompt(5, 5000, 20, fits) == "5s [<]Pause [>]Next" && fits, "128 pixels, small text, 20 columns: the same");
    CHECK(countingPrompt(5, 5000, 31, fits) == "Next in 5s - [<] Pause [>] Next" && fits && countingPrompt(5, 5000, 30, fits) == "5s [<] Pause [>] Next" && fits,
          "the whole message needs 31 columns");
    CHECK(countingPrompt(5, 5000, 21, fits) == "5s [<] Pause [>] Next" && fits && countingPrompt(5, 5000, 20, fits) == "5s [<]Pause [>]Next" && fits,
          "the hints in full need 21");
    CHECK(countingPrompt(5, 5000, 18, fits) == "5s [<]Pause [>]Next" && !fits, "18 columns have no room for the shortest form: it is written and reported as not fitting");
    CHECK(promptOf(true, false, false, 5, 5000, 26, fits) == "5s [<] Pause [>] Next" && fits, "a mode with the timeout alone shows the same prompt");

    // A count of two digits
    CHECK(countingPrompt(12, 12000, 39, fits) == "Next in 12s - [<] Pause [>] Next" && fits, "12 seconds, 39 columns: the whole message");
    CHECK(countingPrompt(12, 12000, 26, fits) == "12s [<] Pause [>] Next" && fits, "26 columns: the hints in full");
    CHECK(countingPrompt(12, 12000, 20, fits) == "12s [<]Pause [>]Next" && fits, "20 columns: compact");
    CHECK(countingPrompt(12, 12000, 19, fits) == "12s [<]Pause [>]Next" && !fits, "19 columns: no room, so the console goes to small text there");
    CHECK(countingPrompt(12, 12000, 38, fits) == "Next in 12s - [<] Pause [>] Next" && fits, "which has 38 columns at 240 pixels: the whole message");

    // A wait keeps its form when its count loses a digit
    CHECK(countingPrompt(9, 12000, 19, fits) == "9s [<]Pause [>]Next" && !fits, "19 columns, 9 of 12 seconds left: still reported as not fitting, so the text stays small");
    CHECK(countingPrompt(9, 9000, 19, fits) == "9s [<]Pause [>]Next" && fits, "9 of 9 seconds fit, as the count never had two digits");
    CHECK(countingPrompt(9, 12000, 21, fits) == "9s [<]Pause [>]Next" && fits && countingPrompt(10, 12000, 21, fits) == "10s [<]Pause [>]Next" && fits,
          "21 columns, 12 seconds: compact at 9 as it was at 10");
    CHECK(countingPrompt(9, 12000, 31, fits) == "9s [<] Pause [>] Next" && fits && countingPrompt(9, 12000, 32, fits) == "Next in 9s - [<] Pause [>] Next" && fits,
          "31 columns: the hints in full at 9 as at 10; 32 have room for the whole message all the way");

    // A held timeout, and a mode without one
    CHECK(promptOf(true, true, true, 0, 5000, 19, fits) == "Paused - [>] Next" && fits, "a held timeout, 19 columns: Paused and the one hint, in full");
    CHECK(promptOf(true, false, true, 3, 5000, 17, fits) == "Paused - [>] Next" && fits, "it needs 17 columns, and shows no count whatever was left");
    CHECK(promptOf(true, true, true, 0, 5000, 16, fits) == "Paused - [>]Next" && fits, "16 columns: compact");
    CHECK(promptOf(true, true, true, 0, 5000, 15, fits) == "Paused - [>]Next" && !fits, "15 columns: no room");
    CHECK(promptOf(false, true, false, 0, 5000, 10, fits) == "[Any] Next" && fits, "button mode, 10 columns: the hint alone");
    CHECK(promptOf(false, true, false, 0, 5000, 9, fits) == "[Any]Next" && fits && promptOf(false, true, false, 0, 5000, 8, fits) == "[Any]Next" && !fits,
          "9 columns: compact; 8: no room");
    CHECK(promptOf(false, true, true, 7, 12000, 10, fits) == "[Any] Next" && fits, "button mode has no count and no hold, whatever is left over from another mode");
    CHECK(promptOf(false, false, false, 0, 5000, 20, fits) == "" && fits, "a mode that listens to nothing has no prompt");

    // Every count of every length of wait, on the bands of the panels: 240
    // pixels (19 columns in large text, 38 in small), 320 pixels (26), 480
    // pixels (39) and 128 pixels (20, small text)
    bool whole240 = true, whole320 = true, whole480 = true, whole128 = true, sameForm = true, inBuffer = true;
    for (uint32_t timeout = 0; timeout <= 65535; timeout += (timeout < 12000) ? 250 : 1787)
    {
        const uint8_t first = pageWaitSeconds(0, (uint16_t)timeout);
        bool startsLarge = false;
        countingPrompt(first, (uint16_t)timeout, 19, startsLarge);
        for (uint8_t seconds = first; seconds >= 1; seconds--)
        {
            const std::string digits = std::to_string(seconds);

            // 240 pixels: large text where the wait fits it, else small, and the same all the way
            bool large = false, small = false;
            const std::string at19 = countingPrompt(seconds, (uint16_t)timeout, 19, large);
            const std::string at38 = countingPrompt(seconds, (uint16_t)timeout, 38, small);
            if (large != startsLarge) sameForm = false;
            if (large ? (at19 != digits + "s [<]Pause [>]Next") : (!small || at38 != "Next in " + digits + "s - [<] Pause [>] Next")) whole240 = false;

            if (countingPrompt(seconds, (uint16_t)timeout, 26, fits) != digits + "s [<] Pause [>] Next" || !fits) whole320 = false;
            if (countingPrompt(seconds, (uint16_t)timeout, 39, fits) != "Next in " + digits + "s - [<] Pause [>] Next" || !fits) whole480 = false;
            if (countingPrompt(seconds, (uint16_t)timeout, 20, fits) != digits + "s [<]Pause [>]Next" || !fits) whole128 = false;
            if (at19 == "WRITTEN PAST THE BUFFER" || at38 == "WRITTEN PAST THE BUFFER") inBuffer = false;
        }
    }
    CHECK(whole240, "240 pixels, every wait and count: count and both hints compact in large text, or the whole message in small text; nothing cut");
    CHECK(sameForm, "and a wait keeps the text size it started with");
    CHECK(whole320, "320 pixels: the count and both hints in full, in large text, for every count");
    CHECK(whole480, "480 pixels: the whole message for every count");
    CHECK(whole128, "128 pixels: count and both hints compact, for every count");
    CHECK(inBuffer, "nothing is written past the buffer");

    // The buffer
    CHECK(strlen("Next in 255s - [<] Pause [>] Next") + 1 == PAGE_PROMPT_SIZE, "PAGE_PROMPT_SIZE holds the longest prompt there can be and its terminator");
    CHECK(countingPrompt(255, 5000, 60, fits) == "Next in 255s - [<] Pause [>] Next" && fits, "a count of three digits, which no timeout gives, is written in full");
    CHECK(countingPrompt(100, 5000, 23, fits) == "100s [<] Pause [>] Next" && fits && countingPrompt(0, 5000, 23, fits) == "0s [<] Pause [>] Next", "100 and 0 are written as they are");
    char small[PAGE_PROMPT_SIZE - 1];
    memset(small, '#', sizeof(small));
    CHECK(!pagePromptText(true, true, false, 5, 5000, 39, small, sizeof(small)) && small[0] == '\0' && small[1] == '#',
          "a buffer shorter than PAGE_PROMPT_SIZE takes an empty text and is reported as not fitting");
    CHECK(!pagePromptText(true, true, false, 5, 5000, 39, nullptr, PAGE_PROMPT_SIZE), "no buffer: nothing is written");
    char untouched[2] = {'#', '#'};
    CHECK(!pagePromptText(true, true, false, 5, 5000, 39, untouched, 0) && untouched[0] == '#', "a buffer of no size is not written to");
}

static void testCountdownBarValue()
{
    printf("countdownBarValue\n");

    // A twentieth of the bar for each twentieth of the time
    CHECK(countdownBarValue(0, 5000) == 5, "a countdown of 5 seconds shows 5 as it starts, so that it is seen at once");
    CHECK(countdownBarValue(249, 5000) == 5 && countdownBarValue(250, 5000) == 10, "and 10 after 250 ms");
    CHECK(countdownBarValue(2500, 5000) == 55, "55 at half time");
    CHECK(countdownBarValue(4749, 5000) == 95 && countdownBarValue(4750, 5000) == 100, "the bar is full for the last twentieth");
    CHECK(countdownBarValue(4999, 5000) == 100 && countdownBarValue(5000, 5000) == 100 && countdownBarValue(0xFFFFFFFFul, 5000) == 100, "and stays full from there on");

    bool stepped = true, rising = true, steps = true;
    static const uint32_t DURATIONS[] = {20, 21, 39, 40, 100, 999, 1000, 3000, 5000, 5010, 65535, 86400000ul};
    for (uint32_t duration : DURATIONS)
    {
        uint8_t previous = 0;
        uint8_t seen = 0;
        const uint32_t stride = (duration > 100000ul) ? 9973 : 1;
        for (uint32_t elapsed = 0; elapsed < duration; elapsed += stride)
        {
            const uint8_t value = countdownBarValue(elapsed, duration);
            if (value < 5 || value > 100 || value % 5 != 0) stepped = false;
            if (value < previous) rising = false;
            if (value != previous) seen++;
            previous = value;
        }
        if (seen != 20) steps = false;
    }
    CHECK(stepped, "12 durations from 20 ms to a day: always 5 to 100 in steps of 5, never 0");
    CHECK(rising, "the bar never goes back");
    CHECK(steps, "and each shows all 20 steps, so the bar is drawn 20 times however long the countdown is");

    // Durations too short to divide, and the longest
    CHECK(countdownBarValue(0, 0) == 100 && countdownBarValue(0, 19) == 100, "a countdown shorter than 20 ms is full at once, and divides by nothing");
    CHECK(countdownBarValue(0, 20) == 5 && countdownBarValue(19, 20) == 100, "20 ms: a step for each millisecond");
    CHECK(countdownBarValue(0, 0xFFFFFFFFul) == 5 && countdownBarValue(0x80000000ul, 0xFFFFFFFFul) == 55 && countdownBarValue(0xFFFFFFFEul, 0xFFFFFFFFul) == 100,
          "49 days: 5, 55 at half time and 100 at the end, where a percentage in 32 bits would overflow");
}

// A ring of lines as LoggerScreen keeps one: the slots, and what says where
// the lines are. A line is added the way the screen adds one: room is made,
// the line the ring gives up is released, and the new line is stored only
// when there is memory for it.
struct TestRing
{
    std::vector<std::string> slots; // An empty slot holds no line
    uint16_t head;
    uint16_t count;

    explicit TestRing(uint16_t size) : slots(size), head(0), count(0) {}

    void add(const std::string &line, bool hasMemory = true)
    {
        const uint16_t size = (uint16_t)slots.size();
        if (ringMakeRoom(size, count))
        {
            slots[head].clear();
        }
        if (hasMemory)
        {
            slots[head] = line;
            ringStored(size, head, count);
        }
    }

    // The lines from the oldest on, with '|' between them; '?' for a slot that holds none
    std::string replay() const
    {
        std::string lines;
        for (uint16_t index = 0; index < count; index++)
        {
            const std::string &line = slots[ringSlot((uint16_t)slots.size(), head, count, index)];
            lines += (index > 0 ? "|" : "") + (line.empty() ? std::string("?") : line);
        }
        return lines;
    }
};

static void testRing()
{
    printf("ring: the lines a logger screen keeps\n");

    TestRing ring(4);
    CHECK(ring.count == 0 && ring.replay() == "", "an empty ring holds nothing");

    ring.add("A");
    ring.add("B");
    ring.add("C");
    CHECK(ring.count == 3 && ring.replay() == "A|B|C", "lines come back in the order they were added");

    ring.add("lost", false);
    CHECK(ring.count == 3 && ring.replay() == "A|B|C", "a line there is no memory for leaves a ring with room as it was");

    ring.add("D");
    ring.add("E");
    CHECK(ring.count == 4 && ring.replay() == "B|C|D|E", "a full ring gives up its oldest line for a new one");

    // The oldest line is released before the new one is allocated, so that
    // its memory is there for it. A line that still finds none is lost with
    // the one that made room: the ring then holds one line fewer, and says so.
    ring.add("lost", false);
    CHECK(ring.count == 3, "a full ring that could not store a line holds one line fewer");
    CHECK(ring.replay() == "C|D|E", "and comes back without the slot that was emptied, oldest line first");

    ring.add("F");
    CHECK(ring.count == 4 && ring.replay() == "C|D|E|F", "the next line fills that slot and the ring is full again");

    ring.add("lost", false);
    ring.add("lost", false);
    CHECK(ring.count == 3 && ring.replay() == "D|E|F", "a second line without memory takes nothing more: the ring has room by then");

    TestRing one(1);
    one.add("A");
    one.add("B");
    CHECK(one.count == 1 && one.replay() == "B", "a ring of one slot holds the last line");
    one.add("lost", false);
    CHECK(one.count == 0 && one.replay() == "", "and nothing after a line it had no memory for");

    // 16 bits: the sums of a slot and a count pass 65535 in a large ring
    uint16_t head = 2;
    uint16_t count = 65535;
    CHECK(ringSlot(65535, head, count, 0) == 2 && ringSlot(65535, head, count, 65534) == 1, "a full ring of 65535 slots starts at its head and ends in the slot before it");
    CHECK(ringSlot(65535, 2, 3, 0) == 65534 && ringSlot(65535, 2, 3, 2) == 1, "three lines before slot 2 lie in the last slot and the first two");
    ringStored(65535, head, count);
    CHECK(head == 3 && count == 65535, "the head moves on and a full ring stays full");
    head = 65534;
    ringStored(65535, head, count);
    CHECK(head == 0, "behind the last slot the head is back at the first");
}

int main()
{
    testNormalizePath();
    testPathIsWithin();
    testNormalizeRootPath();
    testHeapHasRoom();
    testHeapBlockClearOfStack();
    testPathNamesFile();
    testPathToUpperCase();
    testSaturatingSubtract();
    testCenteredOffset();
    testOverlayTextY();
    testRowsOverlap();
    testConfirmLayout();
    testStepIndex();
    testEnabledIndex();
    testPageMaths();
    testListPage();
    testListWindow();
    testListWindowEdges();
    testFormatListPosition();
    testHeaderSplit();
    testHeaderRefresh();
    testHexViewLayout();
    testRgb565Luminance();
    testPageWaitStep();
    testPinUseOf();
    testFooterLabelSlot();
    testConsoleCharStep();
    testConsoleLineTop();
    testPageFullStep();
    testConsolePaging();
    testAreaTextPosition();
    testIsListedEntryName();
    testFitPathTail();
    testCopyStringAt();
    testFreeStringList();
    testCopyText();
    testFormatFileSize();
    testTextFit();
    testRowValueWidth();
    testButtonWindowOf();
    testWrappedLine();
    testLabelPairFit();
    testHints();
    testHeaderTextSize();
    testPathBaseName();
    testTextWholeColumns();
    testViewerStatus();
    testViewerStatusSize();
    testHexRow();
    testDumpRow();
    testDumpRowLength();
    testIsPrintableAscii();
    testPageHasNext();
    testActionAlongStrongerAxis();
    testUITexts();
    testTextPageIndex();
    testTextPageIndexLineEnds();
    testPercentOf();
    testProgressBarWidth();
    testPageCountdown();
    testPagePromptText();
    testCountdownBarValue();
    testRing();

    return checkSummary();
}
