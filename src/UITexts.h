/*
 * UITexts.h - What the screens say when there is nothing to show or something cannot be shown, and what they notify, in one wording
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef UI_TEXTS_H
#define UI_TEXTS_H

#include <Arduino.h>

// A text names one condition, and every screen that meets the condition shows
// that text, in place of its content or as a notification. Each fits the
// content area and the notification band of every display at the size it is
// drawn there. The band, four pixels narrower than the panel, is the narrower
// of the two and binds: it holds 19 characters on a panel of 240 pixels, at
// text size 2, and 20 on one of 128 pixels, at text size 1. UI_TEXT_SHOWN_OF
// is a format: with 10000 entries or more it comes to 20 characters, one more
// than a panel of 240 pixels holds. It stays last: uiText() in utils.h gives a
// text as the F() forms of the screens take it, and the last one for a value
// that is none of them.
enum UIText : uint8_t
{
    UI_TEXT_LOADING,       // The card is being read and there is nothing to show yet
    UI_TEXT_NO_CARD,       // The card cannot be mounted: no card answers, or, where the card is not asked why, it fails or holds no volume the SD library can use
    UI_TEXT_NO_FOLDER,     // A folder cannot be opened: the card has none of that name, or a file of that name
    UI_TEXT_NO_FILE,       // A file cannot be opened: the card has none of that name, or no file is named
    UI_TEXT_NO_READ,       // A file was opened and reading it failed
    UI_TEXT_NO_MEMORY,     // There is no memory for what is to be shown
    UI_TEXT_NO_ROOT,       // The folder a browser is confined to cannot be used
    UI_TEXT_OUTSIDE_ROOT,  // A folder lies outside the one a browser is confined to
    UI_TEXT_FOLDER_EMPTY,  // A folder has no entry to list
    UI_TEXT_FILE_EMPTY,    // A file has no bytes, or no lines
    UI_TEXT_PAGE_EMPTY,    // A page has no line: the file is shorter than it was when its lines were counted
    UI_TEXT_AUTO_ON,       // A text viewer follows its file now: auto-paging was switched on
    UI_TEXT_AUTO_OFF,      // A text viewer no longer follows its file: auto-paging was switched off
    UI_TEXT_NOT_ALL_SHOWN, // A listing shows some of the entries of a folder, and how many are missing is not known
    UI_TEXT_NO_ITEMS,      // A menu has no item to list
    UI_TEXT_NO_MATCH,      // A folder has files and no folder, and the filter of a browser left out every file
    UI_TEXT_CARD_ERROR,    // The card cannot be mounted, and asked why: it answers and gives up in its initialisation
    UI_TEXT_NO_FAT,        // The card cannot be mounted, and asked why: it works and holds no FAT16 or FAT32 volume, as an exFAT or an unformatted card
    UI_TEXT_SHOWN_OF,      // A listing shows some of the entries of a folder, and how many there are is known: a format for the entries shown and the entries there are, both unsigned int
    UI_TEXT_COUNT          // Number of texts
};

// The texts in flash: one after the other in the order of UIText, each with
// its terminator
const char UI_TEXTS[] PROGMEM =
    "Loading...\0"
    "No SD card\0"
    "Cannot open folder\0"
    "Cannot open file\0"
    "Cannot read file\0"
    "Out of memory\0"
    "Invalid root folder\0"
    "Outside root folder\0"
    "Folder is empty\0"
    "File is empty\0"
    "Page is empty\0"
    "Auto-paging on\0"
    "Auto-paging off\0"
    "Not all files shown\0"
    "No items\0"
    "No matching files\0"
    "SD card not working\0"
    "Card not FAT16/32\0"
    "Showing %u of %u";

constexpr uint8_t UI_TEXT_SIZE = 20; // Characters of the longest text, and its terminator

#endif /* UI_TEXTS_H */
