/*
 * check.h - Shared harness for the native (host) tests
 *
 * One CHECK per expectation, one line of output per CHECK, and a summary that
 * names the checks that failed once more and whose return value is the exit
 * code of main(). A test returns non-zero on failure so make and CI fail.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef CHECK_H
#define CHECK_H

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

// The messages of the checks that failed so far, in the order they failed. A
// function-local static, so every translation unit of a test binary adds to
// the same list. The messages are copied: a test may build one in a buffer.
inline std::vector<std::string> &checkFailures()
{
    static std::vector<std::string> failures;
    return failures;
}

// Print the line of a check that failed and keep its message for the summary
inline void checkFailed(const char *message)
{
    printf("  FAIL %s\n", message);
    checkFailures().push_back(message);
}

#define CHECK(cond, msg)                \
    do                                  \
    {                                   \
        if (!(cond))                    \
            checkFailed(msg);           \
        else                            \
            printf("  ok   %s\n", msg); \
    } while (0)

// Print the summary and return the exit code for main()
//
// The checks that failed are listed again, because their FAIL lines stand
// among the ok lines of a few thousand others. Under GitHub Actions each is an
// ::error:: line, which the run shows as an annotation; such a line ends at
// its first line end and takes a percent sign as the start of an escape, so
// those three characters are written as their escapes.
inline int checkSummary()
{
    const std::vector<std::string> &failures = checkFailures();
    if (failures.empty())
    {
        printf("all checks passed\n");
        return 0;
    }

    const char *actions = std::getenv("GITHUB_ACTIONS");
    const bool annotate = (actions != nullptr && actions[0] != '\0');

    printf("%u check(s) failed:\n", (unsigned)failures.size());
    for (const std::string &failure : failures)
    {
        std::string line = annotate ? "::error::" : "  FAIL ";
        for (const char c : failure)
        {
            if (annotate && (c == '%' || c == '\r' || c == '\n'))
            {
                line += (c == '%') ? "%25" : (c == '\r') ? "%0D" : "%0A";
            }
            else
            {
                line += c;
            }
        }
        printf("%s\n", line.c_str());
    }
    return 1;
}

#endif /* CHECK_H */
