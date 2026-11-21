/*
 * SDCard.cpp - Mount state and chip select pin of the shield's SD card slot
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "SDCard.h"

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
