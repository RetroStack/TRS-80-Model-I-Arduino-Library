/*
 * Cassette.cpp - Class for accessing the cassette interface
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "Cassette.h"
#include "Model1.h"
#include "utils.h"

// Local port
constexpr uint8_t CASSETTE_PORT = 0xff;

// Bits to set/read
constexpr uint8_t CASSETTE_BIT_CASSOUT1 = 0;    // Write-only
constexpr uint8_t CASSETTE_BIT_CASSOUT2 = 1;    // Write-only
constexpr uint8_t CASSETTE_BIT_CASSREMOTE = 2;  // Write-only
constexpr uint8_t CASSETTE_BIT_MODESEL_INV = 3; // Write-only, inverted
constexpr uint8_t CASSETTE_BIT_MODESEL = 6;     // Read-only
constexpr uint8_t CASSETTE_BIT_CASSIN = 7;      // Read-only
constexpr uint8_t CASSETTE_BIT_CHARGEN_INV = 7; // Write-only, inverted

// The write-only bits that update() keeps from the cached state: the port
// does not give them back when it is read
constexpr uint8_t CASSETTE_LATCHED_MASK = (1 << CASSETTE_BIT_CASSOUT1) | (1 << CASSETTE_BIT_CASSOUT2) | (1 << CASSETTE_BIT_CASSREMOTE) | (1 << CASSETTE_BIT_CHARGEN_INV);

constexpr uint8_t CASSETTE_DEFAULT_STATE = 0;

// Constructor
Cassette::Cassette() : _logger(nullptr), _state(CASSETTE_DEFAULT_STATE), _stateRead(false)
{
}

// Set logger for debugging output
void Cassette::setLogger(ILogger &logger)
{
    _logger = &logger;
}

// Get the logger in use
ILogger *Cassette::getLogger() const
{
    return loggerInUse(_logger, Model1.getLogger());
}

// Check that the bus can be driven
bool Cassette::_checkMutability() const
{
    if (Model1.isMutable())
        return true;

    ILogger *logger = getLogger();
    if (logger)
        logger->errF(F("Cassette: Bus is not mutable. Call Model1.activateTestSignal() first."));
    return false;
}

// Check that a tempo can be played
bool Cassette::_checkTempo(int bpm) const
{
    if (bpm > 0)
        return true;

    ILogger *logger = getLogger();
    if (logger)
        logger->errF(F("Cassette: Invalid tempo %d bpm - cannot play"), bpm);
    return false;
}

// Read cassette input status
uint8_t Cassette::_read()
{
    // Initialize the result
    uint8_t result = 0;

    // Read the cassette input I/O port
    uint8_t input = Model1.readIO(CASSETTE_PORT);

    // Set the MODE SELECT to the right value
    if (!bitRead(input, CASSETTE_BIT_MODESEL))
    {
        bitSet(result, CASSETTE_BIT_MODESEL_INV);
    }

    return result;
}

// Write data to cassette port
bool Cassette::_write(uint8_t data)
{
    return Model1.writeIO(CASSETTE_PORT, data);
}

// Update cassette state and write to hardware
bool Cassette::update()
{
    // Verification of access; a refused read would come back as all zeros and
    // be taken for the state of the port
    if (!_checkMutability())
        return false;

    uint8_t data = _read();

    // Audio output, remote and character generator state
    data |= _state & CASSETTE_LATCHED_MASK;

    _state = data;
    _stateRead = true;
    return true;
}

// Write raw cassette data
bool Cassette::writeRaw(bool value1, bool value2)
{
    // The port is read once before the state is first written to it. A state
    // that was never read holds 0 for the mode and the character generator,
    // and writing it would switch both.
    if (!_stateRead && !update())
        return false;

    return _writeOutputs(value1, value2);
}

// Set the two output bits of the state and write it to the port. Inlined into
// the tone loop of play(), where a call and a return would add to every half
// period.
__attribute__((always_inline)) inline bool Cassette::_writeOutputs(bool value1, bool value2)
{
    // Verification of access, before the cached state changes
    if (!_checkMutability())
        return false;

    bitWrite(_state, CASSETTE_BIT_CASSOUT1, value1);
    bitWrite(_state, CASSETTE_BIT_CASSOUT2, value2);

    return _write(_state);
}

// Read raw cassette data
bool Cassette::readRaw()
{
    // Verification of access, once for the read and the write that follows it
    if (!_checkMutability())
        return false;

    // The write below takes the state, which has to have been read once
    if (!_stateRead && !update())
        return false;

    uint8_t input = Model1.readIO(CASSETTE_PORT);

    // Reset flip-flop
    _write(_state);

    if (bitRead(input, CASSETTE_BIT_CASSIN))
    {
        return true;
    }
    else
    {
        return false;
    }
}

// Wait a number of microseconds by the clock, for times that are longer than
// delayMicroseconds() waits exactly
static void waitMicroseconds(uint32_t us)
{
    uint32_t start = micros();
    while ((uint32_t)(micros() - start) < us)
    {
    }
}

// Play audio at specified frequency and duration
bool Cassette::play(uint16_t frequency, uint32_t durationMs)
{
    if (frequency == 0)
    {
        ILogger *logger = getLogger();
        if (logger)
            logger->errF(F("Cassette: Invalid frequency 0 Hz - cannot play"));
        return false;
    }

    if (frequency > 10000)
    {
        ILogger *logger = getLogger();
        if (logger)
            logger->warnF(F("Cassette: High frequency %d Hz may not be suitable for cassette playback"), frequency);
    }

    if (durationMs == 0)
    {
        ILogger *logger = getLogger();
        if (logger)
            logger->warnF(F("Cassette: Duration 0ms - no output generated"));
        return true; // Nothing to play; no action taken
    }

    // Verification of access, once for the whole tone
    if (!update())
        return false;

    uint32_t halfPeriod = toneHalfPeriod(frequency);
    uint32_t cycles = toneCycles(durationMs, halfPeriod);

    // Below 31 Hz half a period is longer than delayMicroseconds() waits
    // exactly, and is waited against the clock
    if (!isExactMicrosecondDelay(halfPeriod))
    {
        for (uint32_t i = 0; i < cycles; i++)
        {
            if (!writeRaw(true, true))
                return false;
            waitMicroseconds(halfPeriod);
            if (!writeRaw(true, false))
                return false;
            waitMicroseconds(halfPeriod);
        }
        return true;
    }

    for (uint32_t i = 0; i < cycles; i++)
    {
        if (!_writeOutputs(true, true))
            return false;
        delayMicroseconds(halfPeriod);
        if (!_writeOutputs(true, false))
            return false;
        delayMicroseconds(halfPeriod);
    }
    return true;
}

// Check that a song can be played: it has a melody and durations, its tempo
// is positive and the bus can be driven
bool Cassette::_checkSong(const void *melody, const void *durations, int bpm) const
{
    if (!melody || !durations)
    {
        ILogger *logger = getLogger();
        if (logger)
            logger->errF(F("Cassette: playSong called with a null melody or durations pointer"));
        return false;
    }

    if (!_checkTempo(bpm))
        return false;

    // Verification of access, once for the whole song
    return _checkMutability();
}

// Play one note of a song: the tone for nine tenths of the note and silence
// for the rest of it, or silence throughout for a REST. The note arrives as
// the frequency that play() takes and is handed on as it came. Converted
// here, behind the test for REST, it is a frequency the compiler knows not to
// be 0: play() then loses its check for 0, and its tone loops are laid out
// with other branches.
bool Cassette::_playNote(uint16_t note, float duration, int bpm)
{
    uint32_t durationMs = noteDurationMs(bpm, duration);

    // A note without a duration is left out
    if (durationMs == 0)
        return true;

    if (note == REST)
    {
        delay(durationMs);
    }
    else
    {
        if (!play(note, durationMs * 0.9))
            return false;
        delay(durationMs * 0.1);
    }
    return true;
}

// Play a song using the specified melody and durations
bool Cassette::playSong(const int *melody, const float *durations, size_t numNotes, int bpm)
{
    if (!_checkSong(melody, durations, bpm))
        return false;

    for (size_t i = 0; i < numNotes; i++)
    {
        if (!_playNote(melody[i], durations[i], bpm))
            return false;
    }
    return true;
}

// Play a song using the specified melody and durations
bool Cassette::playSongPGM(const int *melody, const float *durations, size_t numNotes, int bpm)
{
    if (!_checkSong(melody, durations, bpm))
        return false;

    for (size_t i = 0; i < numNotes; i++)
    {
        int note = pgm_read_word(&melody[i]);
        float duration = pgm_read_float(&durations[i]);
        if (!_playNote(note, duration, bpm))
            return false;
    }
    return true;
}

// Set or clear one bit of the state and write the state to the port. The port
// is read first, so that the bits it gives back are current. Inlined into
// each of its callers, where the bit and its value are constants.
__attribute__((always_inline)) inline bool Cassette::_writeStateBit(uint8_t bit, bool value)
{
    if (!update())
        return false;
    bitWrite(_state, bit, value);
    return _write(_state);
}

// Activate remote control
bool Cassette::activateRemote()
{
    return _writeStateBit(CASSETTE_BIT_CASSREMOTE, true);
}

// Deactivate remote control
bool Cassette::deactivateRemote()
{
    return _writeStateBit(CASSETTE_BIT_CASSREMOTE, false);
}

// Check if remote control is active in the cached state
bool Cassette::isRemoteActive() const
{
    return bitRead(_state, CASSETTE_BIT_CASSREMOTE);
}

// Set character generator A
bool Cassette::setCharGenA()
{
    return _writeStateBit(CASSETTE_BIT_CHARGEN_INV, false);
}

// Set character generator B
bool Cassette::setCharGenB()
{
    return _writeStateBit(CASSETTE_BIT_CHARGEN_INV, true);
}

// Check if character generator B is selected in the cached state
bool Cassette::isCharGenB() const
{
    return bitRead(_state, CASSETTE_BIT_CHARGEN_INV);
}

// Check if cassette is in 64-character mode
bool Cassette::is64CharacterMode()
{
    update();
    return !bitRead(_state, CASSETTE_BIT_MODESEL_INV);
}

// Set cassette to 32-character mode
bool Cassette::set32CharacterMode()
{
    return _writeStateBit(CASSETTE_BIT_MODESEL_INV, true);
}

// Set cassette to 64-character mode
bool Cassette::set64CharacterMode()
{
    return _writeStateBit(CASSETTE_BIT_MODESEL_INV, false);
}
