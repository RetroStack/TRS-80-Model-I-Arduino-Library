/**
 * ===================================================================
 * Comprehensive MenuScreen Implementation
 * ===================================================================
 *
 * This file shows you exactly how to implement ALL MenuScreen features.
 * Every line is explained so you can understand what's happening!
 *
 * STEP-BY-STEP LEARNING:
 * 1. Constructor: Set up menu items, title, and initial settings
 * 2. _getSelectedMenuItemScreen(): Handle what happens when items are selected
 * 3. _getMenuItemConfigValueF() and _getMenuItemConfigValue(): Show current
 *    setting values on the right
 * 4. _isMenuItemEnabled(): Control which items are enabled/disabled
 * 5. Helper methods: Implement the actual setting changes
 * 6. User feedback: Demonstrate alerts, confirmations, and notifications
 * 7. Screen navigation: Show how to navigate to submenus and back
 */

#include "ComprehensiveMenuScreen.h"
#include "SimpleSubmenu.h"
#include <M1Shield.h>
#include <new>

// Menu item indices for easy reference
enum MenuItems
{
    MENU_SOUND = 0,
    MENU_DIFFICULTY = 1,
    MENU_TIMEOUT = 2,
    MENU_BRIGHTNESS = 3,
    MENU_AUTOSAVE = 4,
    MENU_LANGUAGE = 5,
    MENU_SUBMENU = 6,
    MENU_RESET = 7,
    MENU_FEEDBACK_DEMO = 8,
    MENU_EXIT = 9
};

// The menu items, in the order of MenuItems. The strings and the table of them
// are held in flash (PROGMEM) and are written here once: the menu shows them
// and the Serial output names the one that was selected.
static const char ITEM_SOUND[] PROGMEM = "Sound Effects";
static const char ITEM_DIFFICULTY[] PROGMEM = "Game Difficulty";
static const char ITEM_TIMEOUT[] PROGMEM = "Screen Timeout";
static const char ITEM_BRIGHTNESS[] PROGMEM = "Brightness";
static const char ITEM_AUTOSAVE[] PROGMEM = "Auto Save";
static const char ITEM_LANGUAGE[] PROGMEM = "Language";
static const char ITEM_SUBMENU[] PROGMEM = "Go to Submenu";
static const char ITEM_RESET[] PROGMEM = "Reset to Defaults";
static const char ITEM_FEEDBACK_DEMO[] PROGMEM = "User Feedback Demo";
static const char ITEM_EXIT[] PROGMEM = "Exit to Main Menu";
static const char *const MENU_ITEMS[] PROGMEM = {
    ITEM_SOUND, ITEM_DIFFICULTY, ITEM_TIMEOUT, ITEM_BRIGHTNESS, ITEM_AUTOSAVE,
    ITEM_LANGUAGE, ITEM_SUBMENU, ITEM_RESET, ITEM_FEEDBACK_DEMO, ITEM_EXIT};
static const uint8_t MENU_ITEM_COUNT = sizeof(MENU_ITEMS) / sizeof(MENU_ITEMS[0]);

// The text of a menu item as a flash string
static const __FlashStringHelper *menuItem(uint8_t index)
{
    return (const __FlashStringHelper *)pgm_read_ptr(&MENU_ITEMS[index]);
}

// Difficulty level names for display
static const __FlashStringHelper *difficultyName(uint8_t difficulty)
{
    const __FlashStringHelper *names[] = {F("Easy"), F("Normal"), F("Hard")};
    return names[difficulty];
}

// Language names for display
static const __FlashStringHelper *languageName(uint8_t language)
{
    const __FlashStringHelper *names[] = {F("English"), F("Spanish"), F("French")};
    return names[language];
}

// The word a setting that is on or off is shown as, in the menu and on Serial
static const __FlashStringHelper *onOff(bool on)
{
    return on ? F("On") : F("Off");
}

// Where the menu button leads from the submenu: a fresh settings menu
static Screen *backToSettingsMenu(void *)
{
    return new (std::nothrow) ComprehensiveMenuScreen();
}

