/**
 * ===================================================================
 * Comprehensive MenuScreen Implementation
 * ===================================================================
 *
 * This file shows you exactly how to implement ALL MenuScreen features.
 * Every line is explained so you can understand what's happening!
 *
 * STEP-BY-STEP LEARNING:
 * 1. Constructor: Set up menu items and title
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
static const char ITEM_RESET[] PROGMEM = "Reset to Demo";
static const char ITEM_FEEDBACK_DEMO[] PROGMEM = "User Feedback Demo";
static const char ITEM_EXIT[] PROGMEM = "Exit (Demo)";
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
    return on ? F("ON") : F("OFF");
}

// The six settings, with the values they start with. They live outside the
// menu screen: M1Shield deletes a screen when it switches to another, so the
// menu is deleted when the submenu opens and a new one is built on the way
// back. Values kept in the menu object would start over each time; these
// keep theirs.
struct MenuSettings
{
    bool soundEnabled = true; // Sound effects on/off
    uint8_t difficulty = 1;   // 0=Easy, 1=Normal, 2=Hard
    uint16_t timeout = 15;    // Screen timeout in seconds (5-60)
    uint8_t brightness = 80;  // Brightness percentage (10-100)
    bool autoSave = false;    // Auto save feature on/off
    uint8_t language = 0;     // 0=English, 1=Spanish, 2=French
};
static MenuSettings settings;

// Where the menu button leads from the submenu: a new settings menu, which
// shows the settings as they were left
static Screen *backToSettingsMenu(void *)
{
    return new (std::nothrow) ComprehensiveMenuScreen();
}

// STEP 1: CONSTRUCTOR - Setting up the menu
// This runs every time a settings menu is created: at the start and on each
// way back from the submenu
ComprehensiveMenuScreen::ComprehensiveMenuScreen()
    : MenuScreen()
{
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

    // The footer needs no setup: MenuScreen shows the hints for its controls
    // there, "[^v] Move" and "[S] Select". This menu is the first screen and
    // sets no back screen, so the footer offers no way back.

    // Set initial progress
    setProgressValue(0);

    // Turn LED blue to show menu is ready
    M1Shield.setLEDColor(LEDColor::COLOR_BLUE);

    Serial.println(F("ComprehensiveMenuScreen created with all features!"));
}

// STEP 2: HANDLE MENU ITEM SELECTION
// This runs when user selects a menu item (SELECT, the joystick press, LEFT
// or RIGHT). A disabled item never arrives here: the menu does not activate
// it, and the selection skips it.
Screen *ComprehensiveMenuScreen::_getSelectedMenuItemScreen(int index)
{
    // The menu button arrives as ITEM_INDEX_BACK (-1) on a menu without a
    // back screen.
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
        notifyF(F("Sound toggled"), 2000);
        break;

    case MENU_DIFFICULTY:
        Serial.println();
        _cycleDifficulty();
        refreshMenu(); // Update menu to show new value
        notifyF(F("Difficulty changed!"), 2000);
        break;

    case MENU_TIMEOUT:
        Serial.println();
        _adjustTimeout(5); // Increase by 5 seconds; past 60 back to 5
        refreshMenu();     // Update menu to show new value
        notifyF(F("+5 s, wraps at 60 s"), 2000);
        break;

    case MENU_BRIGHTNESS:
        Serial.println();
        _adjustBrightness(10); // Increase by 10%, up to 100%
        refreshMenu();         // Update menu to show new value
        notifyF(F("+10% up to 100%"), 2000);
        break;

    case MENU_AUTOSAVE:
        Serial.println();
        _toggleAutoSave();
        refreshMenu(); // Update menu to show new value
        notifyF(F("Auto save toggled!"), 2000);
        break;

    case MENU_LANGUAGE:
        Serial.println();
        _cycleLanguage();
        refreshMenu(); // Update menu to show new value
        notifyF(F("Language changed!"), 2000);
        break;

    case MENU_SUBMENU:
    {
        Serial.println(F(" - NAVIGATION DEMO!"));
        // This is where MenuScreen's navigation power really shows!
        // We can return a new screen to navigate to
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
        if (confirmF(F("Reset to the demo values?"), F("Cancel"), F("Reset")) == CONFIRM_RIGHT)
        {
            _resetToDemo();
            alertF(F("Reset. Three items are now disabled."));
            Serial.println(F("Settings reset to the demo values"));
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
            Serial.println(F("User confirmed exit"));
            // In a real app, you would return a new screen here
            // For this example, we'll just show a message and stay
            alertF(F("No screen to exit to"));
            notifyF(F("Staying in the menu"), 3000);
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
//
// A disabled item shows why it is disabled in place of its value. That is
// visible on every display, also on a monochrome one, which cannot draw the
// item gray.
const __FlashStringHelper *ComprehensiveMenuScreen::_getMenuItemConfigValueF(uint8_t index)
{
    switch (index)
    {
    case MENU_SOUND:
        return onOff(settings.soundEnabled);

    case MENU_DIFFICULTY:
        return _isMenuItemEnabled(index) ? difficultyName(settings.difficulty) : F("No sound");

    case MENU_BRIGHTNESS:
        // The percentage is put together below
        return _isMenuItemEnabled(index) ? nullptr : F("Short timeout");

    case MENU_AUTOSAVE:
        return onOff(settings.autoSave);

    case MENU_LANGUAGE:
        return _isMenuItemEnabled(index) ? languageName(settings.language) : F("Auto Save on");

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
        snprintf_P(_numericBuffer, sizeof(_numericBuffer), PSTR("%u s"), settings.timeout);
        return _numericBuffer;

    case MENU_BRIGHTNESS:
        snprintf_P(_numericBuffer, sizeof(_numericBuffer), PSTR("%d%%"), settings.brightness);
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
        return settings.soundEnabled;

    case MENU_BRIGHTNESS:
        // Brightness only adjustable when timeout is 10s or higher
        return settings.timeout >= 10;

    case MENU_LANGUAGE:
        // Language can't be changed when auto save is enabled
        return !settings.autoSave;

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
    settings.soundEnabled = !settings.soundEnabled;
    Serial.print(F("Sound effects: "));
    Serial.println(onOff(settings.soundEnabled));

    // Without sound the Game Difficulty item is disabled. It is not left on
    // Easy then: Easy becomes Normal.
    if (!settings.soundEnabled && settings.difficulty == 0)
    {
        settings.difficulty = 1; // Change from Easy to Normal
        Serial.println(F("Auto-adjusted difficulty from Easy to Normal (Game Difficulty is disabled while sound is off)"));
    }
}

void ComprehensiveMenuScreen::_cycleDifficulty()
{
    settings.difficulty = (settings.difficulty + 1) % 3; // Cycle: 0->1->2->0
    Serial.print(F("Difficulty: "));
    Serial.println(difficultyName(settings.difficulty));

    // Changing to Easy switches Auto Save off. It can be switched on again
    // afterwards: the Auto Save item is always enabled.
    if (settings.difficulty == 0 && settings.autoSave)
    {
        settings.autoSave = false;
        Serial.println(F("Auto-disabled Auto Save (changing to Easy switches it off)"));
    }
}

void ComprehensiveMenuScreen::_adjustTimeout(int delta)
{
    settings.timeout += delta;

    // Keep timeout in reasonable range (5-60 seconds). Past 60 it starts
    // again at 5: stepping up reaches every value, the short ones too.
    if (settings.timeout < 5)
        settings.timeout = 5;
    if (settings.timeout > 60)
        settings.timeout = 5;

    Serial.print(F("Timeout: "));
    Serial.print(settings.timeout);
    Serial.println(F(" s"));

    // If timeout is too low, adjust brightness to a safe level. That happens
    // on the step from 60 s back to 5 s.
    if (settings.timeout < 10 && settings.brightness > 50)
    {
        settings.brightness = 50;
        Serial.println(F("Auto-adjusted brightness to 50% (brightness limited when timeout < 10s)"));
    }
}

void ComprehensiveMenuScreen::_adjustBrightness(int delta)
{
    settings.brightness += delta;

    // Keep brightness in reasonable range (10-100%)
    if (settings.brightness < 10)
        settings.brightness = 10;
    if (settings.brightness > 100)
        settings.brightness = 100;

    Serial.print(F("Brightness: "));
    Serial.print(settings.brightness);
    Serial.println(F("%"));
}

void ComprehensiveMenuScreen::_toggleAutoSave()
{
    settings.autoSave = !settings.autoSave;
    Serial.print(F("Auto Save: "));
    Serial.println(onOff(settings.autoSave));

    // If auto save was turned on, reset language to English
    if (settings.autoSave && settings.language != 0)
    {
        settings.language = 0; // Reset to English
        Serial.println(F("Auto-reset language to English (language locked when Auto Save is on)"));
    }
}

void ComprehensiveMenuScreen::_cycleLanguage()
{
    settings.language = (settings.language + 1) % 3; // Cycle: 0->1->2->0
    Serial.print(F("Language: "));
    Serial.println(languageName(settings.language));
}

void ComprehensiveMenuScreen::_resetToDemo()
{
    // Not the values the menu starts with: these disable three items, to
    // show what a disabled item looks like
    settings.soundEnabled = false; // OFF (disables Game Difficulty)
    settings.difficulty = 1;       // Normal
    settings.timeout = 5;          // 5 s (low enough to disable Brightness)
    settings.brightness = 50;      // 50%
    settings.autoSave = true;      // ON (disables Language)
    settings.language = 0;         // English

    Serial.println(F("Demo values set: Sound off, Timeout 5 s and Auto Save on disable three items"));
}

void ComprehensiveMenuScreen::_showUserFeedbackDemo()
{
    Serial.println(F("=== USER FEEDBACK DEMO STARTING ==="));

    // Demo 1: Simple alert
    alertF(F("This is an alert"));
    Serial.println(F("Alert demo completed"));

    // Demo 2: Confirmation with choice handling
    ConfirmResult choice = confirmF(F("Like this menu?"), F("No"), F("Yes"));
    if (choice == CONFIRM_LEFT)
    {
        alertF(F("You chose No"));
        Serial.println(F("User said No to liking the menu"));
    }
    else
    {
        alertF(F("You chose Yes"));
        Serial.println(F("User said Yes to liking the menu"));
    }

    // Demo 3: Chained confirmations for complex workflows
    //
    // Every path ends with a notification (non-blocking): it stays after the
    // demo has returned, for its time. Nothing follows it, because a dialog
    // takes the place of a notification at once.
    if (confirmF(F("See a longer example?"), F("Skip"), F("Show")) == CONFIRM_RIGHT)
    {
        alertF(F("Dialogs can follow each other"));

        if (confirmF(F("Simulate a file save?"), F("Cancel"), F("Continue")) == CONFIRM_RIGHT)
        {
            notifyF(F("Simulated save done"), 3000);
            Serial.println(F("Complex demo: simulated file operation"));
        }
        else
        {
            notifyF(F("Save cancelled"), 2000);
            Serial.println(F("Complex demo: file operation cancelled"));
        }
    }
    else
    {
        // Demo 4: Notification (non-blocking)
        notifyF(F("Gone in 4 seconds"), 4000);
        Serial.println(F("User skipped complex demo; notification shown (will auto-dismiss)"));
    }

    Serial.println(F("=== USER FEEDBACK DEMO COMPLETED ==="));
}
