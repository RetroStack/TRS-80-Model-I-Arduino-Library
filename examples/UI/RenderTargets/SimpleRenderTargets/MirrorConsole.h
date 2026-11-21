/*
 * MirrorConsole.h - The console the SimpleRenderTargets example shows on every target
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef MIRROR_CONSOLE_H
#define MIRROR_CONSOLE_H

#include <ConsoleScreen.h>

// A console is enough to show that one write reaches every target.
class MirrorConsole : public ConsoleScreen
{
protected:
    void _executeOnce() override;

public:
    MirrorConsole();
};

#endif /* MIRROR_CONSOLE_H */
