/*
 * ROM.cpp - Class for accessing ROM and performing operations
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "ROM.h"
#include "Model1.h"
#include "ROMSignatures.h"
#include "utils.h"

// In place of a ROM number: all ROMs, for _dumpToSD()
constexpr int ALL_ROMS = -1;

constexpr uint8_t ROM_D = 3;     // The fourth ROM, of 1 KB, which not every Model I has
constexpr uint8_t ROM_COUNT = 4; // ROM A to D

// Constructor - initialize ROM interface
ROM::ROM() : _logger(nullptr)
{
}

// Set logger for debugging output
void ROM::setLogger(ILogger &logger)
{
    _logger = &logger;
}

// Get the logger in use
ILogger *ROM::getLogger() const
{
    return loggerInUse(_logger, Model1.getLogger());
}

// Start address of a ROM. The ROM number has to be a valid one.
static uint16_t romStart(uint8_t rom)
{
    return M1_ROM_START + (M1_ROM_LENGTH * rom);
}

// Length of a ROM. The ROM number has to be a valid one.
static uint16_t romLength(uint8_t rom)
{
    if (rom == ROM_D)
    {
        return M1_ROM_D_LENGTH; // ROM D, the optional fourth ROM, is 1 KB
    }
    return M1_ROM_LENGTH;
}

// Get starting memory address for specified ROM number
uint16_t ROM::getROMStartAddress(uint8_t rom) const
{
    if (!_checkROMNumber(rom, F("getROMStartAddress")))
        return 0;

    return romStart(rom);
}

// Get length of specified ROM
uint16_t ROM::getROMLength(uint8_t rom) const
{
    if (!_checkROMNumber(rom, F("getROMLength")))
        return 0;

    return romLength(rom);
}

// Calculate checksum for specified ROM
uint32_t ROM::getChecksum(uint8_t rom) const
{
    const __FlashStringHelper *function = F("getChecksum");

    if (!_checkROMNumber(rom, function))
        return 0;

    // Verification of access, once for the whole ROM
    if (!_checkMutability(function))
        return 0;

    uint16_t addr = romStart(rom);
    uint16_t size = romLength(rom);

    uint32_t checksum = 0;
    for (uint16_t i = 0; i < size; i++)
    {
        uint8_t value = Model1.readMemory(addr + i);
        checksum += value;
    }

    checksum &= 0xFFFF;

    return checksum;
}

// Identify ROM contents and return description string
const __FlashStringHelper *ROM::identifyROM() const
{
    // Verification of access, once for all four checksums
    if (!_checkMutability(F("identifyROM")))
        return nullptr;

    uint16_t a = getChecksum(0);
    uint16_t b = getChecksum(1);
    uint16_t c = getChecksum(2);
    uint16_t d = getChecksum(ROM_D);

    const char *name = findROMName(a, b, c, d);
    if (!name && romChecksumIsEmpty(a, romLength(0)))
    {
        // No set of the table has a ROM A that reads the same byte at every
        // address: nothing answered there
        ILogger::logWarnF(getLogger(), F("ROM: identifyROM(): ROM A reads the same byte at every address (A=0x%04X); no ROM answered: is the Model I on and the shield seated?"), a);
    }
    else if (!name)
    {
        // The checksums are what there is to report of a ROM set that is not
        // in the table. A bus line that does not connect gives stable
        // checksums of a set that is not in it, so the contacts come first.
        ILogger::logWarnF(getLogger(), F("ROM: identifyROM(): no known ROM set has the checksums A=0x%04X B=0x%04X C=0x%04X D=0x%04X; clean the edge connector and read again, then send them in a hardware report on GitHub"), a, b, c, d);
    }

    return (const __FlashStringHelper *)name;
}

// Dump one ROM, or all of them as one image when `rom` is ALL_ROMS, as binary
// to an SD card file
bool ROM::_dumpToSD(int rom, const char *filename) const
{
    const bool all = (rom == ALL_ROMS);
    ILogger *logger = getLogger();
    const __FlashStringHelper *function = all ? F("dumpAllROMsToSD") : F("dumpROMToSD");
    const __FlashStringHelper *range = all ? F(" to D") : F(""); // Behind the letter of the first ROM in a log line

    // The SD library takes "" for the root directory, which cannot be
    // replaced or written: the dump would fail later with a misleading error
    if (!filename || filename[0] == '\0')
    {
        ILogger::logErrF(logger, F("ROM: %S(): filename is %S"), function, filename ? F("empty") : F("null"));
        return false;
    }

    if (!all && !_checkROMNumber(rom, function))
        return false;

    // Verification of access, before anything on the card is touched
    if (!_checkMutability(function))
        return false;

    // From the start of the first ROM over the length of every ROM up to the last
    uint8_t first = all ? 0 : rom;
    uint8_t last = all ? ROM_COUNT - 1 : rom;
    uint16_t addr = romStart(first);
    uint16_t size = 0;
    for (uint8_t i = first; i <= last; i++)
    {
        size += romLength(i);
    }

    // Use Model1's memory dump method for efficient and consistent SD card handling
    bool success = Model1.dumpMemoryToSD(addr, size, filename);

    // One line for the outcome. Model1 logs the dump itself, and why it
    // failed, to its own logger.
    if (success)
    {
        ILogger::logInfoF(logger, F("ROM: %S(): ROM %c%S (0x%04X, %u bytes) written to %s"), function, 'A' + first, range, addr, size, filename);
    }
    else
    {
        ILogger::logErrF(logger, F("ROM: %S(): ROM %c%S not written to %s"), function, 'A' + first, range, filename);
    }

    return success;
}

// Dump one ROM, or all of them when `rom` is ALL_ROMS, to an SD card file
// named by a FlashString
//
// Always inlined into the two F() forms, so that each compiles as it would
// with the code written out in it. As a function of its own it leads LTO to
// lay out a sketch that calls one of the forms differently, and larger.
__attribute__((always_inline)) inline bool ROM::_dumpToSDF(int rom, const __FlashStringHelper *filename) const
{
    // The SD library takes the name from RAM. A null name is refused by the
    // C-string form; one that cannot be copied, for want of heap, here.
    FlashBuffer name(filename);
    if (filename && !name.valid())
    {
        ILogger *logger = getLogger();
        if (ILogger::isSet(logger) && canLogAllocFailure(logger))
        {
            // Two whole texts, not one with the name in it: a sketch that
            // calls one of the two forms keeps that text alone
            ILogger::logErrF(logger, rom == ALL_ROMS ? F("ROM: dumpAllROMsToSDF(): cannot copy the file name") : F("ROM: dumpROMToSDF(): cannot copy the file name"));
        }
        return false;
    }
    return _dumpToSD(rom, name.c_str());
}

// Dump single ROM contents as binary to SD card file
bool ROM::dumpROMToSD(uint8_t rom, const char *filename) const
{
    return _dumpToSD(rom, filename);
}

// Dump single ROM contents to SD card file named by an Arduino String object;
// one without text, as when it found no memory, is refused with a line that
// says so
bool ROM::dumpROMToSD(uint8_t rom, String filename) const
{
    ILogger *logger = getLogger();
    if (ILogger::isSet(logger) && filename.c_str() == nullptr)
    {
        Model1Class::_logNoStringText(logger, F("ROM"), F("dumpROMToSD"));
        return false;
    }
    return dumpROMToSD(rom, filename.c_str());
}

// Dump single ROM contents to SD card file named by a FlashString
bool ROM::dumpROMToSDF(uint8_t rom, const __FlashStringHelper *filename) const
{
    return _dumpToSDF(rom, filename);
}

// Dump all ROMs combined as binary to SD card file
bool ROM::dumpAllROMsToSD(const char *filename) const
{
    return _dumpToSD(ALL_ROMS, filename);
}

// Dump all ROMs combined to SD card file named by an Arduino String object;
// one without text, as when it found no memory, is refused with a line that
// says so
bool ROM::dumpAllROMsToSD(String filename) const
{
    ILogger *logger = getLogger();
    if (ILogger::isSet(logger) && filename.c_str() == nullptr)
    {
        Model1Class::_logNoStringText(logger, F("ROM"), F("dumpAllROMsToSD"));
        return false;
    }
    return dumpAllROMsToSD(filename.c_str());
}

// Dump all ROMs combined to SD card file named by a FlashString
bool ROM::dumpAllROMsToSDF(const __FlashStringHelper *filename) const
{
    return _dumpToSDF(ALL_ROMS, filename);
}

// Print ROM contents to the logger in use
bool ROM::printROMContents(uint8_t rom, PRINT_STYLE style, bool relative, uint16_t bytesPerLine) const
{
    ILogger *logger = getLogger();
    if (!ILogger::isSet(logger))
        return false;

    return printROMContents(*logger, rom, style, relative, bytesPerLine);
}

// The name of both printROMContents() forms in their log lines, held in flash once
static const char PRINT_ROM_CONTENTS[] PROGMEM = "printROMContents";

// Print ROM contents to a Print target with specified formatting options
bool ROM::printROMContents(Print &output, uint8_t rom, PRINT_STYLE style, bool relative, uint16_t bytesPerLine) const
{
    const __FlashStringHelper *function = (const __FlashStringHelper *)PRINT_ROM_CONTENTS;

    if (!_checkROMNumber(rom, function))
        return false;

    // Verification of access, once for the whole ROM
    if (!_checkMutability(function))
        return false;

    uint16_t addr = romStart(rom);
    uint16_t size = romLength(rom);

    return Model1.printMemoryContents(output, addr, size, style, relative, bytesPerLine);
}

// Hand ROM contents to a function in blocks
bool ROM::printROMContents(uint8_t rom, ContentPrinter printer) const
{
    const __FlashStringHelper *function = (const __FlashStringHelper *)PRINT_ROM_CONTENTS;

    if (!_checkROMNumber(rom, function))
        return false;

    if (!printer)
    {
        ILogger::logErrF(getLogger(), F("ROM: %S(): printer is null"), function);
        return false;
    }

    // Verification of access, once for the whole ROM
    if (!_checkMutability(function))
        return false;

    uint16_t addr = romStart(rom);
    uint16_t size = romLength(rom);

    // In blocks of 64 bytes on the stack, so that no buffer of the size of the
    // ROM is allocated. Each block is read before the printer gets it, so a
    // printer that releases the bus ends the walk with the next block, which
    // Model1 refuses.
    const uint16_t CHUNK_SIZE = 64;
    uint8_t chunk[CHUNK_SIZE];
    for (uint16_t offset = 0;; offset += CHUNK_SIZE)
    {
        uint16_t length = chunkLength(offset, size, CHUNK_SIZE);
        if (length == 0)
            break;

        if (!Model1.readMemory((uint16_t)(addr + offset), chunk, length))
            return false;

        printer(chunk, length, offset);
    }

    return true;
}

// Check if the specified ROM number is valid
bool ROM::_checkROMNumber(uint8_t rom, const __FlashStringHelper *function) const
{
    if (rom >= ROM_COUNT)
    {
        ILogger::logErrF(getLogger(), F("ROM: %S(): ROM number %u is not 0 to 3 (ROM A to D)"), function, rom);
        return false;
    }
    return true;
}

// Check that the bus can be driven. `function` is the name, held in flash, of
// the function that is refused when it cannot.
bool ROM::_checkMutability(const __FlashStringHelper *function) const
{
    if (Model1.isMutable())
        return true;

    Model1Class::_logBusRefusal(getLogger(), F("ROM"), function);
    return false;
}
