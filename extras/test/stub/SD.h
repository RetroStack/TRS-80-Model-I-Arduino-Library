/*
 * SD.h - Stand-in for the Arduino SD library in native (host) tests
 *
 * Declares the few names SDCard.cpp and SDCardLogger.cpp use. The test that
 * links against this header defines the ones it reaches, so each test decides
 * how its card behaves. Sd2Card is whole in here: a test that looks at the
 * card below the file system sets what it answers.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_STUB_SD_H
#define TEST_STUB_SD_H

#include <cstddef>
#include <cstdint>

// Same values as the SD library: O_READ, and O_READ | O_WRITE | O_CREAT | O_APPEND
#define FILE_READ 0x01
#define FILE_WRITE 0x17

// Same values as the SD library: the SPI rate SD.begin() initialises a card
// at, and the error of a card that does not answer the first command
const uint8_t SPI_HALF_SPEED = 1;
const uint8_t SD_CARD_ERROR_CMD0 = 0x01;

// What initialising the card on a chip select pin comes to: 0 when it answers
// as a card has to, else the error code of the SD library
typedef uint8_t (*Sd2CardAnswer)(uint8_t chipSelectPin);

// The answer of the test's card. Until a test sets one, nothing answers.
inline Sd2CardAnswer &sd2CardAnswer()
{
    static Sd2CardAnswer answer = nullptr;
    return answer;
}

// The card itself, below the file system
class Sd2Card
{
private:
    uint8_t _errorCode;

public:
    Sd2Card() : _errorCode(0) {}

    uint8_t init(uint8_t sckRateID, uint8_t chipSelectPin)
    {
        (void)sckRateID;
        _errorCode = sd2CardAnswer() ? sd2CardAnswer()(chipSelectPin) : SD_CARD_ERROR_CMD0;
        return _errorCode == 0;
    }

    uint8_t errorCode() const { return _errorCode; }
};

// A file that knows whether it is open; reading and writing go to the test's card
class File
{
private:
    bool _isOpen;

public:
    explicit File(bool isOpen = false) : _isOpen(isOpen) {}
    operator bool() { return _isOpen; }

    int peek();   // Next byte without consuming it, -1 if there is none or the read fails
    void close(); // Release the file; harmless on one that never opened

    size_t write(const uint8_t *buffer, size_t size); // Append bytes; the number written, 0 when the write fails
    bool isDirectory();                               // Whether the path that was opened names a directory
};

class SDClass
{
public:
    bool begin(uint8_t csPin);
    File open(const char *filepath, uint8_t mode = FILE_READ);
};

extern SDClass SD;

#endif /* TEST_STUB_SD_H */
