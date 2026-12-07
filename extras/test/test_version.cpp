/*
 * test_version.cpp - The version in the source matches the version in the manifest
 *
 * M1Version.h is what a sketch and Model1.getVersion() see; library.properties
 * is what the Arduino tooling sees. Nothing ties the two together except this
 * test, and they have drifted apart across a release before.
 *
 * Run with: make -C extras/test
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "M1Version.h"
#include "check.h"
#include <cstdio>
#include <cstring>

// Read the value of "version=" from library.properties. Returns false if the
// file or the line is missing.
static bool readManifestVersion(char *out, size_t outSize)
{
    FILE *file = fopen("../../library.properties", "r");
    if (!file)
    {
        return false;
    }

    char line[256];
    bool found = false;
    while (fgets(line, sizeof(line), file))
    {
        if (strncmp(line, "version=", 8) == 0)
        {
            size_t length = strcspn(line + 8, "\r\n");
            if (length < outSize)
            {
                memcpy(out, line + 8, length);
                out[length] = '\0';
                found = true;
            }
            break;
        }
    }

    fclose(file);
    return found;
}

int main()
{
    printf("version\n");

    char manifest[32];
    bool haveManifest = readManifestVersion(manifest, sizeof(manifest));
    CHECK(haveManifest, "library.properties has a version line");

    char source[32];
    snprintf(source, sizeof(source), "%d.%d.%d", M1_VERSION_MAJOR, M1_VERSION_MINOR, M1_VERSION_REVISION);

    if (haveManifest)
    {
        bool same = strcmp(manifest, source) == 0;
        if (!same)
        {
            printf("       library.properties says %s, M1Version.h says %s\n", manifest, source);
        }
        CHECK(same, "M1Version.h matches library.properties");
    }

    CHECK(M1_VERSION == M1_VERSION_MAJOR * 10000L + M1_VERSION_MINOR * 100L + M1_VERSION_REVISION,
          "M1_VERSION combines the three parts");
    CHECK(M1_VERSION >= 20000L, "M1_VERSION compares as 2.0.0 or later");

    // The text of the version, made from the three numbers at compile time
    if (haveManifest)
    {
        bool same = strcmp(manifest, M1_VERSION_STRING) == 0;
        if (!same)
        {
            printf("       library.properties says %s, M1_VERSION_STRING says %s\n", manifest, M1_VERSION_STRING);
        }
        CHECK(same, "M1_VERSION_STRING matches library.properties");
    }

    return checkSummary();
}
