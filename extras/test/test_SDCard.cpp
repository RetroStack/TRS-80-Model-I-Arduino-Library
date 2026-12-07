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
 * - begin() reads block 0 through that cache, which it does not clear: a
 *   block 0 still held from the card before decides whether the card in the
 *   slot mounts. SdVolume::cacheClear() forgets the block held.
 * - peek() on a file that never opened returns 0, not -1.
 * - An empty path opens the top folder, and a null path is read through.
 * - begin() says only that it failed. Why shows below the file system: an
 *   empty slot does not answer the first command, a faulty card gives up
 *   later, and a card that answers may still hold no volume to mount.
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
    BOOT_BLOCK,      // Block 0, which says whether the card holds a volume
    DIRECTORY_BLOCK, // Holds the entry of "FILE.TXT", if there is one
    DATA_BLOCK       // Holds the content of "FILE.TXT"
};

struct FakeCard
{
    bool inserted;    // A card is in the slot
    bool initialised; // begin() has run since the card went in
    bool hasFile;     // "FILE.TXT" is on the card
    bool fileIsEmpty; // "FILE.TXT" has no content
    bool faulty;      // The card answers the first command and gives up after it
    bool unformatted; // The card works, and holds no volume the library can mount

    Block held;         // The block the library read last
    bool heldVolume;    // What block 0 said when it was read: whether its card holds a volume
    bool heldHasFile;   // What the directory block said when it was read
    bool heldFileEmpty; // And whether it said the file was empty

    std::string calls; // SD.begin() as B and SdVolume::cacheClear() as C, in the order they came
    int clears;        // Calls to SdVolume::cacheClear()

    int begins;       // Calls to SD.begin()
    int opens;        // Calls to SD.open()
    int nullPaths;    // Calls to SD.open() with a null path, which the library would read through
    int openFiles;    // Files opened and not yet closed
    int probes;       // Times the card was initialised below the file system, without a mount
    uint8_t lastPin;  // Chip select pin of the last begin()
    uint8_t lastMode; // Mode of the last open()
    uint8_t probePin; // Chip select pin of the last initialisation without a mount
};

static FakeCard card;

// What initialising the card below the file system comes to
static uint8_t cardAnswer(uint8_t chipSelectPin)
{
    card.probes++;
    card.probePin = chipSelectPin;

    if (!card.inserted)
    {
        return SD_CARD_ERROR_CMD0;
    }
    return card.faulty ? 0x08 : 0; // SD_CARD_ERROR_ACMD41: the card does not leave its idle state
}

// A card with a non-empty FILE.TXT, in the slot, never mounted
static void freshCard()
{
    card = FakeCard();
    card.inserted = true;
    card.hasFile = true;
    sd2CardAnswer() = cardAnswer;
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
    card.calls += 'B';
    card.lastPin = csPin;
    card.initialised = card.inserted && !card.faulty;
    if (!card.initialised)
    {
        return false;
    }

    // Mounting reads block 0 through the cache
    if (card.held != BOOT_BLOCK)
    {
        card.held = BOOT_BLOCK;
        card.heldVolume = !card.unformatted;
    }
    return card.heldVolume;
}

