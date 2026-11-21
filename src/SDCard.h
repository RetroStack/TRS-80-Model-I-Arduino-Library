/*
 * SDCard.h - Mount state and chip select pin of the shield's SD card slot
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef SDCARD_H
#define SDCARD_H

#include <Arduino.h>
#include <SD.h>

// Mounts the card in the shield's slot and remembers that it did, so code that
// opens a file per operation does not initialise the card every time. open()
// trusts a remembered mount only after the card has answered, which is how a
// card that was pulled and put back is noticed.
class SDCardClass
{
private:
    bool _mounted = false; // True while a mount is remembered

public:
    uint8_t getSelectPin() const; // Get SD card chip select pin number

    bool mount();           // Mount the card unless a mount is remembered
    bool remount();         // Mount the card again whatever is remembered; false if no card answered
    bool isMounted() const; // Check if a mount is remembered, without touching the card

    File open(const char *path, uint8_t mode = FILE_READ); // Open a file, mounting the card first if needed or if it does not answer; a closed file, card untouched, for a null or empty path
};

extern SDCardClass SDCard; // Global instance for the shield's SD card slot

#endif /* SDCARD_H */
