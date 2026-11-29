/*
 * AboutScreen.h - The About screen of the ComprehensiveButtonScreen example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef ABOUT_SCREEN_H
#define ABOUT_SCREEN_H

#include <ConsoleScreen.h>

// The screen behind "About": a console that prints a few lines once it is open
class AboutScreen : public ConsoleScreen
{
protected:
    void _executeOnce() override;

public:
    AboutScreen();
};

#endif /* ABOUT_SCREEN_H */
