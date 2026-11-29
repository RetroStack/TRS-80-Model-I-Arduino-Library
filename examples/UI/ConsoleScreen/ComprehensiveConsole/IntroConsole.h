/*
 * IntroConsole.h - The intro of the ComprehensiveConsole example, which moves on to the demo by itself
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef INTRO_CONSOLE_H
#define INTRO_CONSOLE_H

#include <ConsoleScreen.h>

class IntroConsole : public ConsoleScreen
{
protected:
    // Writes the intro once the console is open
    void _executeOnce() override;

public:
    IntroConsole();
};

#endif /* INTRO_CONSOLE_H */
