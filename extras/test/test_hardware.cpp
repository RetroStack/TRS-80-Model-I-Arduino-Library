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

int main()
{
    testChunkLengthFullAddressSpace();

    return checkSummary();
}
