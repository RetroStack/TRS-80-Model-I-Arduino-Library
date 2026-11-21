/*
 * SD.h - Stand-in for the Arduino SD library in native (host) tests
 *
 * Declares the few names SDCard.cpp uses. The test that links against this
 * header defines them, so each test decides how its card behaves.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_STUB_SD_H
#define TEST_STUB_SD_H

#include <cstdint>

// Same values as the SD library: O_READ, and O_READ | O_WRITE | O_CREAT | O_APPEND
#define FILE_READ 0x01
#define FILE_WRITE 0x17

// A file that knows whether it is open; reading goes to the test's card
class File
{
private:
    bool _isOpen;

public:
    explicit File(bool isOpen = false) : _isOpen(isOpen) {}
    operator bool() { return _isOpen; }

    int peek();   // Next byte without consuming it, -1 if there is none or the read fails
    void close(); // Release the file; harmless on one that never opened
};

class SDClass
{
public:
    bool begin(uint8_t csPin);
    File open(const char *filepath, uint8_t mode = FILE_READ);
};

extern SDClass SD;

#endif /* TEST_STUB_SD_H */
