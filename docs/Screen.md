# Screen Class

The `Screen` class provides the foundational interface for all user interface screens in the TRS-80 Model I library. It implements a standard lifecycle pattern with activation states, input handling, and rendering management for building complex multi-screen applications.

## Table of Contents

- [Constructor](#constructor)
- [Lifecycle Management](#lifecycle-management)
- [Title Management](#title-management)
- [Input Handling](#input-handling)
- [Action Enumeration](#action-enumeration)
- [Screen Navigation](#screen-navigation)
- [Abstract Methods](#abstract-methods)
- [State Management](#state-management)
- [Implementation Pattern](#implementation-pattern)
- [Memory Management](#memory-management)
- [Notes](#notes)
- [Example](#example)

## Constructor

```cpp
Screen()
```

Creates a new `Screen` instance in inactive state. The screen must be activated using `open()` before it can process input or render content.

> **Note**: This is an abstract class - cannot be instantiated directly

## Lifecycle Management

### Screen States

Screens follow a defined lifecycle:

1. **Inactive**: Screen created but not active
2. **Active**: Screen opened and processing input/updates
3. **Closed**: Screen deactivated and cleaned up

### Lifecycle Methods

```cpp
virtual bool open()          // Activate screen and perform setup
virtual void close()         // Deactivate screen and cleanup
bool isActive()              // Check if screen is currently active
void refresh()               // Force complete screen redraw
```

**Lifecycle Example:**

```cpp
Screen* myScreen = new MyScreen();

// Screen starts inactive
assert(!myScreen->isActive());

// Activate the screen
if (myScreen->open()) {
    // Screen is now active and ready
    assert(myScreen->isActive());

    // Process the screen
    myScreen->loop();

    // Deactivate when done
    myScreen->close();
    assert(!myScreen->isActive());
}
```

## Title Management

Every screen can have an optional title/name for identification and debugging purposes. The title system supports the standard three string formats used throughout the library.

### Title Methods

```cpp
void setTitle(const char* title)                    // Set title from C-string
void setTitle(String title)                         // Set title from Arduino String
void setTitleF(const __FlashStringHelper* title)    // Set title from FlashString (F() macro)
void clearTitle()                                   // Clear current title and free memory
const char* getTitle() const                        // Get current title (may return nullptr)
```

### String Function Patterns

All title functions follow the library's consistent string API:

| **Function Type** | **C-String** | **Arduino String** | **FlashString** |
|---|---|---|---|
| **Title** | `setTitle("Text")` | `setTitle(String("Text"))` | `setTitleF(F("Text"))` |

### Usage Examples

```cpp
// Set title for debugging/logging
MyScreen::MyScreen() {
    setTitle("Settings Menu");          // Static title
    // or
    setTitleF(F("Settings Menu"));      // Memory-efficient FlashString
}

// Dynamic titles
void updateTitle(const String& userName) {
    setTitle("Welcome " + userName);    // Dynamic content
}

// Clear title
clearTitle();                           // Frees memory, sets to nullptr

// Check if title exists
const char* title = getTitle();
if (title) {
    Serial.println(title);              // Safe to use
}
```

### Memory Management

- **Automatic**: Memory is automatically allocated and freed
- **Copy**: Title text is copied into internal buffer
- **Cleanup**: Title memory is freed in destructor or when `clearTitle()` is called
- **FlashString**: Temporary buffer created during `setTitleF()` calls

### Display Behavior

- **Base Screen**: Title is stored but not displayed (for debugging/logging only)
- **ContentScreen**: Title is displayed in the header area when set
- **Custom Screens**: Can access title via `getTitle()` for custom display handling

## Input Handling

### Input Processing

```cpp
virtual Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) = 0
```

**Pure virtual method** that handles all user input and determines navigation:

- **action**: Bit flags indicating which inputs are active
- **offsetX**: Horizontal offset for touch/pointer input (0-based)
- **offsetY**: Vertical offset for touch/pointer input (0-based)
- **Returns**: Screen pointer for navigation (nullptr = stay on current screen)

**Repeated actions:** `actionTaken()` is called when a button is pressed or the joystick is moved into a direction. While Up, Down, Left or Right stays down, or the joystick stays in a direction, it is called again with the same action: 400 ms after the first call and then every 120 ms until the input is let go. A repeat looks exactly like a press, so a held Down scrolls a list, and an action that must happen once per press belongs on Menu, Select or the joystick button, which are sent once. An input that is still held when a screen opens is not sent to that screen until it has been let go and pressed again. See [M1Shield](M1Shield.md#button-input) for the timings.

### Input Detection

Use bitwise operations to check for input combinations:

```cpp
Screen* MyScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) {
    // Check for specific button
    if (action & BUTTON_MENU) {
        return &mainMenu;  // Navigate to main menu
    }

    // Check for any directional input
    if (action & (UP_ANY | DOWN_ANY | LEFT_ANY | RIGHT_ANY)) {
        handleMovement(action);
        return nullptr;  // Stay on current screen
    }

    // Check for multiple simultaneous inputs
    if (action & (BUTTON_MENU | BUTTON_UP)) {
        switchMode();
        return nullptr;
    }

    return nullptr;  // No action taken
}
```

## Action Enumeration

### Individual Actions

**Joystick Directions (1-128):**

- `JOYSTICK_LEFT` - Joystick moved left
- `JOYSTICK_RIGHT` - Joystick moved right
- `JOYSTICK_UP` - Joystick moved up
- `JOYSTICK_DOWN` - Joystick moved down
- `JOYSTICK_UP_LEFT` - Diagonal up-left
- `JOYSTICK_UP_RIGHT` - Diagonal up-right
- `JOYSTICK_DOWN_LEFT` - Diagonal down-left
- `JOYSTICK_DOWN_RIGHT` - Diagonal down-right

**Button Presses (256-8192):**

- `BUTTON_MENU` - Menu button pressed
- `BUTTON_LEFT` - Left directional button
- `BUTTON_RIGHT` - Right directional button
- `BUTTON_UP` - Up directional button
- `BUTTON_DOWN` - Down directional button
- `BUTTON_JOYSTICK` - Joystick center button

### Convenience Masks

**Input Groups:**

- `JOYSTICK_ANY` - Any joystick movement
- `BUTTON_ANY` - Any button press
- `BUTTON_DIRECTIONAL` - Any directional button (excludes menu/joystick)

**Directional Combinations:**

- `LEFT_ANY` - Any leftward input (joystick + button)
- `RIGHT_ANY` - Any rightward input (joystick + button)
- `UP_ANY` - Any upward input (joystick + button)
- `DOWN_ANY` - Any downward input (joystick + button)

### Input Examples

```cpp
// Check for any left movement
if (action & LEFT_ANY) {
    moveLeft();
}

// Check for specific button combination
if (action & (BUTTON_MENU | BUTTON_UP)) {
    openSettings();
}

// Check for any input at all
if (action != NONE) {
    lastInputTime = millis();
}

// Check for joystick vs button input
if (action & JOYSTICK_ANY) {
    handleAnalogInput();
} else if (action & BUTTON_ANY) {
    handleDigitalInput();
}
```

## Screen Navigation

### Navigation Return Values

The `actionTaken()` method return value controls screen transitions:

- **`nullptr`**: Stay on current screen
- **`Screen*`**: Navigate to specified screen
- **`this`**: Explicitly stay on current screen (same as nullptr)

The switch happens once `actionTaken()` has returned: the current screen is closed and deleted, then the new one is opened. `M1Shield.setScreen()` called from inside a screen waits in the same way, so a screen is never deleted while one of its own methods is running; see [M1Shield](M1Shield.md#screen-management). A screen whose `open()` returns `false` stays the current screen and keeps receiving input.

### Navigation Patterns

```cpp
// Return to previous screen
if (action & BUTTON_MENU) {
    return previousScreen;
}

// Navigate to new screen
if (action & BUTTON_RIGHT) {
    return new SettingsScreen();
}

// Conditional navigation
if (action & BUTTON_LEFT) {
    if (hasUnsavedChanges()) {
        return new SaveConfirmScreen();
    } else {
        return previousScreen;
    }
}

// Stay on current screen
return nullptr;
```

## Abstract Methods

### Required Implementations

Derived classes must implement these pure virtual methods:

```cpp
virtual void _drawScreen() = 0      // Initial screen rendering
virtual void loop() = 0             // Main update loop
virtual Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) = 0  // Input handling
```

### Method Responsibilities

- **`_drawScreen()`**: Handle initial setup and full screen rendering
- **`loop()`**: Process ongoing updates, animations, and time-based logic
- **`actionTaken()`**: Process input and return navigation result

## Display Adaptation

### Adaptive Screen Layouts

The Screen class provides the `isSmallDisplay()` method to help create adaptive layouts that work well on both large TFT displays and smaller OLED displays.

```cpp
bool isSmallDisplay() const
```

**Returns**: `true` if display height <= 128 pixels (typically OLED), `false` for larger displays

### Usage Examples

```cpp
class AdaptiveScreen : public Screen {
protected:
    void _drawScreen() override {
        Adafruit_GFX& gfx = M1Shield.getGFX();

        if (isSmallDisplay()) {
            // Compact layout for OLED displays (128x64)
            gfx.setTextSize(1);
            gfx.setCursor(0, 0);
            gfx.print("Compact Title");

            gfx.setCursor(0, 20);
            gfx.print("Brief info");
        } else {
            // Full layout for larger TFT displays (320x240+)
            gfx.setTextSize(3);
            gfx.setCursor(10, 10);
            gfx.print("Full Title");

            gfx.setTextSize(2);
            gfx.setCursor(10, 50);
            gfx.print("Detailed information");
            gfx.setCursor(10, 80);
            gfx.print("Additional content");
        }
    }
};
```

### Recommended Adaptations

| Display Type | Size     | Text Size | Layout Style                 |
| ------------ | -------- | --------- | ---------------------------- |
| OLED         | 128x64   | 1         | Minimal, essential info only |
| Small TFT    | 160x128  | 1-2       | Compact but readable         |
| Medium TFT   | 320x240  | 2-3       | Standard layout              |
| Large TFT    | 480x320+ | 2-4       | Rich, detailed layout        |

### Display Updates for OLED Compatibility

**IMPORTANT**: When implementing custom drawing operations in your screen classes, you must call `M1Shield.display()` after drawing operations to ensure OLED displays (SSD1306, SH1106) update properly.

The base `Screen` class automatically calls `M1Shield.display()` in:

- `open()`: After calling `_drawScreen()`
- `refresh()`: After calling `_drawScreen()`

**Your screen implementations should call `M1Shield.display()` after:**

- Drawing operations in `_drawScreen()`
- Custom drawing in `loop()`
- Drawing operations in response to input in `actionTaken()`

```cpp
// Example: Custom screen with proper display updates
class CustomScreen : public Screen {
protected:
    void _drawScreen() override {
        Adafruit_GFX& gfx = M1Shield.getGFX();

        // Perform drawing operations
        gfx.fillScreen(M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setCursor(10, 10);
        gfx.print("Custom Screen");

        // Not needed here - base Screen::open() calls M1Shield.display()
        // But required if you call _drawScreen() manually
    }

public:
    void loop() override {
        // Check for updates that require redrawing
        if (dataChanged) {
            Adafruit_GFX& gfx = M1Shield.getGFX();
            gfx.fillRect(10, 50, 200, 20, M1Shield.convertColor(0x0000));
            gfx.setCursor(10, 50);
            gfx.print("Updated data");

            // REQUIRED: Push changes to OLED displays
            M1Shield.display();

            dataChanged = false;
        }
    }

    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_RIGHT) {
            // Update display in response to input
            Adafruit_GFX& gfx = M1Shield.getGFX();
            gfx.fillRect(10, 100, 100, 20, M1Shield.convertColor(0xFFE0));
            gfx.setTextColor(M1Shield.convertColor(0x0000));
            gfx.setCursor(10, 100);
            gfx.print("Button pressed");

            // REQUIRED: Push changes to OLED displays
            M1Shield.display();
        }
        return nullptr;
    }
};
```

**Note**: TFT displays update immediately during drawing operations, so `M1Shield.display()` has no effect but is safe to call.

## State Management

### Activation State

```cpp
bool isActive()              // Check if screen is active
```

### Manual Control

```cpp
void refresh()               // Force complete redraw
```

**When to use refresh():**

- Display corruption detected
- External changes to display state
- Major screen state changes requiring full redraw
- Switching between screens with different layouts

## Implementation Pattern

### Basic Screen Implementation

```cpp
class GameScreen : public Screen {
private:
    int _score;
    int _lives;
    bool _gameOver;

protected:
    void _drawScreen() override {
        // Initial setup - called when screen opens
        M1Shield.clearScreen();
        drawGameBoard();
        drawUI();
    }

public:
    GameScreen() : _score(0), _lives(3), _gameOver(false) {
        // Constructor - screen is inactive
    }

    void loop() override {
        // Called every frame while active
        if (!_gameOver) {
            updateGame();
            updateAnimations();
            checkCollisions();
        }

        // Update display elements that change
        updateScore();
        updateLives();
    }

    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (_gameOver) {
            // Game over - any input returns to menu
            if (action != NONE) {
                return new MainMenuScreen();
            }
        } else {
            // Game active - handle player input
            if (action & LEFT_ANY) {
                movePlayerLeft();
            }
            if (action & RIGHT_ANY) {
                movePlayerRight();
            }
            if (action & BUTTON_JOYSTICK) {
                fireWeapon();
            }
            if (action & BUTTON_MENU) {
                return new PauseScreen();
            }
        }

        return nullptr;  // Stay on game screen
    }

private:
    void updateGame() {
        // Game logic updates
    }

    void drawGameBoard() {
        // Draw static game elements
    }

    void drawUI() {
        // Draw user interface elements
    }
};
```

### Screen with Multiple States

```cpp
class SettingsScreen : public Screen {
private:
    enum SettingsMode {
        DISPLAY_SETTINGS,
        AUDIO_SETTINGS,
        INPUT_SETTINGS
    } _currentMode;

    int _selectedOption;

protected:
    void _drawScreen() override {
        drawModeSelector();
        drawCurrentSettings();
    }

public:
    void loop() override {
        // Update blinking cursor or animations
        updateCursor();
    }

    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_MENU) {
            return previousScreen;  // Back to previous
        }

        if (action & LEFT_ANY) {
            switchToPreviousMode();
            refresh();  // Force redraw for mode change
        }

        if (action & RIGHT_ANY) {
            switchToNextMode();
            refresh();
        }

        if (action & UP_ANY) {
            _selectedOption--;
            if (_selectedOption < 0) _selectedOption = getMaxOptions() - 1;
        }

        if (action & DOWN_ANY) {
            _selectedOption++;
            if (_selectedOption >= getMaxOptions()) _selectedOption = 0;
        }

        return nullptr;
    }
};
```

## Memory Management

### Screen Lifecycle

- **Creation**: Screens typically created on demand
- **Management**: M1Shield automatically manages active screen
- **Cleanup**: Previous screens freed when navigating to new screens
- **Persistence**: Some screens may be kept in memory for quick access

### Copy Prevention

```cpp
Screen(const Screen&) = delete              // No copy constructor
Screen& operator=(const Screen&) = delete   // No copy assignment
```

Screens cannot be copied to prevent:

- Accidental state duplication
- Memory management issues
- Multiple active screen instances

## Notes

- **Single Active Screen**: Only one screen should be active at a time
- **Thread Safety**: Designed for single-threaded Arduino main loop usage
- **Memory Efficiency**: Screens freed automatically during navigation
- **Input Frequency**: `actionTaken()` called when a button is pressed or the joystick takes a direction, and again while a direction button or the joystick is held (see [Input Processing](#input-processing))
- **Loop Frequency**: `loop()` called every frame (typically 60Hz)
- **Rendering**: `_drawScreen()` called once when screen opens, `refresh()` for forced redraws

## Example

```cpp
#include <Screen.h>
#include <M1Shield.h>

class CounterScreen : public Screen {
private:
    int _counter;
    unsigned long _lastUpdate;

protected:
    void _drawScreen() override {
        // Initial screen setup
        Adafruit_GFX& gfx = M1Shield.getGFX();
        gfx.fillScreen(M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setTextSize(2);

        // Draw static elements
        gfx.setCursor(10, 10);
        gfx.print("Counter Demo");

        // Draw initial counter value
        drawCounter();
    }

public:
    CounterScreen() : _counter(0), _lastUpdate(0) {
        // Screen starts inactive
    }

    void loop() override {
        // Auto-increment every second
        if (millis() - _lastUpdate > 1000) {
            _counter++;
            drawCounter();
            _lastUpdate = millis();

            // Update LED color based on counter
            if (_counter % 2 == 0) {
                M1Shield.setLEDColor(COLOR_GREEN);
            } else {
                M1Shield.setLEDColor(COLOR_BLUE);
            }
        }
    }

    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        // Handle user input
        if (action & BUTTON_UP) {
            _counter++;
            drawCounter();
        }

        if (action & BUTTON_DOWN) {
            _counter--;
            drawCounter();
        }

        if (action & BUTTON_LEFT) {
            _counter = 0;
            drawCounter();
        }

        if (action & BUTTON_MENU) {
            // Exit to main menu
            return new MainMenuScreen();
        }

        // Stay on counter screen
        return nullptr;
    }

private:
    void drawCounter() {
        Adafruit_GFX& gfx = M1Shield.getGFX();

        // Clear counter area
        gfx.fillRect(10, 50, 200, 30, M1Shield.convertColor(0x0000));

        // Draw new counter value
        gfx.setCursor(10, 50);
        gfx.setTextColor(M1Shield.convertColor(0xFFE0));
        gfx.setTextSize(3);
        gfx.print("Count: ");
        gfx.print(_counter);
    }
};

// Usage
void setup() {
    M1Shield.begin();

    CounterScreen* counter = new CounterScreen();
    M1Shield.setScreen(counter);
}

void loop() {
    M1Shield.loop();
}
```

## Logging

```cpp
void setLogger(ILogger &logger);  // Attach a logger
ILogger *getLogger() const;       // The attached logger, or nullptr
```

A screen starts out with the logger `M1Shield` has when the screen is
constructed, so call `M1Shield.setLogger()` before creating screens: what their
constructors log is then kept. A screen that still has no logger when it is
passed to `M1Shield.setScreen()` is given the one of `M1Shield` there.

With no logger attached, diagnostics are discarded silently -- this is the
first thing to set up when something is not behaving. Any `ILogger` works:
`SerialLogger`, `SDCardLogger`, `LoggerScreen`, or a `CompositeLogger` fanning
out to several at once.

```cpp
SerialLogger logger;

void setup() {
    Serial.begin(115200);
    M1Shield.setLogger(logger);
}
```