// STEP 1: CONSTRUCTOR - Setting up the menu
// This runs ONCE when you create the menu screen
ComprehensiveMenuScreen::ComprehensiveMenuScreen()
    : MenuScreen()
{
    // Initialize configuration settings with reasonable defaults
    _soundEnabled = true; // Sound effects enabled
    _difficulty = 1;      // Normal difficulty (0=Easy, 1=Normal, 2=Hard)
    _timeout = 15;        // 15 second timeout
    _brightness = 80;     // 80% brightness
    _autoSave = false;    // Auto save disabled
    _language = 0;        // English (0=English, 1=Spanish, 2=French)

    // Tell MenuScreen about our menu items. setMenuItemsF() takes an array of
    // flash strings and copies the text, so the array can go when this ends.
    const __FlashStringHelper *menuItems[MENU_ITEM_COUNT];
    for (uint8_t i = 0; i < MENU_ITEM_COUNT; i++)
    {
        menuItems[i] = menuItem(i);
    }
    setMenuItemsF(menuItems, MENU_ITEM_COUNT);

    // Set the title that appears in the header
    setTitleF(F("Settings Menu"));

    // Set up the footer label (MenuScreen will show it automatically). This
    // menu is the first screen, so the footer offers no way back.
    const __FlashStringHelper *buttons[] = {F("Change")};
    setButtonItemsF(buttons, 1);

    // Set initial progress
    setProgressValue(0);

    // Turn LED blue to show menu is ready
    M1Shield.setLEDColor(LEDColor::COLOR_BLUE);

    Serial.println(F("ComprehensiveMenuScreen created with all features!"));
}

// STEP 2: HANDLE MENU ITEM SELECTION
// This runs when user selects a menu item (presses Menu/Right button)
Screen *ComprehensiveMenuScreen::_getSelectedMenuItemScreen(int index)
{
    // The menu button arrives as index -1 on a menu without a back screen.
    // This menu is the first screen: there is nothing to go back to.
    if (index < 0)
    {
        return nullptr;
    }

    // Flash LED white to show selection happened
    M1Shield.setLEDColor(LEDColor::COLOR_WHITE);
    delay(100);
    M1Shield.setLEDColor(LEDColor::COLOR_BLUE);

    Serial.print(F("Menu item selected: "));
    Serial.print(index);
    Serial.print(F(" - "));
    if (index < MENU_ITEM_COUNT)
    {
        Serial.print(menuItem(index));
    }

    switch (index)
    {
    case MENU_SOUND:
        Serial.println();
        _toggleSound();
        refreshMenu(); // Update menu to show new value
        notifyF(F("Sound effects toggled!"), 2000);
        break;

    case MENU_DIFFICULTY:
        if (_isMenuItemEnabled(MENU_DIFFICULTY))
        {
            Serial.println();
            _cycleDifficulty();
            refreshMenu(); // Update menu to show new value
            notifyF(F("Difficulty changed!"), 2000);
        }
        else
        {
            Serial.println(F(" (DISABLED - Sound is OFF)"));
            alertF(F("Enable Sound Effects first to change difficulty!"));
        }
        break;

    case MENU_TIMEOUT:
        Serial.println();
        _adjustTimeout(5); // Increase by 5 seconds
        refreshMenu();     // Update menu to show new value
        notifyF(F("Timeout adjusted!"), 2000);
        break;

    case MENU_BRIGHTNESS:
        if (_isMenuItemEnabled(MENU_BRIGHTNESS))
        {
            Serial.println();
            _adjustBrightness(10); // Increase by 10%
            refreshMenu();         // Update menu to show new value
            notifyF(F("Brightness adjusted!"), 2000);
        }
        else
        {
            Serial.println(F(" (DISABLED - Timeout too low)"));
            alertF(F("Set timeout to 10s or higher to adjust brightness!"));
        }
        break;

    case MENU_AUTOSAVE:
        Serial.println();
        _toggleAutoSave();
        refreshMenu(); // Update menu to show new value
        notifyF(F("Auto save toggled!"), 2000);
        break;

    case MENU_LANGUAGE:
        if (_isMenuItemEnabled(MENU_LANGUAGE))
        {
            Serial.println();
            _cycleLanguage();
            refreshMenu(); // Update menu to show new value
            notifyF(F("Language changed!"), 2000);
        }
        else
        {
            Serial.println(F(" (DISABLED - Auto Save is ON)"));
            alertF(F("Turn OFF Auto Save to change language!"));
        }
        break;

    case MENU_SUBMENU:
    {
        Serial.println(F(" - NAVIGATION DEMO!"));
        // This is where MenuScreen's navigation power really shows!
        // We can return a new screen to navigate to
        alertF(F("Navigating to submenu..."));
        SimpleSubmenu *submenu = new (std::nothrow) SimpleSubmenu();
        if (submenu != nullptr)
        {
            // The menu button in the submenu comes back to this menu
            submenu->setBackScreen(backToSettingsMenu);
        }
        return submenu; // Navigate to the submenu!
    }

    case MENU_RESET:
        Serial.println();
        if (confirmF(F("Reset all settings to defaults?"), F("Cancel"), F("Reset")) == CONFIRM_RIGHT)
        {
            _resetToDefaults();
            alertF(F("All settings have been reset to defaults!"));
            Serial.println(F("Settings reset to defaults"));
        }
        else
        {
            Serial.println(F("Reset cancelled by user"));
        }
        break;

    case MENU_FEEDBACK_DEMO:
        Serial.println();
        _showUserFeedbackDemo();
        break;

    case MENU_EXIT:
        Serial.println();
        if (confirmF(F("Exit settings menu?"), F("Stay"), F("Exit")) == CONFIRM_RIGHT)
        {
            alertF(F("Thanks for using the settings menu!"));
            Serial.println(F("User confirmed exit"));
            // In a real app, you would return a new screen here
            // For this example, we'll just show a message and stay
            notifyF(F("Exit confirmed! (Would navigate in real app)"), 3000);
        }
        else
        {
            Serial.println(F("Exit cancelled by user"));
        }
        break;

    default:
        Serial.println(F("Unknown menu item!"));
        alertF(F("Unknown menu selection!"));
        break;
    }

    // Return nullptr to stay on this menu screen
    // In a real application, you might return new screens for some items
    return nullptr;
}

