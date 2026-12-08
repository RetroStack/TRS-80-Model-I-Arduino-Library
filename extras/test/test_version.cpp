/*
 * test_version.cpp - Every place that carries the version agrees with the manifest
 *
 * M1Version.h is what a sketch and Model1.getVersion() see; library.properties
 * is what the Arduino tooling sees. Nothing ties the two together except this
 * test, and they have drifted apart across a release before. The issue forms
 * offer the version as the placeholder of their Library version field, and the
 * newest entry of CHANGELOG.md is headed by it or by "Unreleased"; RELEASING.md
 * step 2 writes all of them by hand.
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

// Copy the value that starts at text into out: up to the end of the line,
// without the blanks around it and without a pair of quotes around it.
// Returns false if it does not fit.
static bool copyValue(const char *text, char *out, size_t outSize)
{
    text += strspn(text, " \t");
    size_t length = strcspn(text, "\r\n");
    while (length > 0 && (text[length - 1] == ' ' || text[length - 1] == '\t'))
    {
        length--;
    }
    if (length >= 2 && (text[0] == '"' || text[0] == '\'') && text[length - 1] == text[0])
    {
        text++;
        length -= 2;
    }
    if (length >= outSize)
    {
        return false;
    }
    memcpy(out, text, length);
    out[length] = '\0';
    return true;
}

// Read the placeholder of the library-version field of an issue form, a path
// from the root of the repository: the "placeholder:" line that follows
// "id: library-version" before the next field starts with "- type:". Returns
// false if the file, the field or the line is missing.
static bool readFormPlaceholder(const char *form, char *out, size_t outSize)
{
    char path[160];
    snprintf(path, sizeof(path), "../../%s", form);
    FILE *file = fopen(path, "r");
    if (!file)
    {
        return false;
    }

    // A line longer than the buffer comes in pieces; only the first piece of
    // a line is looked at
    char line[256];
    bool lineStart = true;
    bool inField = false;
    bool found = false;
    while (fgets(line, sizeof(line), file))
    {
        bool atStart = lineStart;
        lineStart = strchr(line, '\n') != nullptr;
        if (!atStart)
        {
            continue;
        }

        const char *text = line + strspn(line, " \t");
        if (strncmp(text, "- type:", 7) == 0)
        {
            if (inField)
            {
                break;
            }
        }
        else if (strncmp(text, "id:", 3) == 0)
        {
            char id[64];
            inField = copyValue(text + 3, id, sizeof(id)) && strcmp(id, "library-version") == 0;
        }
        else if (inField && strncmp(text, "placeholder:", 12) == 0)
        {
            found = copyValue(text + 12, out, outSize);
            break;
        }
    }

    fclose(file);
    return found;
}

// Read the first "## " heading of CHANGELOG.md up to " - ": the version of a
// release, or "Unreleased" between releases. Returns false if the file or the
// heading is missing.
static bool readChangelogHeading(char *out, size_t outSize)
{
    FILE *file = fopen("../../CHANGELOG.md", "r");
    if (!file)
    {
        return false;
    }

    char line[256];
    bool lineStart = true;
    bool found = false;
    while (fgets(line, sizeof(line), file))
    {
        bool atStart = lineStart;
        lineStart = strchr(line, '\n') != nullptr;
        if (atStart && strncmp(line, "## ", 3) == 0)
        {
            const char *text = line + 3;
            size_t length = strcspn(text, "\r\n");
            const char *separator = strstr(text, " - ");
            if (separator && (size_t)(separator - text) < length)
            {
                length = separator - text;
            }
            if (length < outSize)
            {
                memcpy(out, text, length);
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

    // The placeholder of the Library version field of each issue form
    const char *const forms[] = {".github/ISSUE_TEMPLATE/bug_report.yml", ".github/ISSUE_TEMPLATE/feature_request.yml", ".github/ISSUE_TEMPLATE/hardware_report.yml"};
    for (const char *form : forms)
    {
        char message[160];
        char placeholder[32];
        bool havePlaceholder = readFormPlaceholder(form, placeholder, sizeof(placeholder));
        snprintf(message, sizeof(message), "%s has a placeholder in its library-version field", form);
        CHECK(havePlaceholder, message);

        if (haveManifest && havePlaceholder)
        {
            bool same = strcmp(placeholder, manifest) == 0;
            if (!same)
            {
                printf("       %s says %s, library.properties says %s\n", form, placeholder, manifest);
            }
            snprintf(message, sizeof(message), "%s names the version of library.properties", form);
            CHECK(same, message);
        }
    }

    // The heading of the newest entry of CHANGELOG.md
    char heading[64];
    bool haveHeading = readChangelogHeading(heading, sizeof(heading));
    CHECK(haveHeading, "CHANGELOG.md has a ## heading");
    if (haveManifest && haveHeading)
    {
        bool fits = strcmp(heading, manifest) == 0 || strcmp(heading, "Unreleased") == 0;
        if (!fits)
        {
            printf("       CHANGELOG.md says %s, library.properties says %s\n", heading, manifest);
        }
        CHECK(fits, "CHANGELOG.md is headed Unreleased or the version of library.properties");
    }

    return checkSummary();
}
