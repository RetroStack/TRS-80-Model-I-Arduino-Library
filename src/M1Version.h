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
#define M1_VERSION_MINOR 1
#define M1_VERSION_REVISION 0

// Single comparable number: major * 10000 + minor * 100 + revision
#define M1_VERSION ((M1_VERSION_MAJOR) * 10000L + (M1_VERSION_MINOR) * 100L + (M1_VERSION_REVISION))

#endif /* M1_VERSION_H */
