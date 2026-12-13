/*
 * Model 1 Comprehensive Cassette Example
 *
 * Timed mode switching, tones, a melody from flash, generated melodies, the remote and the cassette input.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Arduino.h>
#include <Model1.h>
#include <Cassette.h>
#include <utils.h> // noteDurationMs()
#include "CassetteSongData.h"

// Cassette class instance
Cassette cassette;

// Analysis structures
struct MelodyInfo
{
    const __FlashStringHelper *name; // Held in flash
    const int *melody;
    const float *durations;
    size_t length;
    int tempo;
};

struct CassetteAnalysis
{
    unsigned long totalPlayTime;
    uint32_t totalNotes;
    uint32_t songCount;
    int lowestNote;
    int highestNote;
};

CassetteAnalysis analysis = {};

// Define available melodies
const char pacmanName[] PROGMEM = "Pac-Man Theme";
MelodyInfo melodies[] = {
    {(const __FlashStringHelper *)pacmanName, pacmanMelody, pacmanDurations, pacmanMelodyLength, 120}};

const int melodyCount = sizeof(melodies) / sizeof(melodies[0]);

void setup()
{
    // Initialize serial communication at high speed
    Serial.begin(115200);
    delay(1000);

    // Take the bus only while the Model I is switched on (docs/PinMapping.md,
    // Power Order). Pin 17 reads HIGH then, where the shield connects it to
    // edge pin 39 and this Model I has +5V there. The Arduino is switched on
    // first, so the sketch waits up to 10 seconds for pin 17, and 2 seconds
    // more once it reads HIGH, while the Model I starts up. Where pin 17
    // cannot tell, the bus is taken after the 10 seconds anyway.
    if (!Model1.isPowered())
    {
        Serial.println(F("Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on"));
        for (uint8_t i = 0; i < 100 && !Model1.isPowered(); i++)
        {
            delay(100);
        }
        if (Model1.isPowered())
        {
            delay(2000);
        }
        else
        {
            Serial.println(F("Pin 17 still reads LOW: the Model I appears to be off, unless pin 17 is not wired to edge pin 39 or this Model I has no +5V there. The bus is taken anyway; switch the Model I on and press reset."));
        }
    }

    // Initialize the Model 1 hardware interface. No refresh timer is selected:
    // its interrupt would stretch the tones this sketch plays. The sketch holds
    // the TEST signal for as long as it runs, so the Model 1's RAM is not
    // refreshed and loses its contents. Reset the Model 1 afterwards.
    Model1.begin();

    // Take control of the TRS-80 bus. Without a logger nothing says why
    // it was refused, so the sketch says that it was and stops.
    if (!Model1.activateTestSignal())
    {
        Serial.println(F("The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)"));
        while (true)
        {
            delay(1000);
        }
    }

    // Initialize analysis data
    analysis.lowestNote = 10000;
    analysis.highestNote = 0;

    Serial.println(F("=== Comprehensive Cassette Example ==="));
    Serial.println(F("Advanced cassette control, sound generation, and analysis"));
    Serial.println(F("The Model I's RAM is not refreshed while this runs: reset the Model I afterwards."));
    Serial.println();
}

void loop()
{
    // Comprehensive character mode analysis
    demonstrateAdvancedCharacterModes();
    delay(3000);

    // Advanced sound generation and analysis
    demonstrateAdvancedSoundGeneration();
    delay(4000);

    // Melody library demonstration
    demonstrateMelodyLibrary();
    delay(5000);

    // Remote control timing analysis
    demonstrateAdvancedRemoteControl();
    delay(3000);

    // Cassette system diagnostics
    demonstrateCassetteSystemDiagnostics();
    delay(4000);

    // Custom melody generation
    demonstrateCustomMelodyGeneration();
    delay(6000);
}

void demonstrateAdvancedCharacterModes()
{
    Serial.println(F("--- Advanced Character Mode Analysis ---"));

    // Detailed mode switching with timing
    Serial.println(F("Analyzing character mode switching:"));

    // Test mode switching timing
    unsigned long startTime = micros();
    cassette.set64CharacterMode();
    unsigned long mode64Time = micros() - startTime;

    startTime = micros();
    cassette.set32CharacterMode();
    unsigned long mode32Time = micros() - startTime;

    startTime = micros();
    cassette.set64CharacterMode(); // Return to 64-char mode
    unsigned long returnTime = micros() - startTime;

    Serial.print(F("64-char mode switch time: "));
    Serial.print(mode64Time);
    Serial.println(F(" us"));

    Serial.print(F("32-char mode switch time: "));
    Serial.print(mode32Time);
    Serial.println(F(" us"));

    Serial.print(F("Return to 64-char time: "));
    Serial.print(returnTime);
    Serial.println(F(" us"));

    // Rapid mode switching test
    Serial.println(F("Rapid mode switching test (10 cycles):"));
    startTime = millis();

    for (int i = 0; i < 10; i++)
    {
        cassette.set32CharacterMode();
        delayMicroseconds(100);
        cassette.set64CharacterMode();
        delayMicroseconds(100);
    }

    unsigned long totalTime = millis() - startTime;
    Serial.print(F("10 mode switch cycles completed in "));
    Serial.print(totalTime);
    Serial.println(F(" ms"));

    // Verify final state
    bool finalMode = cassette.is64CharacterMode();
    Serial.print(F("Final mode: "));
    Serial.println(finalMode ? F("64 characters") : F("32 characters"));
}

void demonstrateAdvancedSoundGeneration()
{
    Serial.println(F("--- Advanced Sound Generation ---"));

    // Frequency response testing
    Serial.println(F("Testing frequency response:"));

    // The frequencies, and the name of the note where one has a name of its
    // own: the others are named by their frequency alone
    int testFrequencies[] = {100, 200, 440, 880, 1000, 2000, 4000};
    const __FlashStringHelper *noteNames[] = {nullptr, nullptr, F("A4"), F("A5"), nullptr, nullptr, nullptr};

    for (uint8_t i = 0; i < sizeof(testFrequencies) / sizeof(testFrequencies[0]); i++)
    {
        Serial.print(F("Playing "));
        Serial.print(testFrequencies[i]);
        Serial.print(F(" Hz"));
        if (noteNames[i] != nullptr)
        {
            Serial.print(F(" ("));
            Serial.print(noteNames[i]);
            Serial.print(F(")"));
        }
        Serial.println();

        // A tone of 540 ms, timed on its own, then a gap of 60 ms
        unsigned long playStart = millis();
        bool played = cassette.play(testFrequencies[i], 540);
        unsigned long playTime = millis() - playStart;
        if (played)
        {
            delay(60);
        }

        Serial.print(F("  Actual play time: "));
        Serial.print(playTime);
        Serial.println(F(" ms"));

        delay(200); // Brief pause between tones
    }

    // Chord generation test
    Serial.println(F("Chord simulation (rapid note sequence):"));
    int chordNotes[] = {NOTE_C4, NOTE_E4, NOTE_G4}; // C major chord
    float chordDurations[] = {0.1, 0.1, 0.1};

    cassette.playSong(chordNotes, chordDurations, sizeof(chordNotes) / sizeof(chordNotes[0]), 200); // Fast tempo for chord effect
    delay(500);
}

void demonstrateMelodyLibrary()
{
    Serial.println(F("--- Melody Library Analysis ---"));

    // Analyze all available melodies
    Serial.println(F("Available melodies:"));
    Serial.println(F("Name               | Notes | Tempo | Est. Duration"));
    Serial.println(F("-------------------|-------|-------|-------------"));

    for (int i = 0; i < melodyCount; i++)
    {
        MelodyInfo &melody = melodies[i];

        // Estimated duration: the sum of the notes as playSongPGM() times
        // them, each with noteDurationMs() of the library
        uint32_t estimatedMs = 0;
        for (size_t j = 0; j < melody.length; j++)
        {
            estimatedMs += noteDurationMs(melody.tempo, pgm_read_float(&melody.durations[j]));
        }
        float estimatedSeconds = estimatedMs / 1000.0;

        Serial.print(melody.name);
        // Pad name to 18 characters
        for (int pad = strlen_P((PGM_P)melody.name); pad < 18; pad++)
        {
            Serial.print(' ');
        }
        // The count padded to the width of "Notes", the column it stands in
        Serial.print(F(" | "));
        Serial.print(melody.length);
        if (melody.length < 100)
            Serial.print(' ');
        if (melody.length < 10)
            Serial.print(' ');
        Serial.print(F("   | "));
        Serial.print(melody.tempo);
        if (melody.tempo < 100)
            Serial.print(' ');
        Serial.print(F("   | "));
        Serial.print(estimatedSeconds, 1);
        Serial.println(F(" s"));
    }

    // Play a selection of melodies with analysis
    Serial.println(F("Playing melody selection:"));

    for (int i = 0; i < melodyCount; i++) // Play all available melodies
    {
        MelodyInfo &melody = melodies[i];

        Serial.print(F("Playing: "));
        Serial.println(melody.name);

        // Analyze melody before playing
        analyzeMelody(melody);

        unsigned long playStart = millis();
        cassette.playSongPGM(melody.melody, melody.durations, melody.length, melody.tempo);
        unsigned long actualPlayTime = millis() - playStart;

        Serial.print(F("Actual play time: "));
        Serial.print(actualPlayTime);
        Serial.println(F(" ms"));

        // Update global analysis
        analysis.totalPlayTime += actualPlayTime;
        analysis.totalNotes += melody.length;
        analysis.songCount++;

        delay(1000); // Pause between songs
    }
}

void analyzeMelody(MelodyInfo &melody)
{
    int localLowest = 10000;
    int localHighest = 0;
    float totalDuration = 0;

    for (size_t i = 0; i < melody.length; i++)
    {
        int note = pgm_read_word(&melody.melody[i]);
        float duration = pgm_read_float(&melody.durations[i]);

        if (note < localLowest && note > 0)
        {
            localLowest = note;
        }
        if (note > localHighest)
        {
            localHighest = note;
        }
        totalDuration += duration;
    }

    Serial.print(F("  Range: "));
    Serial.print(localLowest);
    Serial.print(F(" Hz - "));
    Serial.print(localHighest);
    Serial.print(F(" Hz ("));
    Serial.print((float)localHighest / localLowest, 2);
    Serial.println(F(" ratio)"));

    Serial.print(F("  Avg note duration: "));
    Serial.print(totalDuration / melody.length, 2);
    Serial.println(F(" whole notes"));

    // Update global statistics
    if (localLowest < analysis.lowestNote)
        analysis.lowestNote = localLowest;
    if (localHighest > analysis.highestNote)
        analysis.highestNote = localHighest;
}

void demonstrateAdvancedRemoteControl()
{
    Serial.println(F("--- Advanced Remote Control ---"));

    // Remote control timing analysis
    Serial.println(F("Remote control timing analysis:"));

    unsigned long activateTime = micros();
    cassette.activateRemote();
    activateTime = micros() - activateTime;

    // isRemoteActive() answers from the state the object keeps; the port is
    // not read
    bool activeWhileOn = cassette.isRemoteActive();

    // While the remote keeps a recorder's motor running, poll the cassette
    // input for 100 ms. readRaw(level) reads its bit into level and resets
    // the flip-flop that holds it; when refused it returns false and leaves
    // level as it was.
    uint32_t reads = 0;
    uint32_t setReads = 0;
    unsigned long pollStart = millis();
    while (millis() - pollStart < 100)
    {
        bool level;
        if (!cassette.readRaw(level))
        {
            break;
        }
        reads++;
        if (level)
        {
            setReads++;
        }
    }

    unsigned long deactivateTime = micros();
    cassette.deactivateRemote();
    deactivateTime = micros() - deactivateTime;

    Serial.print(F("Remote activate time: "));
    Serial.print(activateTime);
    Serial.println(F(" us"));

    Serial.print(F("Remote deactivate time: "));
    Serial.print(deactivateTime);
    Serial.println(F(" us"));

    Serial.print(F("Remote active: "));
    Serial.print(activeWhileOn ? F("yes") : F("no"));
    Serial.print(F(" while on, "));
    Serial.print(cassette.isRemoteActive() ? F("yes") : F("no"));
    Serial.println(F(" after deactivateRemote()"));

    Serial.print(F("Cassette input: "));
    Serial.print(setReads);
    Serial.print(F(" of "));
    Serial.print(reads);
    Serial.println(F(" reads set in 100 ms"));
}

void demonstrateCassetteSystemDiagnostics()
{
    Serial.println(F("--- Cassette System Diagnostics ---"));

    // System state verification
    Serial.println(F("System state verification:"));

    bool currentMode = cassette.is64CharacterMode();
    Serial.print(F("Character mode: "));
    Serial.println(currentMode ? F("64-char") : F("32-char"));

    // Test mode switching reliability
    Serial.println(F("Mode switching reliability test:"));

    int successfulSwitches = 0;
    const int testCycles = 50;

    for (int i = 0; i < testCycles; i++)
    {
        // Switch to 32-char mode
        cassette.set32CharacterMode();
        if (!cassette.is64CharacterMode()) // Should be false (32-char mode)
        {
            // Switch back to 64-char mode
            cassette.set64CharacterMode();
            if (cassette.is64CharacterMode()) // Should be true (64-char mode)
            {
                successfulSwitches++;
            }
        }
    }

    Serial.print(F("Successful mode switches: "));
    Serial.print(successfulSwitches);
    Serial.print(F("/"));
    Serial.print(testCycles);
    Serial.print(F(" ("));
    Serial.print((float)successfulSwitches / testCycles * 100, 1);
    Serial.println(F("%)"));

    if (successfulSwitches == testCycles)
    {
        Serial.println(F("Mode switching: RELIABLE"));
    }
    else if (successfulSwitches > testCycles * 0.9)
    {
        Serial.println(F("Mode switching: MOSTLY RELIABLE"));
    }
    else
    {
        Serial.println(F("Mode switching: UNRELIABLE"));
    }

    // Performance summary
    Serial.println(F("Session Performance Summary:"));
    Serial.print(F("Total songs played: "));
    Serial.println(analysis.songCount);
    Serial.print(F("Total notes played: "));
    Serial.println(analysis.totalNotes);
    Serial.print(F("Total play time: "));
    Serial.print(analysis.totalPlayTime);
    Serial.println(F(" ms"));

    if (analysis.totalNotes > 0)
    {
        Serial.print(F("Average note time: "));
        Serial.print((float)analysis.totalPlayTime / analysis.totalNotes, 2);
        Serial.println(F(" ms"));
    }

    if (analysis.highestNote > 0)
    {
        Serial.print(F("Frequency range: "));
        Serial.print(analysis.lowestNote);
        Serial.print(F(" Hz - "));
        Serial.print(analysis.highestNote);
        Serial.println(F(" Hz"));
    }
}

void demonstrateCustomMelodyGeneration()
{
    Serial.println(F("--- Custom Melody Generation ---"));

    // Generate algorithmic melodies
    Serial.println(F("Generating algorithmic melodies:"));

    // Pentatonic scale melody
    Serial.println(F("1. Pentatonic scale pattern"));
    int pentatonic[] = {NOTE_C4, NOTE_D4, NOTE_E4, NOTE_G4, NOTE_A4, NOTE_G4, NOTE_E4, NOTE_D4};
    float pentatonicDur[] = {0.25, 0.25, 0.25, 0.25, 0.5, 0.25, 0.25, 0.5};

    cassette.playSong(pentatonic, pentatonicDur, sizeof(pentatonic) / sizeof(pentatonic[0]), 140);
    delay(1000);

    // Arpeggio pattern
    Serial.println(F("2. Major arpeggio pattern"));
    int arpeggio[] = {NOTE_C4, NOTE_E4, NOTE_G4, NOTE_C5, NOTE_G4, NOTE_E4, NOTE_C4, NOTE_C4};
    float arpeggioDur[] = {0.3, 0.3, 0.3, 0.6, 0.3, 0.3, 0.3, 0.6};

    cassette.playSong(arpeggio, arpeggioDur, sizeof(arpeggio) / sizeof(arpeggio[0]), 120);
    delay(1000);

    // Random melody generation
    Serial.println(F("3. Pseudo-random melody"));

    const uint8_t RANDOM_NOTES = 16;
    int randomMelody[RANDOM_NOTES];
    float randomDurations[RANDOM_NOTES];
    int baseFreq = 262; // Middle C

    // Generate pseudo-random melody using simple algorithm
    for (int i = 0; i < RANDOM_NOTES; i++)
    {
        // Use a simple LFSR-like algorithm for pseudo-randomness
        int variation = ((i * 7 + 13) * 17) % 8;       // 0-7 range
        randomMelody[i] = baseFreq + (variation * 31); // Create scale steps

        // Vary durations pseudo-randomly
        int durVariation = ((i * 5 + 7) * 11) % 4;
        randomDurations[i] = 0.2 + (durVariation * 0.1); // 0.2 to 0.5 duration
    }

    cassette.playSong(randomMelody, randomDurations, RANDOM_NOTES, 160);
    delay(2000);

    Serial.println(F("Custom melody generation complete"));
}
