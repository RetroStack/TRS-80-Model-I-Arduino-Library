/*
 * GlobalSettings.cpp - The made-up settings the screens of the ComprehensiveButtonScreen example share
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "GlobalSettings.h"

// Global settings that button items can modify
GlobalSettings buttonDemoSettings;

void cyclePercent(uint8_t &value)
{
    value += 25;
    if (value > 100)
        value = 25;
}

void formatPercent(char *buffer, size_t size, uint8_t value)
{
    snprintf_P(buffer, size, PSTR("%d%%"), value);
}

const __FlashStringHelper *onOffText(bool on)
{
    return on ? F("ON") : F("OFF");
}
