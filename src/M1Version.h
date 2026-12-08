/*
 * M1Version.h - Library version, available at compile time
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef M1_VERSION_H
#define M1_VERSION_H

// The one place the version is written in the source. library.properties must
// say the same; CI compares the two.
#define M1_VERSION_MAJOR 2
#define M1_VERSION_MINOR 4
#define M1_VERSION_REVISION 0

// Single comparable number: major * 10000 + minor * 100 + revision
#define M1_VERSION ((M1_VERSION_MAJOR) * 10000L + (M1_VERSION_MINOR) * 100L + (M1_VERSION_REVISION))

// The version as a string literal such as "2.1.0", made from the three numbers at compile time
#define M1_VERSION_STRING M1_VERSION_XSTR_(M1_VERSION_MAJOR) "." M1_VERSION_XSTR_(M1_VERSION_MINOR) "." M1_VERSION_XSTR_(M1_VERSION_REVISION)
#define M1_VERSION_STR_(number) #number                  // The text of a token as it is written; for M1_VERSION_STRING
#define M1_VERSION_XSTR_(number) M1_VERSION_STR_(number) // The text of a macro after its expansion; for M1_VERSION_STRING

#endif /* M1_VERSION_H */
