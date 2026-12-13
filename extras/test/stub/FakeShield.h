/*
 * FakeShield.h - The hardware of the shield as a test sets it, for native (host) tests
 *
 * The clock, the pins, the SD card and the display panels behind the Arduino
 * stubs, for a test that links M1Shield and the screens. Time passes only
 * when the code under test calls delay() or the test advances the clock. An
 * input is set by the test, or put on a tape that plays while time passes,
 * which is how a button reaches a dialog that blocks.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_STUB_FAKE_SHIELD_H
#define TEST_STUB_FAKE_SHIELD_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include "DisplayProvider.h"
#include "utils.h"
#include <string>
#include <vector>

// The pins of the controls of the shield, as M1Shield.cpp assigns them
enum : uint8_t
{
    FAKE_PIN_JOYSTICK_BUTTON = 39,
    FAKE_PIN_SELECT = 40,
    FAKE_PIN_MENU = 41,
    FAKE_PIN_LEFT = A8,
    FAKE_PIN_RIGHT = A9,
    FAKE_PIN_DOWN = A10,
    FAKE_PIN_UP = A11,
    FAKE_PIN_JOYSTICK_X = A12,
    FAKE_PIN_JOYSTICK_Y = A13
};

// What the board is at this moment. Each pin is a port of its own with one
// bit, so that a write to the output register of its port lands in `output`.
struct FakeBoard
{
    unsigned long now;                         // What millis() answers
    uint8_t mode[NUM_DIGITAL_PINS];            // What pinMode() last made of each pin
    uint8_t input[NUM_DIGITAL_PINS];           // What digitalRead() answers for each pin
    volatile uint8_t output[NUM_DIGITAL_PINS]; // What digitalWrite(), or a write to the port of the pin, last left on each pin
    int analogInput[NUM_DIGITAL_PINS];         // What analogRead() answers for each pin, 0 to 1023
    int analogOutput[NUM_DIGITAL_PINS];        // What analogWrite() last wrote to each pin; -1 for nothing
};

FakeBoard &fakeBoard(); // The board

// Put the pins back as they are at power-up, with nobody at the controls:
// every pin an input that reads HIGH, as with a pull-up, and LOW in its
// latch, every analog pin at mid-scale, nothing written and the tape empty.
// The card below the file system answers as fakeCardAnswer() says. The clock
// runs on, as M1Shield goes on knowing when it last saw a button.
void fakeBoardReset();

void fakeAdvance(unsigned long ms);                               // Let time pass, with what the tape holds for it
void fakeTape(unsigned long afterMs, uint8_t pin, uint8_t level); // Have a pin read a level once that much time has passed from now
void fakeTapeAnalog(unsigned long afterMs, uint8_t pin, int value); // Have analogRead() answer a value for a pin once that much time has passed from now

// An entry of the card: a folder, or a file with its bytes
struct FakeCardEntry
{
    std::string path; // Full path, from the top folder
    bool isDirectory;
    std::string bytes;
};

// The card in the slot. A folder lists its entries in the order they were
// added. The top folder is always there, as the first entry.
//
// SD.begin() takes 2 s of the clock without a card, as the SD library waits
// that long for one to answer, and so does initialising the card below the
// file system, as SDCard.getStatus() does. The card answers while it is inserted and has
// not been pulled since SD.begin() last found it. One that does not answer is read as the SD
// library reads it: nothing is found and nothing can be read, but the top
// folder still opens from what was mounted. On FAT16 it opens without a read,
// and its first block is the one the library still holds, so it can be
// peeked at; on FAT32 the File it returns is not open. Either holds a handle.
struct FakeCard
{
    bool inserted;                      // Whether SD.begin() finds a card
    unsigned begins;                    // Calls of SD.begin() so far
    std::vector<FakeCardEntry> entries; // Everything on the card
    unsigned swaps;                     // Times the card was pulled and put back
    unsigned mountedAt;                 // What swaps was when SD.begin() last found the card
    bool fat32;                         // Whether the volume is FAT32, whose top folder does not open while the card does not answer
    std::vector<bool> handles;          // One for each File the SD library allocated a block for: true until close() frees it
    bool failReads;                     // Whether reading a file fails while the card answers otherwise, as on a damaged block: peek() and opening still succeed
    bool staleBlock;                    // Whether the SD library still holds block 0 of a card it could not mount, as of a blank card: SD.begin() then fails on every card, without the wait of an empty slot, until SdVolume::cacheClear() empties the block

    void erase() { entries.assign(1, FakeCardEntry{"/", true, ""}); }                               // Take everything off the card but its top folder
    void addFolder(const char *path) { entries.push_back(FakeCardEntry{path, true, ""}); }          // Add a folder by its full path
    void addFile(const char *path, const std::string &bytes) { entries.push_back(FakeCardEntry{path, false, bytes}); } // Add a file by its full path
    void swap() { swaps++; }                                                                        // Pull the card and put it back: it does not answer until SD.begin() again
    FakeCardEntry *find(const char *path)                                                           // The entry of a full path, nullptr when the card has none
    {
        for (FakeCardEntry &entry : entries)
        {
            if (entry.path == path)
            {
                return &entry;
            }
        }
        return nullptr;
    }
    void remove(const char *path)                                                                   // Take an entry off the card by its full path
    {
        for (size_t i = 0; i < entries.size(); i++)
        {
            if (entries[i].path == path)
            {
                entries.erase(entries.begin() + (long)i);
                return;
            }
        }
    }
    bool answers() const { return inserted && mountedAt == swaps; }                                 // Whether the card answers what the SD library asks
    int handle() { handles.push_back(true); return (int)handles.size() - 1; }                       // Allocate a handle for a File
    size_t handlesHeld() const { size_t held = 0; for (bool open : handles) held += open ? 1 : 0; return held; } // Handles no close() has freed
};

FakeCard &fakeCard(); // The card; one with the top folder alone until a test adds to it
uint8_t fakeCardAnswer(uint8_t chipSelectPin); // What initialising the card below the file system answers: 0 while it is inserted, else the error of no answer to the first command, after 2 s of the clock

// A display panel that records, under its name, what is drawn on it, each
// push and how it was created. A monochrome one converts a color to 1 or 0 as
// the 1-bit providers of the library do.
class FakeDisplay : public DisplayProvider
{
private:
    const char *_name;
    uint16_t _width;
    uint16_t _height;
    bool _monochrome;
    Adafruit_GFX _gfx;

public:
    bool creates;  // What create() answers
    bool displays; // What display() answers

    FakeDisplay(const char *name, uint16_t width, uint16_t height, bool monochrome = false)
        : _name(name), _width(width), _height(height), _monochrome(monochrome), _gfx((int16_t)width, (int16_t)height, name), creates(true), displays(true) {}

    bool create(int8_t cs, int8_t dc, int8_t rst) override
    {
        _gfx.record("create %d %d %d", cs, dc, rst);
        return creates;
    }

    void destroy() override { _gfx.record("destroy"); }
    Adafruit_GFX &getGFX() override { return _gfx; }

    bool display() override
    {
        _gfx.record("display");
        return displays;
    }

    uint16_t convertColor(uint16_t color) override { return _monochrome ? (rgb565IsMonoForeground(color) ? 1 : 0) : color; }
    bool isMonochrome() const override { return _monochrome; }
    const char *getName() const override { return _name; }
    uint16_t getScreenWidth() const override { return _width; }
    uint16_t getScreenHeight() const override { return _height; }
};

#endif /* TEST_STUB_FAKE_SHIELD_H */
