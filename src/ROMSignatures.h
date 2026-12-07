/*
 * ROMSignatures.h - Checksums of the known system ROMs and the search through them
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef ROM_SIGNATURES_H
#define ROM_SIGNATURES_H

#include <Arduino.h>

// Used by ROM.cpp alone. It is a header of its own so that the native tests
// can search the table the library ships with.

// Name and checksums of one known set of system ROMs
struct ROMSignature
{
    const char *name; // Name of the ROM set, held in flash
    uint16_t romA;    // Checksum of ROM A
    uint16_t romB;    // Checksum of ROM B; 0 stands for any
    uint16_t romC;    // Checksum of ROM C; 0 stands for any
    uint16_t romD;    // Checksum of ROM D; 0 stands for any
};

// List of system ROM names. A name has 21 characters at most, a line of the
// smallest display. LI and LII are Level I and Level II BASIC; "Black" and
// "Blue" are the label of a System-80 ROM, "LC" is lower case.
const char DIAG_ROM[] PROGMEM = "ADB Diagnostic ROM";
const char SYS80_ROM5[] PROGMEM = "System-80-ROM-5 Black";
const char SYS80_ROM4[] PROGMEM = "System-80-ROM-4 Blue";
const char SYS80_ROM3[] PROGMEM = "System-80-ROM-3 Blue";
const char SYS80_ROM2[] PROGMEM = "System-80-ROM-2 Black";
const char SYS80_ROM1[] PROGMEM = "System-80-ROM-1 Black";
const char LNW80_ROM2[] PROGMEM = "LNW-80 ROM 2";
const char LNW80_ROM1[] PROGMEM = "LNW-80 ROM 1";
const char HT1080Z[] PROGMEM = "HT-1080z v2.2";
const char L2V1_3_TEC_KANA[] PROGMEM = "LII v1.3 TEC Kana";
const char L2V1_3_TEC[] PROGMEM = "LII v1.3 TEC";
const char L2V1_3_HD_PATCH[] PROGMEM = "LII v1.3 HD Patch";
const char L2V1_3_LC_PATCH[] PROGMEM = "LII v1.3 LC Patch";
const char L2V1_3[] PROGMEM = "LII v1.3";
const char L2V1_2_DELAY_PATCH[] PROGMEM = "LII v1.2 Delay Patch";
const char L2V1_2[] PROGMEM = "LII v1.2";
const char L2V1_1B[] PROGMEM = "LII v1.1b";
const char L2V1_1A[] PROGMEM = "LII v1.1a";
const char L2V1_0[] PROGMEM = "LII v1.0";
const char L1V1_2[] PROGMEM = "LI v1.2"; // In no entry: a v1.2 ROM A sums to the 0xF6CE of LI v1.0
const char L1V1_1[] PROGMEM = "LI v1.1";
const char L1V1_0[] PROGMEM = "LI v1.0";

// Information sourced from https://www.trs-80.com/wordpress/roms/checksums-mod-1/
// Entries in reverse order
const ROMSignature ROM_SIGNATURES[] PROGMEM = {
    {SYS80_ROM5, 0xA74E, 0xDA67, 0x40BA, 0x0000},
    {SYS80_ROM4, 0xA74E, 0xDA67, 0x40BA, 0xB4AD},
    {SYS80_ROM3, 0xA94F, 0xDA67, 0x40BA, 0xB4AD},
    {SYS80_ROM2, 0xA94F, 0xDA67, 0x40BA, 0x0000},
    {SYS80_ROM1, 0xA94F, 0xDA67, 0x40BA, 0x0000},
    {LNW80_ROM2, 0xAB79, 0xDA56, 0x40BA, 0x0000},
    {LNW80_ROM1, 0xAB79, 0xDA45, 0x40BA, 0x0000},
    {HT1080Z, 0xC437, 0xDA30, 0x40BA, 0x0000},
    {L2V1_3_TEC_KANA, 0xA1CA, 0xDA45, 0x3DC0, 0x75AA},
    {L2V1_3_TEC, 0xA1CA, 0xDA45, 0x3DC0, 0x0000},
    {L2V1_3_HD_PATCH, 0xB77B, 0xDA45, 0x3DF9, 0x0000},
    {L2V1_3_LC_PATCH, 0xB058, 0xDA45, 0x4006, 0x0000},
    {L2V1_3, 0xB078, 0xDA45, 0x4006, 0x0000},
    {L2V1_2_DELAY_PATCH, 0xAD8C, 0xDA45, 0x40BA, 0x0000},
    {L2V1_2, 0xAE60, 0xDA45, 0x40BA, 0x0000},
    {L2V1_1B, 0xAE60, 0xDA45, 0x3E3E, 0x0000},
    {L2V1_1A, 0xAE60, 0xDA45, 0x40E0, 0x0000},
    {L2V1_0, 0xAE5D, 0xDA84, 0x4002, 0x0000},
    {L1V1_1, 0x5A51, 0x9F9A, 0x0000, 0x0000}, // The sums of the two 2 KB chips, not yet keyed from a v1.1 machine
    {L1V1_0, 0xF6CE, 0x0000, 0x0000, 0x0000}, // v1.0 and v1.2 alike: the 4 KB of ROM A, which hold Level I BASIC
    {DIAG_ROM, 0xAE31, 0x0000, 0x0000, 0x0000},
};

// Name of the ROM set with these four checksums, nullptr when it is not in the table. A is compared as it is; a B, C or
// D of 0 in the table stands for any checksum, and of the entries that match the one that names more of B, C and D is
// taken. System-80 ROM-1 and ROM-2 carry the same four values: the answer is ROM-2, the first of them.
static inline const char *findROMName(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
    const char *name = nullptr;
    uint8_t bestNamed = 0; // Checksums B, C and D the best match names, plus one

    size_t signatureCount = sizeof(ROM_SIGNATURES) / sizeof(ROM_SIGNATURES[0]);
    for (size_t i = 0; i < signatureCount; ++i)
    {
        ROMSignature s;
        memcpy_P(&s, &ROM_SIGNATURES[i], sizeof(ROMSignature));

        if (s.romA != a)
            continue;

        if ((s.romB != 0 && s.romB != b) || (s.romC != 0 && s.romC != c) || (s.romD != 0 && s.romD != d))
            continue;

        uint8_t named = 1 + (s.romB != 0 ? 1 : 0) + (s.romC != 0 ? 1 : 0) + (s.romD != 0 ? 1 : 0);
        if (named > bestNamed)
        {
            bestNamed = named;
            name = s.name;
        }
    }

    return name;
}

#endif /* ROM_SIGNATURES_H */
