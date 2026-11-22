#include "GlobalSettings.h"

// Global settings that button items can modify
GlobalSettings buttonDemoSettings;

void cyclePercent(uint8_t &value)
{
    value += 25;
    if (value > 100)
        value = 25;
}

bool nudgePercent(uint8_t &value, ActionTaken action)
{
    bool changed = false;

    if (action & BUTTON_LEFT && value > 0)
    {
        value = max(0, value - 5);
        changed = true;
    }
    if (action & BUTTON_RIGHT && value < 100)
    {
        value = min(100, value + 5);
        changed = true;
    }

    return changed;
}

void formatPercent(char *buffer, size_t size, uint8_t value)
{
    snprintf_P(buffer, size, PSTR("%d%%"), value);
}

const __FlashStringHelper *onOffText(bool on)
{
    return on ? F("ON") : F("OFF");
}