// STEP 3: PROVIDE CONFIGURATION VALUES
// These run whenever the menu is drawn to show current setting values. The
// menu asks for a flash string first: that is the place for a value that is
// one of a few fixed words. An item this answers nullptr for is asked again
// below, for a string in SRAM.
const __FlashStringHelper *ComprehensiveMenuScreen::_getMenuItemConfigValueF(uint8_t index)
{
    switch (index)
    {
    case MENU_SOUND:
        return onOff(_soundEnabled);

    case MENU_DIFFICULTY:
        return difficultyName(_difficulty);

    case MENU_AUTOSAVE:
        return onOff(_autoSave);

    case MENU_LANGUAGE:
        return languageName(_language);

    default:
        return nullptr; // A number, or an item without a configuration value
    }
}

// A value that is put together at run time goes into a buffer of this screen
const char *ComprehensiveMenuScreen::_getMenuItemConfigValue(uint8_t index)
{
    switch (index)
    {
    case MENU_TIMEOUT:
        snprintf_P(_numericBuffer, sizeof(_numericBuffer), PSTR("%u s"), _timeout);
        return _numericBuffer;

    case MENU_BRIGHTNESS:
        snprintf_P(_numericBuffer, sizeof(_numericBuffer), PSTR("%d%%"), _brightness);
        return _numericBuffer;

    default:
        return nullptr; // No configuration value for these items
    }
}

// STEP 4: CONTROL ENABLED/DISABLED STATE
// This runs whenever the menu is drawn to determine which items are enabled
bool ComprehensiveMenuScreen::_isMenuItemEnabled(uint8_t index) const
{
    switch (index)
    {
    case MENU_SOUND:
    case MENU_TIMEOUT:
    case MENU_AUTOSAVE:
    case MENU_SUBMENU:
    case MENU_RESET:
    case MENU_FEEDBACK_DEMO:
    case MENU_EXIT:
        return true; // These are always enabled

    case MENU_DIFFICULTY:
        // Game difficulty only available when sound is enabled
        return _soundEnabled;

    case MENU_BRIGHTNESS:
        // Brightness only adjustable when timeout is 10s or higher
        return _timeout >= 10;

    case MENU_LANGUAGE:
        // Language can't be changed when auto save is enabled
        return !_autoSave;

    default:
        return true;
    }
}

// STEP 5: OPTIONAL LOOP PROCESSING
// This runs continuously while the menu is active
void ComprehensiveMenuScreen::loop()
{
    // Call parent MenuScreen::loop() to handle notification timeouts
    MenuScreen::loop();

    // In this example, we don't need additional continuous processing
    // But you could add things like:
    // - Periodic updates to configuration values
    // - Background animations
    // - Network status checks
    // - Sensor readings
    // etc.
}

// STEP 6: HELPER METHODS FOR SETTING CHANGES
// These implement the actual configuration changes

void ComprehensiveMenuScreen::_toggleSound()
{
    _soundEnabled = !_soundEnabled;
    Serial.print(F("Sound effects: "));
    Serial.println(onOff(_soundEnabled));

    // If sound was turned off and difficulty was Easy, change to Normal
    // because Easy difficulty will become disabled
    if (!_soundEnabled && _difficulty == 0)
    {
        _difficulty = 1; // Change from Easy to Normal
        Serial.println(F("Auto-adjusted difficulty from Easy to Normal (Easy becomes disabled when sound is off)"));
    }
}

