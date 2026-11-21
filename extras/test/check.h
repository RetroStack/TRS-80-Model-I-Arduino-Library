/*
 * check.h - Shared harness for the native (host) tests
 *
 * One CHECK per expectation, one line of output per CHECK, and a summary whose
 * return value is the exit code of main(). A test returns non-zero on failure
 * so make and CI stop.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef CHECK_H
#define CHECK_H

#include <cstdio>

// Failed checks so far. A function-local static, so every translation unit of
// a test binary counts into the same total.
inline int &checkFailures()
{
    static int failures = 0;
    return failures;
}

#define CHECK(cond, msg)                     \
    do                                       \
    {                                        \
        if (!(cond))                         \
        {                                    \
            printf("  FAIL %s\n", msg);      \
            checkFailures()++;               \
        }                                    \
        else                                 \
            printf("  ok   %s\n", msg);      \
    } while (0)

// Print the summary line and return the exit code for main()
inline int checkSummary()
{
    if (checkFailures())
    {
        printf("%d check(s) failed\n", checkFailures());
        return 1;
    }

    printf("all checks passed\n");
    return 0;
}

#endif /* CHECK_H */
