/*
 * BusText.h - The text of bus values and of pin and bus directions
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef BUS_TEXT_H
#define BUS_TEXT_H

#include <Arduino.h>

// The bus headers include this file and not utils.h, so that Model1.h brings no helper of the
// screens into a sketch. utils.h includes it, and utils.cpp holds the definitions.

char *uint8ToBinary(uint8_t value, char *buffer);   // Convert 8-bit value to binary string representation
char *uint16ToBinary(uint16_t value, char *buffer); // Convert 16-bit value to binary string representation
char *uint8ToHex(uint8_t value, char *buffer);      // Convert 8-bit value to two upper-case hex digits, zero-padded, into a buffer of 3 bytes; nullptr without a buffer
char *uint16ToHex(uint16_t value, char *buffer);    // Convert 16-bit value to four upper-case hex digits, zero-padded, into a buffer of 5 bytes; nullptr without a buffer

char pinStatus(bool value);       // Get pin status character ('o' for output, 'i' for input)
char busStatus(uint8_t value);    // Get bus status character ('o' for output, 'i' for input, '?' for unknown)
char busStatus16(uint16_t value); // Get status character of a 16-bit bus ('o' for output, 'i' for input, '?' for unknown or mixed)

#endif /* BUS_TEXT_H */