// No test here leaves a changed block in the cache, so there is nothing to
// write back before the block is forgotten
uint8_t *SdVolume::cacheClear()
{
    card.clears++;
    card.calls += 'C';
    card.held = NO_BLOCK;
    return nullptr;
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

// The path as an Arduino String and as a flash string, beside the C-string
static void testPathForms()
{
    printf("path as a String\n");
    freshCard();
    SDCardClass sd;

    File first = sd.open(String("FILE.TXT"), FILE_READ);
    CHECK(first, "a path given as a String mounts the card and opens the file");
    CHECK(card.begins == 1 && card.opens == 1 && sd.isMounted(), "with one mount, which is remembered, and one open");
    CHECK(card.lastMode == FILE_READ, "for reading, as asked");

    File second = sd.open(String("FILE.TXT"));
    CHECK(second && card.begins == 1 && card.lastMode == FILE_READ, "without a mode it reads, on the remembered mount");

    File written = sd.open(String("FILE.TXT"), FILE_WRITE);
    CHECK(written && card.lastMode == FILE_WRITE, "FILE_WRITE reaches the SD library unchanged");
    CHECK(card.openFiles == 3, "every file handed out is open, and no other");

    File missing = sd.open(String("NONE.TXT"), FILE_READ);
    CHECK(!missing && sd.isMounted(), "a file that is not there does not open, and the card stays mounted");

    pullAndReinsert();
    File afterSwap = sd.open(String("FILE.TXT"), FILE_READ);
    CHECK(afterSwap && card.initialised, "a card pulled and put back is mounted again for a String path as well");

    printf("path as a flash string\n");
    freshCard();
    SDCardClass flash;

    File fromFlash = flash.openF(F("FILE.TXT"), FILE_READ);
    CHECK(fromFlash, "a path given as a flash string mounts the card and opens the file");
    CHECK(card.begins == 1 && card.opens == 1 && flash.isMounted(), "with one mount, which is remembered, and one open");

    File again = flash.openF(F("FILE.TXT"));
    CHECK(again && card.begins == 1 && card.lastMode == FILE_READ, "without a mode it reads, on the remembered mount");

    File appended = flash.openF(F("FILE.TXT"), FILE_WRITE);
    CHECK(appended && card.lastMode == FILE_WRITE, "FILE_WRITE reaches the SD library unchanged");
    CHECK(card.openFiles == 3, "every file handed out is open, and no other");

    File none = flash.openF(F("NONE.TXT"));
    CHECK(!none && flash.isMounted(), "a file that is not there does not open, and the card stays mounted");

    pull();
    File gone = flash.openF(F("FILE.TXT"));
    CHECK(!gone && !flash.isMounted(), "without a card the open fails and the mount is forgotten");

    printf("no path as a String or a flash string\n");
    static const uint8_t modes[] = {FILE_READ, FILE_WRITE};
    for (uint8_t mode : modes)
    {
        const bool reading = (mode == FILE_READ);

        freshCard();
        SDCardClass fresh;
        File emptyString = fresh.open(String(""), mode);
        File emptyFlash = fresh.openF(F(""), mode);
        File nullFlash = fresh.openF(nullptr, mode);
        CHECK(!emptyString && !emptyFlash && !nullFlash, reading ? "an empty String, an empty flash string and a null one open nothing for reading" : "nor for writing");
        CHECK(card.begins == 0 && card.opens == 0 && card.nullPaths == 0, "and the card is not touched for them");
        CHECK(!fresh.isMounted() && card.openFiles == 0, "nothing is mounted and nothing left open");

        freshCard();
        SDCardClass mounted;
        mounted.mount();
        File noString = mounted.open(String(""), mode);
        File noFlash = mounted.openF(nullptr, mode);
        CHECK(!noString && !noFlash && card.begins == 1 && card.opens == 0 && card.nullPaths == 0, "the same on a remembered mount, where the card is not touched either");
        CHECK(mounted.isMounted(), "and the mount stays remembered");
    }
}

static void testStatusWhileMounted()
{
    printf("status while a mount is remembered\n");
    freshCard();
    SDCardClass sd;
    sd.mount();

    CHECK(sd.getStatus() == SD_CARD_STATUS_OK, "a mounted card is ok");
    CHECK(card.probes == 0 && card.begins == 1, "and the card is not touched to say so");

    File missing = sd.open("NONE.TXT", FILE_READ);
    CHECK(!missing && sd.getStatus() == SD_CARD_STATUS_OK, "a file that is not there leaves the card ok");

    pull();
    CHECK(sd.getStatus() == SD_CARD_STATUS_OK && card.probes == 0, "the status is what is remembered: a card pulled since is still ok");
    CHECK(!sd.remount(), "remount() notices that the card is gone");
    CHECK(sd.getStatus() == SD_CARD_STATUS_NO_CARD, "and from then on the status is no card");
}

static void testStatusAfterFailedMount()
{
    printf("status of an empty slot\n");
    freshCard();
    pull();
    SDCardClass empty;
    CHECK(!empty.mount(), "nothing mounts from an empty slot");
    CHECK(empty.getStatus() == SD_CARD_STATUS_NO_CARD, "the status is no card");
    CHECK(card.probes == 1 && card.probePin == 49, "the card was asked once, on the chip select pin of the slot");
    CHECK(card.begins == 1, "and no mount was tried on a slot that does not answer");
    CHECK(!empty.isMounted(), "nothing is remembered as mounted");

    printf("status of a card that does not answer correctly\n");
    freshCard();
    card.faulty = true;
    SDCardClass faulty;
    CHECK(!faulty.mount(), "a faulty card does not mount");
    CHECK(faulty.getStatus() == SD_CARD_STATUS_CARD_ERROR, "the status is a card error, not a missing card");
    CHECK(card.probes == 1 && card.begins == 1, "the card was asked once and no mount was tried on it");
    CHECK(!faulty.isMounted(), "nothing is remembered as mounted");

    printf("status of a card without a FAT volume\n");
    freshCard();
    card.unformatted = true;
    SDCardClass unformatted;
    CHECK(!unformatted.mount(), "a card without a FAT volume does not mount");
    CHECK(unformatted.getStatus() == SD_CARD_STATUS_NO_FAT_VOLUME, "the status is no FAT volume, not a missing card");
    CHECK(card.probes == 1 && card.begins == 3 && card.calls == "BBCB", "the card answered, and two more mounts, the second after the block cache was cleared, showed that the volume is what is missing");
    CHECK(!unformatted.isMounted(), "nothing is remembered as mounted");
    File file = unformatted.open("FILE.TXT", FILE_READ);
    CHECK(!file && card.opens == 0, "and no file is asked of it");
}

static void testStatusMountsGoodCard()
{
    printf("status of a card nothing has mounted yet\n");
    freshCard();
    SDCardClass sd;
    CHECK(sd.getStatus() == SD_CARD_STATUS_OK, "a good card is ok before anything mounted it");
    CHECK(card.probes == 1 && card.begins == 1 && sd.isMounted(), "because asking for the status mounted it");
    File file = sd.open("FILE.TXT", FILE_READ);
    CHECK(file && card.begins == 1, "files open on that mount");
    CHECK(sd.getStatus() == SD_CARD_STATUS_OK && card.probes == 1, "and the next status is the remembered one");

    printf("status after a card was put in\n");
    freshCard();
    pull();
    SDCardClass late;
    CHECK(!late.mount() && late.getStatus() == SD_CARD_STATUS_NO_CARD, "an empty slot is no card");
    card.inserted = true;
    CHECK(late.getStatus() == SD_CARD_STATUS_OK, "a card put in since is found by the next status");
    CHECK(late.isMounted() && card.begins == 2, "which mounts it");

    card.unformatted = true;
    pullAndReinsert();
    CHECK(!late.remount() && late.getStatus() == SD_CARD_STATUS_NO_FAT_VOLUME, "swapped for a card without a FAT volume, the status says so");
}

// The block cache of the SD library, which outlives a mount and a swap
static void testBlockCache()
{
    printf("the block cache across mounts\n");
    freshCard();
    SDCardClass sd;
    CHECK(sd.remount() && card.calls == "BC", "a remount() that succeeds clears the block cache after SD.begin()");
    pullAndReinsert();
    card.unformatted = true;
    CHECK(!sd.remount(), "so a card without a volume swapped in after that mount is read from its own block 0, not mounted with that of the card before");

    pull();
    card.calls.clear();
    CHECK(!sd.remount() && card.calls == "B", "a remount() that fails leaves the cache alone: a changed block in it would be written to no card, and every later mount would fail");
    CHECK(sd.getStatus() == SD_CARD_STATUS_NO_CARD && card.calls == "B", "and so does getStatus() for an empty slot");

    freshCard();
    card.faulty = true;
    SDCardClass faulty;
    CHECK(!faulty.mount() && faulty.getStatus() == SD_CARD_STATUS_CARD_ERROR && card.clears == 0, "and for a card that gives up in its initialisation");

    printf("a good card after one without a volume\n");
    freshCard();
    card.unformatted = true;
    SDCardClass swapped;
    CHECK(!swapped.mount(), "a card without a volume does not mount");
    pullAndReinsert();
    card.unformatted = false;
    card.calls.clear();
    CHECK(!swapped.mount() && card.calls == "B", "nor does a good card swapped in for it, whose mount reads block 0 from the cache, and the mount that failed leaves the cache alone");
    CHECK(swapped.getStatus() == SD_CARD_STATUS_OK && swapped.isMounted(), "getStatus() mounts that card");
    CHECK(card.probes == 1 && card.calls == "BBCBC", "the card answered, a mount from the cache failed, and the cache was cleared before one more mount, which cleared it again as it succeeded");
    File file = swapped.open("FILE.TXT", FILE_READ);
    CHECK(file && card.begins == 4, "files open on that mount");
}

static void testMountingNeverAsksForStatus()
{
    printf("mounting costs what it did\n");
    freshCard();
    SDCardClass sd;
    sd.mount();
    sd.remount();
    sd.open("FILE.TXT", FILE_READ).close();
    pullAndReinsert();
    sd.open("FILE.TXT", FILE_READ).close();
    sd.open("NONE.TXT", FILE_READ).close();
    CHECK(card.probes == 0, "mount(), remount() and open() on a card that works initialise it for the mount alone");

    pull();
    sd.remount();
    sd.mount();
    sd.open("FILE.TXT", FILE_READ).close();
    CHECK(card.probes == 0, "and when they fail they do not look for the reason: that is left to getStatus()");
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
    testPathForms();
    testStatusWhileMounted();
    testStatusAfterFailedMount();
    testStatusMountsGoodCard();
    testBlockCache();
    testMountingNeverAsksForStatus();

    return checkSummary();
}
