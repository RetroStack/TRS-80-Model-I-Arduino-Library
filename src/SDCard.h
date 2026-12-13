/*
 * SDCard.h - Mount state and chip select pin of the shield's SD card slot
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef SD_CARD_H
#define SD_CARD_H

#include <Arduino.h>
#include <SD.h>

// What the card in the shield's slot amounts to
enum SDCardStatus : uint8_t
{
    SD_CARD_STATUS_OK,           // A card is mounted
    SD_CARD_STATUS_NO_CARD,      // Nothing answers: there is no card in the slot, or the slot is not connected
    SD_CARD_STATUS_CARD_ERROR,   // Something answers, but not the way a card has to
    SD_CARD_STATUS_NO_FAT_VOLUME // A card answers, but holds no FAT16 or FAT32 volume the SD library can mount
};

// Mounts the card in the shield's slot and remembers that it did, so code that
// opens a file per operation does not initialise the card every time
class SDCardClass
{
private:
    bool _mounted = false; // True while a mount is remembered

public:
    static constexpr uint8_t SELECT_PIN = 49; // Chip select pin of the slot on the shield
    static const char FOR_WRITING_HINT[];     // End of a line about a file that cannot be opened for writing, held in flash: " for writing (8.3 names only, in a folder that exists)"; a char array, so cast it to const __FlashStringHelper * for print() and log it with %S

    uint8_t getSelectPin() const; // Get SD card chip select pin number

    bool mount();           // Mount the card unless a mount is remembered
    bool remount();         // Mount the card again whatever is remembered; false when it cannot be mounted: no card, a card that fails, or no FAT volume (getStatus() says which)
    bool isMounted() const; // Check if a mount is remembered, without touching the card

    SDCardStatus getStatus(); // Get what the card amounts to: ok while a mount is remembered, without touching the card; otherwise the card is asked, and mounted if it can be

    const __FlashStringHelper *getStatusText(SDCardStatus status) const; // Get a status as text held in flash, for a log line or a display: "card mounted", "no card", "card error" or "no FAT volume"

    File open(const char *path, uint8_t mode = FILE_READ);                 // Open a file, mounting the card first if needed or if it does not answer; a closed file, card untouched, for a null or empty path
    File open(String path, uint8_t mode = FILE_READ);                      // Open a file named by an Arduino String object; a String that could not be allocated opens nothing
    File openF(const __FlashStringHelper *path, uint8_t mode = FILE_READ); // Open a file named by a FlashString (F() macro); a path that cannot be copied into RAM opens nothing
};

extern SDCardClass SDCard; // Global instance for the shield's SD card slot

#endif /* SD_CARD_H */
