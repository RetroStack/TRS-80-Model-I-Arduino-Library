/*
 * SettingsScreen.h - The console that shows and toggles one setting of the ComprehensiveButtonScreen example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef SETTINGS_SCREEN_H
#define SETTINGS_SCREEN_H

#include <ConsoleScreen.h>

// The settings a SettingsScreen can show, one per screen
enum SettingType : uint8_t
{
    SETTING_AUDIO,
    SETTING_DEBUG
};

class SettingsScreen : public ConsoleScreen
{
private:
    SettingType _settingType;

protected:
    void _executeOnce() override;

public:
    explicit SettingsScreen(SettingType type);

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
};

#endif /* SETTINGS_SCREEN_H */
