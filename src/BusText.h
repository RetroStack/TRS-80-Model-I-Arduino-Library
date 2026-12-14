/*
 * BusText.h - The text of bus values and of pin and bus directions, and the guard of a line about a failed allocation
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef BUS_TEXT_H
#define BUS_TEXT_H

#include <Arduino.h>

// The bus headers include this file and not utils.h, so that Model1.h brings no helper of the
// screens into a sketch. utils.h includes it, and utils.cpp holds the definitions.

char *uint8ToBinary(uint8_t value, char *buffer);   // Write value as eight '0'/'1' digits, most significant first, into a buffer of 9 bytes; nullptr without a buffer
char *uint16ToBinary(uint16_t value, char *buffer); // Write value as sixteen '0'/'1' digits, most significant first, into a buffer of 17 bytes; nullptr without a buffer
char *uint8ToHex(uint8_t value, char *buffer);      // Convert 8-bit value to two upper-case hex digits, zero-padded, into a buffer of 3 bytes; nullptr without a buffer
char *uint16ToHex(uint16_t value, char *buffer);    // Convert 16-bit value to four upper-case hex digits, zero-padded, into a buffer of 5 bytes; nullptr without a buffer

char pinStatus(bool value);       // Get pin status character ('o' for output, 'i' for input)
char busStatus(uint8_t value);    // Get the direction character of an 8-bit bus ('o' when all pins are outputs, 'i' when all are inputs, '?' for a mix)
char busStatus16(uint16_t value); // Get the direction character of a 16-bit bus ('o' when all pins are outputs, 'i' when all are inputs, '?' for a mix)

class ILogger; // Defined in ILogger.h; canLogAllocFailure() takes a pointer, so the name is enough

bool canLogAllocFailure(ILogger *logger); // Whether a line about a failed allocation can go to a logger now: there is one, and ALLOC_FAILURE_LOG_STACK (utils.h) bytes are free for the frames of the line. A line that cannot is counted, and the first one that can is preceded by a line with that count; out of line, so it is called behind ILogger::isSet(logger)

#endif /* BUS_TEXT_H */
