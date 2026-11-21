#ifndef SETTINGS_SCREEN_H
#define SETTINGS_SCREEN_H

#include <ConsoleScreen.h>

class SettingsScreen : public ConsoleScreen
{
private:
    int _settingType;

protected:
    void _executeOnce() override;

public:
    SettingsScreen(int type);

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
};

#endif /* SETTINGS_SCREEN_H */
