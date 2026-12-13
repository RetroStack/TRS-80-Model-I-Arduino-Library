/*
 * SDCard.cpp - Mount state and chip select pin of the shield's SD card slot
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

// Built only into a sketch that brings the SD library in, by including
// SDCard.h or another header that includes SD.h. The test comes before every
// include of SD.h: avr-gcc 7.3 skips an #include of a header that an earlier
// __has_include did not find (GCC bug 80753), and arduino-cli would then not
// add the library to the build. CONTRIBUTING.md has the rule.
#if __has_include(<SD.h>)

#include "SDCard.h"
#include "FlashBuffer.h"

constexpr uint8_t SDCardClass::SELECT_PIN;

// cardStatusText() of utils.cpp, which the file screens map a status with,
// takes it as its value, so that utils needs no SD library
static_assert(SD_CARD_STATUS_OK == 0 && SD_CARD_STATUS_NO_CARD == 1 && SD_CARD_STATUS_CARD_ERROR == 2 && SD_CARD_STATUS_NO_FAT_VOLUME == 3,
              "cardStatusText() maps the status by these values");

// The end of the line that Model1, Video and SDCardLogger log for a file the
// SD library does not open for writing. It opens a path only when every part
// of it is an 8.3 name and every folder in it exists, and does not say which
// of them failed.
const char SDCardClass::FOR_WRITING_HINT[] PROGMEM = " for writing (8.3 names only, in a folder that exists)";

// Define global instance
SDCardClass SDCard;

// Get SD card chip select pin number
uint8_t SDCardClass::getSelectPin() const
{
    return SELECT_PIN;
}

// Mount the card unless a mount is remembered
bool SDCardClass::mount()
{
    return _mounted || remount();
}

// Mount the card again, whatever is remembered
//
// The SD library reads the card through one block it keeps, across mounts and
// swaps. A mount that succeeds empties it, so that a card swapped in later is
// read from its own blocks, not from those of this one.
bool SDCardClass::remount()
{
    _mounted = SD.begin(SELECT_PIN);
    if (_mounted)
    {
        SdVolume::cacheClear();
    }
    return _mounted;
}

// Check if a mount is remembered
bool SDCardClass::isMounted() const
{
    return _mounted;
}

// Get what the card in the slot amounts to
SDCardStatus SDCardClass::getStatus()
{
    if (_mounted)
    {
        return SD_CARD_STATUS_OK;
    }

    // SD.begin() does not say why it fails, so the card is asked by itself,
    // below the file system. Nothing answers the first command when the slot
    // is empty; a card that gives up later in its initialisation is faulty.
    Sd2Card card;
    if (!card.init(SPI_HALF_SPEED, SELECT_PIN))
    {
        return (card.errorCode() == SD_CARD_ERROR_CMD0) ? SD_CARD_STATUS_NO_CARD : SD_CARD_STATUS_CARD_ERROR;
    }

    // The card answers. Whether it holds a volume is what a mount shows. The
    // volume is not looked at from here: the SD library keeps one pointer to
    // the card of the volume it read last, and that has to stay its own card.
    if (remount())
    {
        return SD_CARD_STATUS_OK;
    }

    // A mount fails on every card while the block the SD library keeps is
    // block 0 of a card it could not mount, such as a blank or an exFAT one,
    // so the block is emptied and the card mounted once more. Emptying it
    // writes a block the library changed back first. With no card to take
    // it that write fails, the block stays marked as changed and its number
    // is lost, and every later mount fails until reset. That is why the
    // block is emptied only here, where the card has just answered, and
    // after a mount that succeeded.
    SdVolume::cacheClear();
    return remount() ? SD_CARD_STATUS_OK : SD_CARD_STATUS_NO_FAT_VOLUME;
}

// Get a status as text held in flash
//
// One test after the other: the compiler turns a switch over the four into a
// table of pointers, which it keeps in RAM.
const __FlashStringHelper *SDCardClass::getStatusText(SDCardStatus status) const
{
    if (status == SD_CARD_STATUS_OK)
    {
        return F("card mounted");
    }
    if (status == SD_CARD_STATUS_NO_CARD)
    {
        return F("no card");
    }
    if (status == SD_CARD_STATUS_CARD_ERROR)
    {
        return F("card error");
    }
    return F("no FAT volume");
}

// Open a file, mounting the card as needed
File SDCardClass::open(const char *path, uint8_t mode)
{
    // No path names no file: a String that could not be allocated hands one
    // over. The SD library would read through a null pointer, and opens the
    // top folder for an empty path. The card is left alone and the mount as
    // it is remembered, as this says nothing about either.
    if (path == nullptr || path[0] == '\0')
    {
        return File();
    }

    if (_mounted)
    {
        // A remembered mount is trusted only once the card has answered. The
        // SD library keeps the last block it read and searches a directory in
        // that copy when it can, so an open alone can succeed on a card that
        // was pulled and put back. Reading one byte as well always reaches the
        // card: the directory entry and the data are never in the same block.
        File probe = SD.open(path, FILE_READ);
        if (probe && probe.peek() >= 0)
        {
            if (mode == FILE_READ)
            {
                return probe;
            }
        }
        else
        {
            // The mount is stale, or the file is missing or empty and proves
            // nothing. Forget the mount; one attempt on a fresh mount decides.
            _mounted = false;
        }
        probe.close();
    }

    if (!mount())
    {
        return File();
    }

    return SD.open(path, mode);
}

// Open a file named by an Arduino String object
File SDCardClass::open(String path, uint8_t mode)
{
    return open(path.c_str(), mode);
}

// Open a file named by a FlashString
File SDCardClass::openF(const __FlashStringHelper *path, uint8_t mode)
{
    // The SD library takes the path from RAM. A path that cannot be copied is
    // refused like a null one.
    FlashBuffer copy(path);
    return open(copy.c_str(), mode);
}

#endif // __has_include(<SD.h>)
