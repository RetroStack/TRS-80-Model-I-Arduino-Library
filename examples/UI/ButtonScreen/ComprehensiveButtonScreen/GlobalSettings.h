#ifndef GLOBAL_SETTINGS_H
#define GLOBAL_SETTINGS_H

#include <Arduino.h>
#include <Screen.h>

// Global settings structure
struct GlobalSettings
{
    bool audioEnabled = true;
    uint8_t brightness = 75;
    uint8_t volume = 50;
    bool wifiEnabled = false;
    uint8_t contrast = 100;
    bool debugMode = false;
};

extern GlobalSettings buttonDemoSettings;

// What the screens of this example do with a setting that is a percentage
void cyclePercent(uint8_t &value);                            // Step through 25, 50, 75 and 100, then start over
bool nudgePercent(uint8_t &value, ActionTaken action);        // Five down on LEFT, five up on RIGHT, within 0 and 100; whether the value changed
void formatPercent(char *buffer, size_t size, uint8_t value); // Write the value followed by a percent sign

// The one word every screen of this example shows a setting that is on or off as
const __FlashStringHelper *onOffText(bool on);

#endif /* GLOBAL_SETTINGS_H */
