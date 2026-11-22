# MenuScreen Class

The `MenuScreen` class provides a complete framework for creating navigable menu interfaces with automatic pagination, visual selection feedback, and input handling. It extends `ContentScreen` to offer standardized menu functionality while allowing customization of menu items and actions.

**NEW: Comprehensive String Support** - Menu items now support three formats:

- **C-string arrays** (`const char**`) - For simple static menus
- **String arrays** (`String*`) - For dynamic menus built at runtime
- **F-string arrays** (`const __FlashStringHelper**`) - For memory-efficient static menus

Plus all inherited ContentScreen string functions (setTitle, notify, alert, confirm, drawText).

## Table of Contents

- [Constructor](#constructor)
- [Destructor](#destructor)
- [Menu Management](#menu-management)
- [Navigation System](#navigation-system)
- [Input Handling](#input-handling)
- [Pagination](#pagination)
- [Protected Methods](#protected-methods)
  - [Abstract Methods](#abstract-methods)
  - [Optional Override Methods](#optional-override-methods)
  - [Protected Utility Methods](#protected-utility-methods)
- [Visual Design](#visual-design)
- [Implementation Pattern](#implementation-pattern)
- [Memory Management](#memory-management)
- [Notes](#notes)
- [Example](#example)

## Constructor

- **`MenuScreen()`** - Creates a new MenuScreen instance

Creates a new `MenuScreen` instance with:

- No menu items initially
- First item selected by default
- Page 0 displayed
- Automatic pagination based on content area height

> **Note**: This is an abstract class - derived classes must implement `_getSelectedMenuItemScreen()`

## Destructor

- **`virtual ~MenuScreen()`** - Frees dynamically allocated menu items

Ensures proper cleanup of any dynamically allocated menu items to prevent memory leaks when menu screens are destroyed.

## Menu Management

MenuScreen supports three ways to set menu items for maximum flexibility:

- **`void setMenuItems(const char** menuItems, uint8_t menuItemCount)`\*\* - Set menu items from C-string array
- **`void setMenuItems(String* menuItems, uint8_t menuItemCount)`** - Set menu items from Arduino String array
- **`void setMenuItemsF(const \_\_FlashStringHelper** menuItems, uint8_t menuItemCount)`\*\* - Set menu items from F-string array
- **`void clearMenuItems()`** - Clear and free all dynamically allocated menu items
- **`void refreshMenu()`** - Refresh the menu content area display

### Setting Menu Items

Choose the method that best fits your use case:

#### Static Menus (C-strings)

For simple, unchanging menu items:

```cpp
const char* items[] = {"New Game", "Load Game", "Settings", "Exit"};
setMenuItems(items, 4);
```

#### Dynamic Menus (Arduino Strings)

For menus with content built at runtime:

```cpp
String playerName = "Alice";
int score = 1250;

String items[] = {
    String("Continue as ") + playerName,
    String("High Score: ") + String(score),
    "New Game",
    "Settings"
};
setMenuItems(items, 4);
```

#### Memory-Efficient Static Menus (F-strings)

For static menus that save RAM:

```cpp
const __FlashStringHelper* items[] = {
    F("New Game"),
    F("Load Game"),
    F("Settings"),
    F("Exit")
};
setMenuItemsF(items, 4);
```

### Menu Item Management

All `setMenuItems()` methods:

- **Deep Copy**: Creates copies of all strings - original array can be freed
- **Dynamic Allocation**: Automatically manages memory for menu items
- **Auto-Reset**: Selection returns to first item when menu changes
- **Pagination Update**: Automatically recalculates pages when items change
- **Indices Kept**: Every item keeps the index it was given, in all three forms. A null entry, or an item whose copy could not be allocated, leaves an empty row that cannot be selected; an empty string is an item with an empty label
- **Empty Menu**: With no items the menu shows "No items". Then, and when every item is disabled, nothing is selected and the navigation and selection controls do nothing

**Example:**

```cpp
const char* items[] = {"New Game", "Load Game", "Settings", "Exit"};
setMenuItems(items, 4);
```

### Setting Menu Items from FlashString

The `setMenuItemsF()` method provides memory-efficient menu configuration using FlashString (F() macro):

- **Flash Storage**: Menu text stored in flash memory instead of RAM
- **Deep Copy**: Converts FlashStrings to regular strings with automatic allocation
- **Memory Efficient**: Significant RAM savings for static menu text
- **Same Behavior**: Identical functionality to `setMenuItems()` with better memory usage

**Example:**

```cpp
// Memory-efficient menu using FlashString array
static const __FlashStringHelper* flashItems[] = {
    F("New Game"),     // Stored in flash, not RAM
    F("Load Game"),
    F("Settings"),
    F("Exit")
};
setMenuItemsF(flashItems, 4);
```

**Memory Benefits:**

- **RAM Savings**: Menu text stored in abundant flash memory instead of scarce RAM
- **Static Text**: Ideal for fixed menu items that don't change at runtime
- **Automatic Conversion**: FlashStrings automatically converted and allocated as needed

### Refreshing Menu Display

The `refreshMenu()` method allows efficient updating of the menu content area without redrawing the entire screen:

- **Efficient Updates**: Only redraws the menu content area, preserving header/footer/notifications
- **Safe Operation**: Only updates when screen is active, ignores calls when screen is inactive
- **Common Usage**: Call after operations that change menu item text or appearance

**Example Usage:**

```cpp
void MyMenuScreen::_toggleSetting() {
    _settingEnabled = !_settingEnabled;

    // Update menu item text to reflect new state
    _menuItems[2] = _settingEnabled ? "Disable Feature" : "Enable Feature";

    // Refresh the menu display to show updated text
    refreshMenu();
}
```

**When to Use:**

- After changing menu item text dynamically
- Following toggle operations that affect menu display
- When menu appearance needs updating without full screen refresh
- For responsive UI updates during user interactions

## Navigation System

### Selection Control

Navigation is handled automatically by the base class:

- **UP**: Move to the previous enabled item (wraps to the last one)
- **DOWN**: Move to the next enabled item (wraps to the first one)
- **SELECT, the joystick press, LEFT or RIGHT**: Activate the selected item
- **MENU**: Go to the screen set with [`setBackScreen()`](ContentScreen.md#back-navigation); when none is set, `_getSelectedMenuItemScreen(-1)` decides

UP, DOWN, LEFT and RIGHT are the direction buttons or the joystick. A direction that is held repeats.

No control jumps a page. The shield has no page keys, and Left and Right activate the selected item; Up and Down take the selection through the pages one item at a time. Where the menu is longer than a page, the header shows how far it has come: see [Position in the Header](#position-in-the-header).

### Selection Wrapping

- **Top Wrap**: Selecting up from first item goes to last item
- **Bottom Wrap**: Selecting down from last item goes to first item
- **Page Boundaries**: Selection automatically handles page transitions
- **Smooth Navigation**: Page changes maintain relative position when possible

## Input Handling

- **`virtual void loop()`** - Main loop processing for menu screen updates (override for custom processing)
- **`Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override`** - Handle user input actions and navigate accordingly

The `actionTaken()` method processes user input for menu navigation including:

- Up/Down: Navigate between menu items with wraparound
- Select, the joystick press, Left or Right: Activate selected menu item
- Menu: Go to the screen set with [`setBackScreen()`](ContentScreen.md#back-navigation). When none is set, `_getSelectedMenuItemScreen(-1)` decides

### Footer Hints

Unless the sketch sets its own labels with `setButtonItems()`, the footer shows the control hints of [`UIHints.h`](../Code-Structure.md#ui-hints-uihintsh) for the items as they are at that moment:

| Hint         | Shown when                                                                 |
| ------------ | -------------------------------------------------------------------------- |
| `[M] Back`   | A back screen is set with `setBackScreen()`                                |
| `[^v] Move`  | An item other than the selected one can be selected                        |
| `[S] Select` | The selected item is enabled                                               |

An empty menu without a back screen therefore shows no hint. A menu whose `_getSelectedMenuItemScreen(-1)` handles the menu button itself is not known to the library: it sets its own labels. On a display narrower than 264 pixels the hints are compact (`[M]Back`), and a small display has no footer. Labels set with `setButtonItems()` or cleared with `clearButtonItems()` are shown as they are and never replaced by hints.

## Navigation System

### Selection Control

Navigation is handled automatically by the base class:

- **UP**: Move to the previous enabled item (wraps to the last one)
- **DOWN**: Move to the next enabled item (wraps to the first one)
- **SELECT, the joystick press, LEFT or RIGHT**: Activate the selected item
- **MENU**: Go to the screen set with [`setBackScreen()`](ContentScreen.md#back-navigation); when none is set, `_getSelectedMenuItemScreen(-1)` decides

UP, DOWN, LEFT and RIGHT are the direction buttons or the joystick. A direction that is held repeats.

No control jumps a page. The shield has no page keys, and Left and Right activate the selected item; Up and Down take the selection through the pages one item at a time. Where the menu is longer than a page, the header shows how far it has come: see [Position in the Header](#position-in-the-header).

### Selection Wrapping

- **Top Wrap**: Selecting up from first item goes to last item
- **Bottom Wrap**: Selecting down from last item goes to first item
- **Page Boundaries**: Selection automatically handles page transitions
- **Smooth Navigation**: Page changes maintain relative position when possible

## Pagination

### Automatic Page Calculation

Pagination is handled automatically by the MenuScreen system:

- **Automatic**: Pages change automatically when selection moves beyond page boundaries
- **Efficient**: Only displays items for current page
- **Adaptive**: Page size adjusts to available content area height
- **Position**: A menu that is longer than one page shows where the selection stands, as `n/N`, in the header

**Pagination Example** (ten items, four rows to a page):

```
Game Menu   1/10   Game Menu   5/10   Game Menu  10/10
----------------   ----------------   ----------------
> New Game         > Options            Credits
  Load Game          Graphics         > Exit
  Quick Start        Audio
  Tutorial           Controls
```

### Position in the Header

A menu with more items than one page holds shows the selected item and the number of items at the right end of the header, for example `10/20`. It is there on every panel, color or monochrome, 128x64 included, and follows the selection. A menu that fits one page shows no position: its header is the title alone, as it is for every other screen.

- **Counted by item**: `n` is the place of the selected item in the list and `N` the number of items given to `setMenuItems()`. Items are counted as the list has them, so an item without text and an item that cannot be selected count as well, and `n` is the index a subclass sees plus one. An item rather than a page is counted because it says exactly where the selection is, changes with every press, and reads the same on every display; a page count would stand still for a page and differ from panel to panel
- **Per display**: each display pages the menu for the rows it has: 5 on 128x64, 14 on 128x160, 6 on 240x240 and 320x240, 9 on 480x320. With a 320x240 panel and a 128x64 OLED attached, a menu of six items shows `3/6` on the OLED and no position on the panel, which holds all six
- **Room beside the title**: the header keeps room for the longest position the menu has, `N/N`, so neither it nor the title moves while the selection does. A title that is clear of that room stays centered in the header. A longer one is centered in what is left, at the largest text size at which it fits there, and cut with `...` only when it does not fit at size 1; it is never drawn over
- **Text size**: size 1 on small displays; size 2 on the others, whatever size the title has beside it
- **Refresh**: when the selection moves, the rows and the position are drawn again and reach the display in one push; the title is not redrawn. A header whose position has not changed is left alone, and so is the header of a display that shows none. A list of another length redraws the header once, with its title
- **Errors**: while an error message stands in place of the menu, no position is shown

`FileBrowser` is a `MenuScreen`, so a folder with more entries than a page shows the position as well. A subclass that wants no position, or another one, overrides `_getListPosition()`.

On displays that leave 5 pixels or more below the last row, three dots there say that a further page follows. The 128x64 panels have no room for them, and no page announces the one before it; the position in the header is the cue that is always there.

## Protected Methods

### Abstract Methods

- **`virtual Screen* _getSelectedMenuItemScreen(int index) = 0`** - Abstract method to get the screen for a selected menu item

**Must be implemented** by derived classes to define what happens when a menu item is selected. Return nullptr to stay on current screen.

> **Ownership**: the returned pointer is handed to `M1Shield.setScreen()`, which
> takes ownership of it and `delete`s the outgoing screen - including the menu
> that returned it. Return a freshly constructed screen (`return new
> SettingsScreen();`). Never return a screen cached as a member and deleted in
> the menu's destructor: activating it destroys the menu, whose destructor then
> deletes the screen that is now active.

### Optional Override Methods

- **`virtual const char* _getMenuItemConfigValue(uint8_t index)`** - Get configuration value string for a menu item
- **`virtual const __FlashStringHelper* _getMenuItemConfigValueF(uint8_t index)`** - Get configuration value FlashString for a menu item
- **`virtual bool _isMenuItemEnabled(uint8_t index) const`** - Check if a menu item is enabled/selectable

### Protected Utility Methods

- **`void _drawContent()`** - Draw the menu content area with paginated item list
- **`ListPosition _getListPosition() const override`** - Where the selection stands in the menu, for the header: the index of the selected item, the number of items, and the rows a page holds on the display being drawn. See [Position in the Header](#position-in-the-header) and [`ContentScreen`](ContentScreen.md#listposition-_getlistposition-const)
- **`void _setSelectedMenuItemIndex(uint8_t index)`** - Set the currently selected menu item by index
- **`uint8_t _getSelectedMenuItemIndex() const`** - Get the index of the currently selected menu item
- **`UIHintSet _getMenuHints() const`** - Get the control hints for the items as they are now: back, move and the hint for activating the selected item
- **`void _setActivateHint(UIHint hint)`** - Set the hint the footer shows for activating the selected item. `UI_HINT_SELECT` unless set; `FileBrowser` sets `UI_HINT_OPEN`
- **`void _freeMenuItems()`** - Free the menu items and reset the selection without redrawing, for a subclass that needs their memory before it sets new ones. `clearMenuItems()` does the same and redraws
- **`uint8_t _getStoredMenuItemCount() const`** - Get the number of menu items that hold text. `setMenuItems()` keeps an item it has no memory to copy as an empty row that cannot be selected, and keeps no item when it cannot allocate the list. A subclass that set every item with a text compares this with the number it set to find out whether all of them arrived

### Menu Configuration

```cpp
void setMenuItems(const char** items, uint8_t count)  // Set menu items
void setTitle(const char* title)                      // Set menu title
void setButtonItems(const char** buttons, uint8_t count)  // Set footer buttons
```

### Configuration Values (Optional)

```cpp
virtual const char* _getMenuItemConfigValue(int index)  // Get config value for menu item
```

**Optional override** to display configuration values right-aligned on each menu row:

```cpp
class SettingsMenu : public MenuScreen {
private:
    bool _soundEnabled = true;
    uint8_t _difficulty = 2;
    char _timeoutBuffer[8];

protected:
    const char* _getMenuItemConfigValue(int index) override {
        switch(index) {
            case 0: return _soundEnabled ? "On" : "Off";        // Boolean setting
            case 1: return _difficulty == 0 ? "Easy" :
                          _difficulty == 1 ? "Normal" : "Hard"; // Enum setting
            case 2:
                snprintf(_timeoutBuffer, sizeof(_timeoutBuffer), "%ds", _timeout);
                return _timeoutBuffer;                          // Numeric value
            default: return nullptr;                           // No config value
        }
    }
};
```

### FlashString Configuration Values (Optional)

```cpp
virtual const __FlashStringHelper* _getMenuItemConfigValueF(int index)  // Get flash config value for menu item
```

**Optional override** to display memory-efficient configuration values using FlashString (F() macro). Takes precedence over `_getMenuItemConfigValue()` if both are implemented:

```cpp
class SettingsMenu : public MenuScreen {
private:
    bool _soundEnabled = true;
    uint8_t _displayMode = 0;
    bool _autoSave = true;

protected:
    const __FlashStringHelper* _getMenuItemConfigValueF(int index) override {
        switch(index) {
            case 0: return _soundEnabled ? F("On") : F("Off");           // Boolean setting with flash storage
            case 1: return _displayMode == 0 ? F("LCD") :                // Enum with flash strings
                          _displayMode == 1 ? F("OLED") : F("CRT");
            case 2: return _autoSave ? F("Enabled") : F("Disabled");     // Status with flash storage
            case 3: return F("Default");                                 // Static value in flash
            default: return nullptr;                                     // No config value
        }
    }
};
```

**FlashString Benefits:**

- **Memory Efficient**: Configuration text stored in flash memory instead of RAM
- **Static Values**: Perfect for fixed configuration options that don't change
- **Priority**: FlashString version takes precedence over regular string version
- **Automatic Fallback**: System falls back to `_getMenuItemConfigValue()` if FlashString version returns nullptr

## Visual Design

### Menu Appearance

- **Selection Highlight**: Currently selected item is visually highlighted
- **Alternating Rows**: Subtle background alternation for readability
- **Consistent Spacing**: Uniform spacing between menu items
- **Position**: `n/N` at the right end of the header when the menu is longer than one page
- **Scroll Hints**: Three dots below the list when a further page follows, on displays with room for them

### Color Scheme

- **Selected Item**: Highlighted background with contrasting text
- **Normal Items**: Standard text color on transparent background
- **Alternating Rows**: Subtle background color variation
- **Position**: In the color of the title, on the header background

## Implementation Pattern

### Standard Menu Implementation

```cpp
class SettingsMenu : public MenuScreen {
private:
    // Optional: Store menu-specific state
    bool _soundEnabled;
    uint8_t _difficulty;

public:
    SettingsMenu() {
        // Configure menu items
        const char* items[] = {
            "Display Settings",
            "Audio Settings",
            "Input Settings",
            "Game Difficulty",
            "Reset to Defaults",
            "Back to Main Menu"
        };
        setMenuItems(items, 6);

        // Configure layout
        setTitle("Settings");

        const char* buttons[] = {"[M] Exit", "Select >"};`
        setButtonItems(buttons, 2);

        // Initialize state
        _soundEnabled = true;
        _difficulty = 2;
    }

protected:
    Screen* _getSelectedMenuItemScreen(int index) override {
        switch(index) {
            case 0: return new DisplaySettingsScreen();
            case 1: return new AudioSettingsScreen();
            case 2: return new InputSettingsScreen();
            case 3: return new DifficultySettingsScreen();
            case 4:
                resetToDefaults();
                return nullptr;  // Stay on menu
            case 5: return previousScreen;  // Back to main menu
        }
        return nullptr;
    }

    const char* _getMenuItemConfigValue(int index) override {
        switch(index) {
            case 1: return _soundEnabled ? "On" : "Off";        // Audio Settings
            case 3: return _difficulty == 0 ? "Easy" :
                          _difficulty == 1 ? "Normal" : "Hard"; // Game Difficulty
            default: return nullptr;                           // No config for other items
        }
    }

private:
    void resetToDefaults() {
        _soundEnabled = true;
        _difficulty = 2;
        // Update settings...
    }
};
```

### Enabled/Disabled Items (Optional)

**Optional override** to control which menu items are enabled or disabled:

```cpp
virtual bool _isMenuItemEnabled(int index) { return true; }
```

- **Default**: All items enabled (returns `true`)
- **Visual**: Disabled items are grayed out with reduced contrast
- **Navigation**: Selection automatically skips over disabled items
- **Auto-adjustment**: If current selection becomes disabled, moves to next enabled item

**Visual Appearance:**

- **Enabled Items**: Normal colors with selection highlighting
- **Disabled Items**: Grayed out colors, cannot be selected
- **Selection**: Only enabled items can be highlighted and selected

**Example - Conditional Menu Items:**

```cpp
class GameMenu : public MenuScreen {
private:
    bool _gameInProgress;
    bool _hasSaveFile;

public:
    GameMenu() {
        const char* items[] = {
            "New Game",
            "Continue Game",
            "Load Game",
            "Settings",
            "Exit"
        };
        setMenuItems(items, 5);
        setTitle("Main Menu");

        // Check game state
        _gameInProgress = checkGameState();
        _hasSaveFile = checkSaveFile();
    }

protected:
    Screen* _getSelectedMenuItemScreen(int index) override {
        switch(index) {
            case 0: return new NewGameScreen();
            case 1: return new ContinueGameScreen();
            case 2: return new LoadGameScreen();
            case 3: return new SettingsScreen();
            case 4: return nullptr; // Exit
        }
        return nullptr;
    }

    bool _isMenuItemEnabled(int index) override {
        switch(index) {
            case 0: return true;                    // New Game - always enabled
            case 1: return _gameInProgress;         // Continue - only if game active
            case 2: return _hasSaveFile;           // Load - only if save exists
            case 3: return true;                    // Settings - always enabled
            case 4: return true;                    // Exit - always enabled
            default: return true;
        }
    }

private:
    bool checkGameState() {
        // Check if game is currently in progress
        return false; // Implementation specific
    }

    bool checkSaveFile() {
        // Check if save file exists
        return true; // Implementation specific
    }
};
```

### Dynamic Menu Generation

```cpp
class FileMenu : public MenuScreen {
private:
    std::vector<String> _fileList;

public:
    FileMenu() {
        loadFileList();
        updateMenuItems();
        setTitle("Select File");
    }

private:
    void loadFileList() {
        // Load files from storage
        _fileList.clear();
        _fileList.push_back("game1.save");
        _fileList.push_back("game2.save");
        _fileList.push_back("game3.save");
    }

    void updateMenuItems() {
        // Convert vector to const char* array
        const char** items = new const char*[_fileList.size()];
        for (size_t i = 0; i < _fileList.size(); i++) {
            items[i] = _fileList[i].c_str();
        }

        setMenuItems(items, _fileList.size());
        delete[] items;  // MenuScreen made copies
    }

protected:
    Screen* _getSelectedMenuItemScreen(int index) override {
        if (index < _fileList.size()) {
            return new GameScreen(_fileList[index]);
        }
        return nullptr;
    }
};
```

## Memory Management

### Automatic Memory Handling

- **String Duplication**: All menu item strings are duplicated internally
- **Automatic Cleanup**: Memory freed when menu is destroyed or items change
- **Safe References**: Original string arrays can be freed after `setMenuItems()`
- **Dynamic Sizing**: Memory allocated based on actual menu size

### Screen Ownership

`M1Shield.setScreen()` takes ownership of the screen it is given and deletes the
previous one. Because a menu is itself the previous screen when one of its items
is activated, a menu must not own the screens it returns:

```cpp
// Correct - the shield owns it from here on
Screen* _getSelectedMenuItemScreen(int index) override {
    return new SettingsScreen();
}
```

Keep any state that must outlive a child screen in the menu itself, not in a
cached child-screen instance.

### Memory Considerations

- **Per-Item Overhead**: Each menu item requires strlen + 1 bytes
- **Page Calculation**: Minimal overhead for pagination calculations
- **Selection State**: Single byte for current selection index
- **Total Usage**: Approximately (total string length + item count + 16) bytes

## Notes

- **Abstract Class**: Cannot be instantiated directly - must be subclassed
- **Automatic Input**: Navigation input handled automatically by base class
- **Memory Efficient**: Only allocates memory for actual menu items
- **Display Adaptive**: Automatically adjusts to different screen sizes
- **Thread Safety**: Designed for single-threaded Arduino main loop usage
- **Consistent Behavior**: All MenuScreen instances share the same navigation model

## Example

```cpp
#include <MenuScreen.h>
#include "GameScreen.h"
#include <SettingsScreen.h>

class MainMenu : public MenuScreen {
private:
    // State that must outlive a child screen lives here, not in a cached
    // child-screen instance - setScreen() deletes this menu when one is opened.
    bool _hasSavedGame;

public:
    MainMenu() : _hasSavedGame(false) {
        // Configure menu
        const char* items[] = {
            "New Game",
            "Continue Game",
            "Settings",
            "High Scores",
            "About",
            "Exit"
        };
        setMenuItems(items, 6);

        setTitle("Main Menu");

        const char* buttons[] = {"Select", "Exit"};
        setButtonItems(buttons, 2);
    }

protected:
    Screen* _getSelectedMenuItemScreen(int index) override {
        switch(index) {
            case 0:  // New Game
                return new GameScreen(GameScreen::NEW_GAME);

            case 1:  // Continue Game
                if (_hasSavedGame) {
                    return new GameScreen(GameScreen::CONTINUE);
                } else {
                    // Show message: "No saved game"
                    return nullptr;  // Stay on menu
                }

            case 2:  // Settings
                return new SettingsScreen();

            case 3:  // High Scores
                return new HighScoreScreen();

            case 4:  // About
                return new AboutScreen();

            case 5:  // Exit
                // Handle exit logic
                return nullptr;
        }
        return nullptr;
    }

public:
    // Override actionTaken to handle exit
    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        // Let parent handle navigation first
        Screen* result = MenuScreen::actionTaken(action, offsetX, offsetY);

        // Handle exit button
        if ((action & BUTTON_RIGHT) && _getSelectedMenuItemIndex() == 5) {
            // Exit application
            M1Shield.setLEDColor(COLOR_RED);
            Serial.println("Exiting application...");
            // Could return nullptr or shutdown screen
        }

        return result;
    }
};

// Usage
void setup() {
    M1Shield.begin(displayProvider);

    MainMenu* menu = new MainMenu();
    M1Shield.setScreen(menu);
}

void loop() {
    M1Shield.loop();
}
```

## FlashString Example

This example demonstrates memory-efficient menu creation using FlashString (F() macro):

```cpp
#include <MenuScreen.h>

class FlashStringMenu : public MenuScreen {
private:
    // Menu-owned state; child screens are constructed on demand because
    // setScreen() deletes this menu when one is opened.
    bool _hasSavedGame;

public:
    FlashStringMenu() : _hasSavedGame(false) {
        // Configure menu using FlashString - saves significant RAM
        static const __FlashStringHelper* flashMenuItems[] = {
            F("New Game"),         // Stored in flash memory
            F("Continue Game"),    // Not consuming precious RAM
            F("Settings"),
            F("High Scores"),
            F("Credits"),
            F("Exit")
        };
        setMenuItemsF(flashMenuItems, 6);  // Memory-efficient menu setup

        // Title using FlashString
        setTitleF(F("Main Menu"));

        // Footer buttons using FlashString
        static const __FlashStringHelper* flashButtons[] = {
            F("Select"),
            F("Exit")
        };
        setButtonItemsF(flashButtons, 2);
    }

protected:
    Screen* _getSelectedMenuItemScreen(int index) override {
        switch(index) {
            case 0:  // New Game
                return new GameScreen(GameScreen::NEW_GAME);

            case 1:  // Continue Game
                if (_hasSavedGame) {
                    return new GameScreen(GameScreen::CONTINUE);
                } else {
                    // Could show "No saved game" message
                    return nullptr;
                }

            case 2:  // Settings
                return new SettingsScreen();

            case 3:  // High Scores
                return new HighScoreScreen();

            case 4:  // Credits
                return new CreditsScreen();

            case 5:  // Exit
                // Handle application exit
                return nullptr;
        }
        return nullptr;
    }

    // Dynamic menu updates using FlashString
    void updateMenuForGameState() {
        if (_hasSavedGame) {
            // Show continue option
            static const __FlashStringHelper* gameMenuItems[] = {
                F("New Game"),
                F("Continue Game"),  // Available
                F("Settings"),
                F("Exit")
            };
            setMenuItemsF(gameMenuItems, 4);
        } else {
            // Hide continue option
            static const __FlashStringHelper* noGameItems[] = {
                F("New Game"),
                F("Settings"),
                F("Exit")
            };
            setMenuItemsF(noGameItems, 3);
        }
    }
};
```

**FlashString Benefits:**

- **RAM Conservation**: Menu text stored in flash memory instead of scarce RAM
- **Static Efficiency**: Perfect for fixed menu items that don't change
- **Easy Conversion**: Simple replacement of regular strings with F() macro
- **Same Functionality**: Identical behavior to regular string methods