void ComprehensiveMenuScreen::_cycleDifficulty()
{
    _difficulty = (_difficulty + 1) % 3; // Cycle: 0->1->2->0
    Serial.print(F("Difficulty: "));
    Serial.println(difficultyName(_difficulty));

    // If difficulty was set to Easy, disable auto save
    if (_difficulty == 0 && _autoSave)
    {
        _autoSave = false;
        Serial.println(F("Auto-disabled Auto Save (Auto Save not allowed on Easy difficulty)"));
    }
}

void ComprehensiveMenuScreen::_adjustTimeout(int delta)
{
    _timeout += delta;

    // Keep timeout in reasonable range (5-60 seconds)
    if (_timeout < 5)
        _timeout = 5;
    if (_timeout > 60)
        _timeout = 60;

    Serial.print(F("Timeout: "));
    Serial.print(_timeout);
    Serial.println(F(" s"));

    // If timeout is too low, adjust brightness to a safe level
    if (_timeout < 10 && _brightness > 50)
    {
        _brightness = 50;
        Serial.println(F("Auto-adjusted brightness to 50% (brightness limited when timeout < 10s)"));
    }
}

void ComprehensiveMenuScreen::_adjustBrightness(int delta)
{
    _brightness += delta;

    // Keep brightness in reasonable range (10-100%)
    if (_brightness < 10)
        _brightness = 10;
    if (_brightness > 100)
        _brightness = 100;

    Serial.print(F("Brightness: "));
    Serial.print(_brightness);
    Serial.println(F("%"));
}

void ComprehensiveMenuScreen::_toggleAutoSave()
{
    _autoSave = !_autoSave;
    Serial.print(F("Auto Save: "));
    Serial.println(onOff(_autoSave));

    // If auto save was turned on, reset language to English
    if (_autoSave && _language != 0)
    {
        _language = 0; // Reset to English
        Serial.println(F("Auto-reset language to English (language locked when Auto Save is on)"));
    }
}

void ComprehensiveMenuScreen::_cycleLanguage()
{
    _language = (_language + 1) % 3; // Cycle: 0->1->2->0
    Serial.print(F("Language: "));
    Serial.println(languageName(_language));
}

void ComprehensiveMenuScreen::_resetToDefaults()
{
    // Reset all settings to their default values
    _soundEnabled = false; // Default to OFF to show disabled items
    _difficulty = 1;       // Normal
    _timeout = 5;          // 5s (low enough to disable brightness)
    _brightness = 50;      // 50%
    _autoSave = true;      // ON (to disable language)
    _language = 0;         // English

    Serial.println(F("All settings reset to defaults (with some items disabled for demo)"));
}

void ComprehensiveMenuScreen::_showUserFeedbackDemo()
{
    Serial.println(F("=== USER FEEDBACK DEMO STARTING ==="));

    // Demo 1: Simple alert
    alertF(F("This is a simple alert dialog!"));
    Serial.println(F("Alert demo completed"));

    // Demo 2: Confirmation with choice handling
    ConfirmResult choice = confirmF(F("Do you like this menu system?"), F("No"), F("Yes"));
    if (choice == CONFIRM_LEFT)
    {
        alertF(F("No problem! We'll keep improving it."));
        Serial.println(F("User said No to liking the menu"));
    }
    else
    {
        alertF(F("Great! Thanks for the positive feedback!"));
        Serial.println(F("User said Yes to liking the menu"));
    }

    // Demo 3: Notification (non-blocking)
    notifyF(F("This notification will auto-dismiss in 4 seconds!"), 4000);
    Serial.println(F("Notification demo started (will auto-dismiss)"));

    // Demo 4: Chained confirmations for complex workflows
    if (confirmF(F("Want to see a more complex example?"), F("Skip"), F("Show")) == CONFIRM_RIGHT)
    {
        alertF(F("Complex workflows can chain multiple dialogs..."));

        if (confirmF(F("Should we simulate a file operation?"), F("Cancel"), F("Continue")) == CONFIRM_RIGHT)
        {
            alertF(F("Simulating file save..."));
            notifyF(F("File saved successfully!"), 3000);
            Serial.println(F("Complex demo: simulated file operation"));
        }
        else
        {
            notifyF(F("File operation cancelled"), 2000);
            Serial.println(F("Complex demo: file operation cancelled"));
        }
    }
    else
    {
        Serial.println(F("User skipped complex demo"));
    }

    Serial.println(F("=== USER FEEDBACK DEMO COMPLETED ==="));
}
