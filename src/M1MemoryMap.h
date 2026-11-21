/*
 * M1MemoryMap.h - Addresses and sizes of the Model 1 memory map
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef M1_MEMORY_MAP_H
#define M1_MEMORY_MAP_H

#include <Arduino.h>

// The 64 KB the Z80 addresses, range by range, each with its first and its
// last address. The ranges follow each other without a gap, and they are the
// ones the is...Address() methods of Model1 test. Model1.h includes this file.

// System ROM. ROM A, B and C are 4 KB each and follow each other.
constexpr uint16_t M1_ROM_START = 0x0000;  // First address of ROM A
constexpr uint16_t M1_ROM_END = 0x2FFF;    // Last address of ROM C
constexpr uint16_t M1_ROM_LENGTH = 0x1000; // Length of each of ROM A, B and C, and the distance from the start of one ROM to the next

// Addresses the Model 1 leaves unused. A machine may have a fourth ROM here.
constexpr uint16_t M1_UNUSED_START = 0x3000;         // First unused address
constexpr uint16_t M1_UNUSED_END = 0x37DF;           // Last unused address
constexpr uint16_t M1_ROM_D_START = M1_UNUSED_START; // First address of the optional ROM D
constexpr uint16_t M1_ROM_D_LENGTH = 0x0400;         // Length of the optional ROM D (1 KB)

// Memory-mapped I/O
constexpr uint16_t M1_MEMORY_MAPPED_IO_START = 0x37E0; // First address of memory-mapped I/O
constexpr uint16_t M1_MEMORY_MAPPED_IO_END = 0x37FF;   // Last address of memory-mapped I/O

// Keyboard matrix. Bit n of the low address byte selects row n, and the first
// 256 addresses repeat up to the end of the range.
constexpr uint16_t M1_KEYBOARD_START = 0x3800;    // First address of the keyboard; row n is read at M1_KEYBOARD_START + (1 << n)
constexpr uint16_t M1_KEYBOARD_END = 0x3BFF;      // Last address of the keyboard
constexpr uint16_t M1_KEYBOARD_ALL_ROWS = 0x38FF; // Address that reads all eight rows at once

// Video memory: one byte per character cell, row after row
constexpr uint16_t M1_VIDEO_START = 0x3C00; // First address of video memory, the top left cell
constexpr uint16_t M1_VIDEO_END = 0x3FFF;   // Last address of video memory, the bottom right cell
constexpr uint8_t M1_VIDEO_COLS = 64;       // Character cells in a row
constexpr uint8_t M1_VIDEO_ROWS = 16;       // Rows on the screen

// RAM. It starts with the part isSystemAddress() names.
constexpr uint16_t M1_RAM_START = 0x4000;          // First address of RAM
constexpr uint16_t M1_SYSTEM_START = M1_RAM_START; // First address of the system part of RAM
constexpr uint16_t M1_SYSTEM_END = 0x41FF;         // Last address of the system part of RAM
constexpr uint16_t M1_LOWER_RAM_START = 0x4200;    // First address of lower memory, behind the system part
constexpr uint16_t M1_LOWER_RAM_END = 0x7FFF;      // Last address of lower memory
constexpr uint16_t M1_HIGHER_RAM_START = 0x8000;   // First address of higher memory
constexpr uint16_t M1_HIGHER_RAM_END = 0xFFFF;     // Last address of higher memory and of the address space

#endif /* M1_MEMORY_MAP_H */
