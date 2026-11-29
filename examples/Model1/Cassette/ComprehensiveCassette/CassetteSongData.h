/*
 * CassetteSongData.h - The Pac-Man theme that the ComprehensiveCassette example plays from flash
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef CASSETTE_SONG_DATA_H
#define CASSETTE_SONG_DATA_H

#include <Arduino.h>
#include <Cassette.h> // NOTE_* and REST

// External declarations for song data
extern const int pacmanMelody[];
extern const float pacmanDurations[];
extern const size_t pacmanMelodyLength;

#endif /* CASSETTE_SONG_DATA_H */
