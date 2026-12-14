/*
 * ROM.h - Class for accessing the TRS-80 Model 1 ROM
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef ROM_H
#define ROM_H

#include <Arduino.h>
#include "ILogger.h"
#include "Model1.h"

typedef void (*ContentPrinter)(const uint8_t *data, uint16_t length, uint16_t offset); // Signature of a function that takes a block of content, its length and its offset; printROMContents() hands it a ROM block by block

class ROM
{
private:
    ILogger *_logger; // Logger instance for debugging output

    bool _checkROMNumber(uint8_t rom, const __FlashStringHelper *function) const; // Validate ROM number is within valid range (0-3), logging for the function named when it is not
    bool _checkMutability(const __FlashStringHelper *function) const;             // Check that the bus can be driven, logging once for the function named in flash when it cannot

    bool _dumpToSD(int rom, const char *filename) const;                 // Dump one ROM, or all ROMs as one image, as binary to an SD card file, replacing the file
    bool _dumpToSDF(int rom, const __FlashStringHelper *filename) const; // Dump as _dumpToSD() does to an SD card file named in flash, whose name is copied to RAM first

public:
    ROM(); // Constructor

    void setLogger(ILogger &logger); // Set logger for debugging output
    ILogger *getLogger() const;      // Get the logger in use: the one set here, else the one of Model1; nullptr when there is neither

    uint16_t getROMStartAddress(uint8_t rom) const; // Get starting memory address for specified ROM number
    uint16_t getROMLength(uint8_t rom) const;       // Get byte length of specified ROM

    uint32_t getChecksum(uint8_t rom) const;        // Calculate checksum for specified ROM; 0 if refused
    const __FlashStringHelper *identifyROM() const; // Identify ROM contents and return description string; nullptr if unknown or refused

    // Each needs #include <SDCard.h> in the sketch: without the SD library it does not link
    // true once the SD library took every byte; the last block and the file size reach the card in close(), which reports nothing
    bool dumpROMToSD(uint8_t rom, const char *filename) const;                 // Dump single ROM contents as binary to SD card file, replacing the file
    bool dumpROMToSD(uint8_t rom, String filename) const;                      // Dump single ROM contents to SD card file named by an Arduino String object
    bool dumpROMToSDF(uint8_t rom, const __FlashStringHelper *filename) const; // Dump single ROM contents to SD card file named by a FlashString (F() macro)
    bool dumpAllROMsToSD(const char *filename) const;                          // Dump all ROMs combined as binary to SD card file, replacing the file
    bool dumpAllROMsToSD(String filename) const;                               // Dump all ROMs combined to SD card file named by an Arduino String object
    bool dumpAllROMsToSDF(const __FlashStringHelper *filename) const;          // Dump all ROMs combined to SD card file named by a FlashString (F() macro)

    bool printROMContents(uint8_t rom, PRINT_STYLE style = BOTH, bool relative = true, uint16_t bytesPerLine = 32) const;                // Print ROM contents to the logger in use with specified formatting options; false without a logger or if refused
    bool printROMContents(Print &output, uint8_t rom, PRINT_STYLE style = BOTH, bool relative = true, uint16_t bytesPerLine = 32) const; // Print ROM contents to output with specified formatting options; false if refused
    bool printROMContents(Print &output) const = delete;                                                                                 // A Print without a ROM number does not compile: the logger form would take the Print, through its operator bool, for ROM 1 or 0
    bool printROMContents(uint8_t rom, ContentPrinter printer) const;                                                                    // Hand ROM contents to a function in blocks of up to 64 bytes, in order, each with its offset in the ROM; false if refused or printer is null
};

#endif /* ROM_H */
