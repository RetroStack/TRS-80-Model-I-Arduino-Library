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
