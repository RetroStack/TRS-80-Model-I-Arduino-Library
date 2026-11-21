/*
 * test_SDCard.cpp - Native tests for the SD mount helper
 *
 * SDCard.cpp is compiled as it is, against a card that lives in this file. The
 * card behaves the way the SD library does where it matters to the helper:
 *
 * - It answers nothing until begin() has initialised it, and taking it out of
 *   the slot loses that initialisation.
 * - The library keeps the one block it read last. A read of that block does
 *   not go to the card, so looking a file up in a directory block that is
 *   still held succeeds on a card that no longer answers.
 * - peek() on a file that never opened returns 0, not -1.
 * - An empty path opens the top folder, and a null path is read through.
 *
 * Run with: make -C extras/test
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "SDCard.h"
#include "check.h"
#include <cstring>

// ---------- The card in the slot ----------

enum Block
{
    NO_BLOCK,
    DIRECTORY_BLOCK, // Holds the entry of "FILE.TXT", if there is one
    DATA_BLOCK       // Holds the content of "FILE.TXT"
};

struct FakeCard
{
    bool inserted;    // A card is in the slot
    bool initialised; // begin() has run since the card went in
    bool hasFile;     // "FILE.TXT" is on the card
    bool fileIsEmpty; // "FILE.TXT" has no content

    Block held;         // The block the library read last
    bool heldHasFile;   // What the directory block said when it was read
    bool heldFileEmpty; // And whether it said the file was empty

    int begins;       // Calls to SD.begin()
    int opens;        // Calls to SD.open()
    int nullPaths;    // Calls to SD.open() with a null path, which the library would read through
    int openFiles;    // Files opened and not yet closed
    uint8_t lastPin;  // Chip select pin of the last begin()
    uint8_t lastMode; // Mode of the last open()
};

static FakeCard card;

// A card with a non-empty FILE.TXT, in the slot, never mounted
static void freshCard()
{
    card = FakeCard();
    card.inserted = true;
    card.hasFile = true;
}

// Take the card out and put it back: it is there, but no longer initialised
static void pullAndReinsert()
{
    card.initialised = false;
}

static void pull()
{
    card.inserted = false;
    card.initialised = false;
}

// Read a block through the library's one-block cache
static bool readBlock(Block block)
{
    if (card.held == block)
    {
        return true;
    }

    if (!card.initialised)
    {
        return false;
    }

    card.held = block;
    if (block == DIRECTORY_BLOCK)
    {
        card.heldHasFile = card.hasFile;
        card.heldFileEmpty = card.fileIsEmpty;
    }
    return true;
}

SDClass SD;

bool SDClass::begin(uint8_t csPin)
{
    card.begins++;
    card.lastPin = csPin;
    card.initialised = card.inserted;
    if (card.initialised)
    {
        card.held = NO_BLOCK; // Mounting reads the boot sector
    }
    return card.initialised;
}

File SDClass::open(const char *filepath, uint8_t mode)
{
    card.opens++;
    card.lastMode = mode;

    if (filepath == nullptr)
    {
        card.nullPaths++;
        return File(false);
    }

    if (!readBlock(DIRECTORY_BLOCK))
    {
        return File(false);
    }

    // The library takes a path with no name in it for the top folder
    if (filepath[0] == '\0')
    {
        card.openFiles++;
        return File(true);
    }

    bool found = card.heldHasFile && strcmp(filepath, "FILE.TXT") == 0;
    if (!found && mode == FILE_WRITE && strcmp(filepath, "FILE.TXT") == 0)
    {
        // FILE_WRITE creates what is not there, which writes to the card
        if (!card.initialised)
        {
            return File(false);
        }
        card.hasFile = card.heldHasFile = true;
        card.fileIsEmpty = card.heldFileEmpty = true;
        found = true;
    }

    if (found)
    {
        card.openFiles++;
    }
    return File(found);
}

int File::peek()
{
    if (!_isOpen)
    {
        return 0;
    }

    if (card.heldFileEmpty || !readBlock(DATA_BLOCK))
    {
        return -1;
    }
    return 'x';
}

void File::close()
{
    if (_isOpen)
    {
        _isOpen = false;
        card.openFiles--;
    }
}

// ---------- Tests ----------

static void testMountsOnceAndRemembers()
{
    printf("mounts once and remembers\n");
    freshCard();
    SDCardClass sd;

    CHECK(!sd.isMounted(), "nothing is remembered before the first use");
    CHECK(card.begins == 0, "constructing the helper does not touch the card");

    File first = sd.open("FILE.TXT", FILE_READ);
    CHECK(first, "the first open mounts the card and opens the file");
    CHECK(card.begins == 1, "the first open mounts exactly once");
    CHECK(card.lastPin == sd.getSelectPin(), "the card is mounted with the pin the helper reports");
    CHECK(sd.getSelectPin() == 49, "the shield's SD slot is selected by pin 49");
    CHECK(sd.isMounted(), "a successful mount is remembered");
    CHECK(card.opens == 1, "a file on a mount made for it is opened once");

    File second = sd.open("FILE.TXT", FILE_READ);
    File third = sd.open("FILE.TXT", FILE_READ);
    CHECK(second && third, "later opens succeed");
    CHECK(card.begins == 1, "later opens do not mount again");
    CHECK(card.opens == 3, "a file read on a remembered mount is opened once per call");
    CHECK(card.openFiles == 3, "and every file handed out is still open");

    CHECK(sd.mount(), "mount() succeeds on a remembered mount");
    CHECK(card.begins == 1, "mount() does not touch the card while a mount is remembered");
}

static void testMountWithoutOpen()
{
    printf("mount() without open()\n");
    freshCard();
    SDCardClass sd;

    CHECK(sd.mount(), "mount() mounts when nothing is remembered");
    CHECK(card.begins == 1 && sd.isMounted(), "and remembers it");

    freshCard();
    pull();
    SDCardClass empty;
    CHECK(!empty.mount(), "mount() fails with no card");
    CHECK(!empty.isMounted(), "a failed mount is not remembered");
    CHECK(!empty.mount(), "mount() fails again");
    CHECK(card.begins == 2, "every mount() tries the card while nothing is remembered");
}

// The library holds the directory block: the lookup alone would succeed
static void testSwapWithDirectoryBlockHeld()
{
    printf("card pulled and put back, directory block still held\n");
    freshCard();
    SDCardClass sd;
    sd.open("FILE.TXT", FILE_READ).close();
    CHECK(card.held == DIRECTORY_BLOCK, "the library holds the directory block after the lookup");

    pullAndReinsert();

    File file = sd.open("FILE.TXT", FILE_READ);
    CHECK(file, "the open succeeds on the card that was put back");
    CHECK(card.initialised, "and the file it returns is on an initialised card");
    CHECK(card.begins == 2, "the card was mounted exactly once more");
    CHECK(card.openFiles == 1, "only the file handed out is open");
    CHECK(sd.isMounted(), "the new mount is remembered");

    File next = sd.open("FILE.TXT", FILE_READ);
    CHECK(next && card.begins == 2, "the next open uses the new mount");
}

// The library holds a data block: the lookup itself fails
static void testSwapWithDataBlockHeld()
{
    printf("card pulled and put back, data block still held\n");
    freshCard();
    SDCardClass sd;
    sd.open("FILE.TXT", FILE_READ).close();
    sd.open("FILE.TXT", FILE_READ).close();
    CHECK(card.held == DATA_BLOCK, "the library holds a data block after a read on a remembered mount");

    pullAndReinsert();

    File file = sd.open("FILE.TXT", FILE_READ);
    CHECK(file && card.initialised, "the open succeeds on an initialised card");
    CHECK(card.begins == 2, "after exactly one more mount");
    CHECK(card.openFiles == 1, "only the file handed out is open");
}

static void testSwappedForCardWithoutTheFile()
{
    printf("card swapped for one without the file\n");
    freshCard();
    SDCardClass sd;
    sd.open("FILE.TXT", FILE_READ).close();

    pullAndReinsert();
    card.hasFile = false;

    File file = sd.open("FILE.TXT", FILE_READ);
    CHECK(!file, "a file the new card does not have is not opened from memory");
    CHECK(sd.isMounted(), "the new card is mounted all the same");
    CHECK(card.begins == 2, "after exactly one more mount");
    CHECK(card.openFiles == 0, "nothing is left open");
}

static void testCardRemoved()
{
    printf("card removed\n");
    freshCard();
    SDCardClass sd;
    sd.open("FILE.TXT", FILE_READ).close();

    pull();
    File file = sd.open("FILE.TXT", FILE_READ);
    CHECK(!file, "the open fails without a card");
    CHECK(!sd.isMounted(), "the mount is forgotten");
    CHECK(card.begins == 2, "one attempt to mount again, no more");
    CHECK(card.openFiles == 0, "nothing is left open");

    int opensBefore = card.opens;
    File again = sd.open("FILE.TXT", FILE_READ);
    CHECK(!again && card.begins == 3, "the next open tries the card again");
    CHECK(card.opens == opensBefore, "and does not ask an unmounted card for the file");

    card.inserted = true;
    File back = sd.open("FILE.TXT", FILE_READ);
    CHECK(back && sd.isMounted(), "a card put in later is mounted by the next open");
}

static void testMissingFile()
{
    printf("file that is not on the card\n");
    freshCard();
    SDCardClass sd;

    File fresh = sd.open("NONE.TXT", FILE_READ);
    CHECK(!fresh, "a missing file does not open");
    CHECK(card.begins == 1 && card.opens == 1, "a mount made for this open is not made twice");
    CHECK(sd.isMounted(), "the card stays mounted when only the file is missing");

    File remembered = sd.open("NONE.TXT", FILE_READ);
    CHECK(!remembered, "a missing file does not open on a remembered mount either");
    CHECK(card.begins == 2, "the remembered mount is checked with one fresh mount");
    CHECK(card.opens == 3, "and the open is retried once, not repeatedly");
    CHECK(sd.isMounted(), "the card is still mounted afterwards");
    CHECK(card.openFiles == 0, "nothing is left open");
}

static void testEmptyFile()
{
    printf("file with no content\n");
    freshCard();
    card.fileIsEmpty = true;
    SDCardClass sd;
    sd.mount();

    File file = sd.open("FILE.TXT", FILE_READ);
    CHECK(file, "an empty file opens");
    CHECK(card.begins == 2, "after a fresh mount, because an empty file cannot show that the card answers");
    CHECK(card.openFiles == 1, "only the file handed out is open");
}

static void testRemountProbesEveryTime()
{
    printf("remount() asks the card every time\n");
    freshCard();
    SDCardClass sd;

    CHECK(sd.remount(), "remount() finds the card");
    CHECK(sd.remount(), "and finds it again");
    CHECK(card.begins == 2, "each remount() initialises the card, remembered or not");
    CHECK(sd.isMounted(), "a successful remount() is remembered");

    File file = sd.open("FILE.TXT", FILE_READ);
    CHECK(file && card.begins == 2, "open() uses the mount remount() made");

    pull();
    CHECK(!sd.remount(), "remount() reports a missing card");
    CHECK(!sd.isMounted(), "and forgets the mount");
}

static void testWriteMode()
{
    printf("open for writing\n");
    freshCard();
    card.hasFile = false;
    SDCardClass sd;

    File created = sd.open("FILE.TXT", FILE_WRITE);
    CHECK(created, "FILE_WRITE creates the file");
    CHECK(card.lastMode == FILE_WRITE, "the mode reaches the SD library unchanged");
    created.close();

    // Something is written to it; closing the file leaves its directory block held
    card.fileIsEmpty = card.heldFileEmpty = false;
    card.held = DIRECTORY_BLOCK;

    File appended = sd.open("FILE.TXT", FILE_WRITE);
    CHECK(appended, "the file opens for writing again");
    CHECK(card.lastMode == FILE_WRITE, "in the mode that was asked for");
    CHECK(card.begins == 1, "without another mount while the card answers");
    CHECK(card.openFiles == 1, "and only the file handed out is open");
    appended.close();
    CHECK(card.held == DIRECTORY_BLOCK, "the library holds the directory block after the file is opened for writing");

    pullAndReinsert();

    File afterSwap = sd.open("FILE.TXT", FILE_WRITE);
    CHECK(afterSwap && card.initialised, "a write after the card was put back lands on an initialised card");
    CHECK(card.lastMode == FILE_WRITE, "in the mode that was asked for");
    CHECK(card.begins == 2, "after exactly one more mount");
    CHECK(card.openFiles == 1, "and only the file handed out is open");
}

// What a String that could not be allocated hands over as a path
static void testNoPath()
{
    printf("no path\n");
    static const char *const paths[] = {nullptr, ""};
    static const uint8_t modes[] = {FILE_READ, FILE_WRITE};

    for (const char *path : paths)
    {
        const bool isNull = (path == nullptr);

        for (uint8_t mode : modes)
        {
            const bool reading = (mode == FILE_READ);

            // Nothing mounted yet
            freshCard();
            SDCardClass sd;
            File file = sd.open(path, mode);
            CHECK(!file, isNull ? (reading ? "a null path opens nothing for reading" : "a null path opens nothing for writing")
                                : (reading ? "an empty path opens nothing for reading, not the top folder" : "an empty path opens nothing for writing"));
            CHECK(card.begins == 0 && card.opens == 0 && card.nullPaths == 0, "and the card is not touched for it");
            CHECK(!sd.isMounted() && card.openFiles == 0, "nothing is mounted and nothing left open");

            // On a remembered mount
            freshCard();
            SDCardClass mounted;
            mounted.mount();
            File again = mounted.open(path, mode);
            CHECK(!again, "the same on a remembered mount");
            CHECK(card.begins == 1 && card.opens == 0 && card.nullPaths == 0, "where the card is not touched either");
            CHECK(mounted.isMounted(), "and the mount stays remembered: no path says nothing about the card");
            CHECK(card.openFiles == 0, "nothing is left open");

            File real = mounted.open("FILE.TXT", FILE_READ);
            CHECK(real && card.begins == 1, "a file opens afterwards without another mount");
        }
    }
}

int main()
{
    testMountsOnceAndRemembers();
    testMountWithoutOpen();
    testSwapWithDirectoryBlockHeld();
    testSwapWithDataBlockHeld();
    testSwappedForCardWithoutTheFile();
    testCardRemoved();
    testMissingFile();
    testEmptyFile();
    testRemountProbesEveryTime();
    testWriteMode();
    testNoPath();

    return checkSummary();
}
