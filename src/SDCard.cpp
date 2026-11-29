/*
 * SDCard.cpp - Mount state and chip select pin of the shield's SD card slot
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "SDCard.h"
#include "FlashBuffer.h"

constexpr uint8_t PIN_SD_SELECT = 49; // SD card chip select pin

// Define global instance
SDCardClass SDCard;

// Get SD card chip select pin number
uint8_t SDCardClass::getSelectPin() const
{
    return PIN_SD_SELECT;
}

// Mount the card unless a mount is remembered
bool SDCardClass::mount()
{
    return _mounted || remount();
}

// Mount the card again, whatever is remembered
bool SDCardClass::remount()
{
    _mounted = SD.begin(PIN_SD_SELECT);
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
    if (!card.init(SPI_HALF_SPEED, PIN_SD_SELECT))
    {
        return (card.errorCode() == SD_CARD_ERROR_CMD0) ? SD_CARD_STATUS_NO_CARD : SD_CARD_STATUS_CARD_ERROR;
    }

    // The card answers. Whether it holds a volume is what a mount shows. The
    // volume is not looked at from here: the SD library keeps one pointer to
    // the card of the volume it read last, and that has to stay its own card.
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
