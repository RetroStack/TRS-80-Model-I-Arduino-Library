/*
 * Cassette.h - Class for accessing the cassette interface
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef CASSETTE_H
#define CASSETTE_H

#include <Arduino.h>
#include "ILogger.h"
#include "Model1.h"

// Notes of a melody for playSong() and playSongPGM(), as the frequencies in Hz that play() takes; REST is a silent note
#define REST 0

#define NOTE_B0 31
#define NOTE_C1 33
#define NOTE_CS1 35
#define NOTE_D1 37
#define NOTE_DS1 39
#define NOTE_E1 41
#define NOTE_F1 44
#define NOTE_FS1 46
#define NOTE_G1 49
#define NOTE_GS1 52
#define NOTE_A1 55
#define NOTE_AS1 58
#define NOTE_B1 62
#define NOTE_C2 65
#define NOTE_CS2 69
#define NOTE_D2 73
#define NOTE_DS2 78
#define NOTE_E2 82
#define NOTE_F2 87
#define NOTE_FS2 93
#define NOTE_G2 98
#define NOTE_GS2 104
#define NOTE_A2 110
#define NOTE_AS2 117
#define NOTE_B2 123
#define NOTE_C3 131
#define NOTE_CS3 139
#define NOTE_D3 147
#define NOTE_DS3 156
#define NOTE_E3 165
#define NOTE_F3 175
#define NOTE_FS3 185
#define NOTE_G3 196
#define NOTE_GS3 208
#define NOTE_A3 220
#define NOTE_AS3 233
#define NOTE_B3 247
#define NOTE_C4 262
#define NOTE_CS4 277
#define NOTE_D4 294
#define NOTE_DS4 311
#define NOTE_E4 330
#define NOTE_F4 349
#define NOTE_FS4 370
#define NOTE_G4 392
#define NOTE_GS4 415
#define NOTE_A4 440
#define NOTE_AS4 466
#define NOTE_B4 494
#define NOTE_C5 523
#define NOTE_CS5 554
#define NOTE_D5 587
#define NOTE_DS5 622
#define NOTE_E5 659
#define NOTE_F5 698
#define NOTE_FS5 740
#define NOTE_G5 784
#define NOTE_GS5 831
#define NOTE_A5 880
#define NOTE_AS5 932
#define NOTE_B5 988
#define NOTE_C6 1047
#define NOTE_CS6 1109
#define NOTE_D6 1175
#define NOTE_DS6 1245
#define NOTE_E6 1319
#define NOTE_F6 1397
#define NOTE_FS6 1480
#define NOTE_G6 1568
#define NOTE_GS6 1661
#define NOTE_A6 1760
#define NOTE_AS6 1865
#define NOTE_B6 1976
#define NOTE_C7 2093
#define NOTE_CS7 2217
#define NOTE_D7 2349
#define NOTE_DS7 2489
#define NOTE_E7 2637
#define NOTE_F7 2794
#define NOTE_FS7 2960
#define NOTE_G7 3136
#define NOTE_GS7 3322
#define NOTE_A7 3520
#define NOTE_AS7 3729
#define NOTE_B7 3951
#define NOTE_C8 4186
#define NOTE_CS8 4435
#define NOTE_D8 4699
#define NOTE_DS8 4978

class Cassette
{
private:
    ILogger *_logger; // Logger instance for debugging output
    uint8_t _state;   // Current cassette interface state
    bool _stateRead;  // The state has been read from the port, which has to happen before it is first written back

    bool _checkMutability(const __FlashStringHelper *function) const;                  // Check that the bus can be driven, logging once for the function named in flash when it cannot
    uint8_t _read();                                                                   // Read the mode select bit from the port, at its place in the state
    bool _write(uint8_t data);                                                         // Write data to cassette interface; false if refused
    bool _writeOutputs(bool value1, bool value2, const __FlashStringHelper *function); // Set the two output bits of the state and write it, for the function named in flash; false if refused

    bool _checkSong(const void *melody, const void *durations, size_t numNotes, int bpm, const __FlashStringHelper *function) const; // Check that a song has a melody, durations and a positive tempo and that the bus can be driven, logging for the function named when it cannot be played or has no notes; one of no notes passes without the bus
    bool _play(uint16_t frequency, uint32_t durationMs, const __FlashStringHelper *function);                                        // Play a tone, logging for the function named in flash; false if refused
    bool _playNote(uint16_t note, float duration, int bpm, const __FlashStringHelper *function);                                     // Play one note of a song, its frequency or REST for a fraction of a whole note at a tempo, logging for the function named in flash; false if refused
    bool _writeStateBit(uint8_t bit, bool value);                                                                                    // Read the state from the port, set or clear one bit of it and write it back; false if refused

public:
    Cassette(); // Constructor

    void setLogger(ILogger &logger); // Set logger for debugging output
    ILogger *getLogger() const;      // Get the logger in use: the one set here, else the one of Model1; nullptr when there is neither

    bool update(); // Refresh the cached state from the port, keeping its write-only bits; false if refused

    bool writeRaw(bool value1, bool value2); // Write raw boolean values to cassette output; false if refused
    bool readRaw();                          // Read raw boolean value from cassette input and reset its flip-flop; false as well if refused
    bool readRaw(bool &level);               // Read the cassette input into level and reset its flip-flop; false if refused, with level left as it was

    // A tone of 0 ms or a song of 0 notes is not refused: it warns, plays nothing and returns true, before the bus is checked
    bool play(uint16_t frequency, uint32_t durationMs);                                    // Play tone with specified frequency and duration; false if refused
    bool playSong(const int *melody, const float *durations, size_t numNotes, int bpm);    // Play melody from arrays in RAM; false if refused
    bool playSongPGM(const int *melody, const float *durations, size_t numNotes, int bpm); // Play melody from arrays in program memory (PROGMEM); false if refused

    bool activateRemote();       // Activate cassette recorder remote control; false if refused
    bool deactivateRemote();     // Deactivate cassette recorder remote control; false if refused
    bool isRemoteActive() const; // Check if the remote control was last set active; the port is not read

    bool setCharGenA();      // Set character generator to A variant; false if refused
    bool setCharGenB();      // Set character generator to B variant; false if refused
    bool isCharGenB() const; // Check if the character generator was last set to the B variant; the port is not read

    bool is64CharacterMode();           // Check if display is in 64-character mode; not const, as it refreshes the cached state from the port. If refused, the mode last read, and true for an object that never read the port
    bool is64CharacterMode(bool &is64); // Read whether the display is in 64-character mode into is64; false if refused, with is64 left as it was
    bool set32CharacterMode();          // Set display to 32-character mode; false if refused
    bool set64CharacterMode();          // Set display to 64-character mode; false if refused
};

#endif /* CASSETTE_H */
