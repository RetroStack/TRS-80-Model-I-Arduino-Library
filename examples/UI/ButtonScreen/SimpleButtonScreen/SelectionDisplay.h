/*
 * SelectionDisplay.h - The screen of the SimpleButtonScreen example that names the button that was activated
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef SELECTION_DISPLAY_H
#define SELECTION_DISPLAY_H

#include <ConsoleScreen.h>

class SelectionDisplay : public ConsoleScreen
{
private:
    int _selectedOption;

protected:
    void _executeOnce() override;

public:
    explicit SelectionDisplay(int option);
};

#endif /* SELECTION_DISPLAY_H */
