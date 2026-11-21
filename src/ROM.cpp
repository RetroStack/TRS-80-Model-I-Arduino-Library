/*
 * ROM.cpp - Class for accessing ROM and performing operations
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "ROM.h"
#include "Model1.h"
#include "ROMSignatures.h"
#include "utils.h"

#define ROM_START 0x00
#define ROM_1K_LENGTH 1024
#define ROM_4K_LENGTH 4 * 1024

// Constructor - initialize ROM interface
ROM::ROM()
{
  _logger = nullptr;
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

// Get starting memory address for specified ROM number
uint16_t ROM::getROMStartAddress(uint8_t rom)
{
  if (!_checkROMNumber(rom))
    return 0;

  return ROM_START + (ROM_4K_LENGTH * rom);
}

// Get length of specified ROM
uint16_t ROM::getROMLength(uint8_t rom)
{
  if (!_checkROMNumber(rom))
    return 0;

  if (rom == 3)
  {
    return ROM_1K_LENGTH; // Japanese ROM is 1k
  }
  return ROM_4K_LENGTH;
}

// Calculate checksum for specified ROM
uint32_t ROM::getChecksum(uint8_t rom)
{
  if (!_checkROMNumber(rom))
    return 0;

  // Verification of access, once for the whole ROM
  if (!_checkMutability())
    return 0;

  uint16_t addr = getROMStartAddress(rom);
  uint16_t size = getROMLength(rom);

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
const __FlashStringHelper *ROM::identifyROM()
{
  // Verification of access, once for all four checksums
  if (!_checkMutability())
    return nullptr;

  uint16_t a = getChecksum(0);
  uint16_t b = getChecksum(1);
  uint16_t c = getChecksum(2);
  uint16_t d = getChecksum(3);

  return (const __FlashStringHelper *)findROMName(a, b, c, d);
}

// Dump single ROM contents as binary to SD card file
bool ROM::dumpROMToSD(uint8_t rom, const char *filename)
{
  ILogger *logger = getLogger();

  if (!filename)
  {
    if (logger)
      logger->errF(F("ROM: dumpROMToSD() called with null filename"));
    return false;
  }

  if (!_checkROMNumber(rom))
    return false;

  // Verification of access, before anything on the card is touched
  if (!_checkMutability())
    return false;

  uint16_t addr = getROMStartAddress(rom);
  uint16_t size = getROMLength(rom);

  if (logger)
    logger->infoF(F("ROM: Dumping ROM %d to %s (address: 0x%04X, size: %d bytes)"), rom, filename, addr, size);

  // Use Model1's memory dump method for efficient and consistent SD card handling
  bool success = Model1.dumpMemoryToSD(addr, size, filename);

  if (success && logger)
    logger->infoF(F("ROM: Successfully dumped ROM %d to %s"), rom, filename);

  return success;
}

// Dump single ROM contents to SD card file named by an Arduino String object
bool ROM::dumpROMToSD(uint8_t rom, String filename)
{
  return dumpROMToSD(rom, filename.c_str());
}

// Dump single ROM contents to SD card file named by a FlashString
bool ROM::dumpROMToSDF(uint8_t rom, const __FlashStringHelper *filename)
{
  // The SD library takes the name from RAM. A name that cannot be copied is
  // refused like a null one.
  FlashBuffer name(filename);
  return dumpROMToSD(rom, name.c_str());
}

// Dump all ROMs combined as binary to SD card file
bool ROM::dumpAllROMsToSD(const char *filename)
{
  ILogger *logger = getLogger();

  if (!filename)
  {
    if (logger)
      logger->errF(F("ROM: dumpAllROMsToSD() called with null filename"));
    return false;
  }

  // Verification of access, before anything on the card is touched
  if (!_checkMutability())
    return false;

  // Calculate the start address (first ROM) and total length of all ROMs
  uint16_t startAddr = getROMStartAddress(0); // Start of ROM 0
  uint16_t totalLength = 0;

  // Calculate total length by summing all ROM lengths
  for (uint8_t rom = 0; rom < 4; rom++)
  {
    totalLength += getROMLength(rom);
  }

  if (logger)
    logger->infoF(F("ROM: Dumping all ROMs to %s (address: 0x%04X, total length: %d bytes)"), filename, startAddr, totalLength);

  // Use Model1's efficient memory dump method for the entire ROM region
  bool success = Model1.dumpMemoryToSD(startAddr, totalLength, filename);

  if (success && logger)
    logger->infoF(F("ROM: Successfully dumped all ROMs to %s"), filename);

  return success;
}

// Dump all ROMs combined to SD card file named by an Arduino String object
bool ROM::dumpAllROMsToSD(String filename)
{
  return dumpAllROMsToSD(filename.c_str());
}

// Dump all ROMs combined to SD card file named by a FlashString
bool ROM::dumpAllROMsToSDF(const __FlashStringHelper *filename)
{
  // The SD library takes the name from RAM. A name that cannot be copied is
  // refused like a null one.
  FlashBuffer name(filename);
  return dumpAllROMsToSD(name.c_str());
}

// Print ROM contents to the logger in use
bool ROM::printROMContents(uint8_t rom, PRINT_STYLE style, bool relative, uint16_t bytesPerLine)
{
  ILogger *logger = getLogger();
  if (!logger)
    return false;

  return printROMContents(*logger, rom, style, relative, bytesPerLine);
}

// Print ROM contents with specified formatting options
bool ROM::printROMContents(Print &output, uint8_t rom, PRINT_STYLE style, bool relative, uint16_t bytesPerLine)
{
  if (!_checkROMNumber(rom))
    return false;

  // Verification of access, once for the whole ROM
  if (!_checkMutability())
    return false;

  uint16_t addr = getROMStartAddress(rom);
  uint16_t size = getROMLength(rom);

  return Model1.printMemoryContents(output, addr, size, style, relative, bytesPerLine);
}

// Check if the specified ROM number is valid
bool ROM::_checkROMNumber(uint8_t rom) const
{
  if (rom > 3)
  {
    ILogger *logger = getLogger();
    if (logger)
      logger->errF(F("ROM: Invalid ROM number: %d. Valid range is 0-3."), rom);
    return false;
  }
  return true;
}

// Check that the bus can be driven
bool ROM::_checkMutability() const
{
  if (Model1.isMutable())
    return true;

  ILogger *logger = getLogger();
  if (logger)
    logger->errF(F("ROM: Bus is not mutable. Call Model1.activateTestSignal() first."));
  return false;
}
