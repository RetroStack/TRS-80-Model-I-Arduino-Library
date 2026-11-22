# ButtonScreen Class

The `ButtonScreen` class provides a horizontal button interface that displays button items in an expanded footer area instead of the traditional vertical layout. This class inherits from `ContentScreen` and implements the same interface patterns as `MenuScreen` but with horizontal navigation.

## Overview

- **Base Class**: `ContentScreen`
- **Navigation**: Horizontal (left/right) with scrolling view window
- **Display Area**: Expanded footer (2 rows of text)
- **Max Visible Items**: One for every 100 pixels of display width, and at least one: 1 on a 128-pixel panel, 2 on 240 pixels, 3 on 320, 4 on 480
- **Scrolling**: One-by-one item shifting when moving beyond visible area
- **Buttons Beyond the Bar**: A mark at each end of the bar that more buttons lie beyond; on a bar of one button also its place among them, as `n/N`
- **Button Items**: Reuses ContentScreen's button items system (since buttons aren't visible in footer mode)
- **Features**: Config values, enabled/disabled items, truncated text handling

## Key Features

### Horizontal Layout

- Button items are displayed horizontally in a 2-row expanded footer
- First row: Button item text (button-style labels)
- Second row: Configuration values (if provided)
- As many items are visible at once as the display is hundreds of pixels wide, and at least one

### Intelligent Scrolling

- When moving beyond visible area, items shift one position
- Smooth horizontal scrolling maintains focus on selected item
- View window automatically adjusts to keep selection visible

### Intelligent Button Item Reuse

- Reuses ContentScreen's existing button items system instead of creating duplicate functionality
- Since footer displays the horizontal buttons, normal button items aren't visible anyway
- Efficient memory usage by avoiding duplicate storage systems

### Configuration Support

- Supports both string and FlashString configuration values
- Config values displayed below button items in second row
- Automatic text truncation for both button items and config values

## Constructor

```cpp
ButtonScreen();
```

Creates a horizontal button screen with:

- Default empty button items list
- Selection at index 0
- View window starting at index 0

## Public Methods

### Button Item Management (Inherited from ContentScreen)

```cpp
void setButtonItems(const char **buttonItems, uint8_t buttonItemCount);
void setButtonItemsF(const __FlashStringHelper **buttonItems, uint8_t buttonItemCount);
void clearButtonItems();
```

Set horizontal button items using ContentScreen's button items system. The ButtonScreen displays these horizontally in the expanded footer instead of as traditional footer buttons.

The footer holds the buttons themselves, so a ButtonScreen shows no control hints there.

The buttons can be replaced while the screen is open. The selection keeps its position when a button is still there, so labels can change under it, and moves to the last button when the list became shorter. With no buttons the footer is empty and nothing is selected or activated.

```cpp
void refreshButtons();
```

Refresh the horizontal menu display without full screen redraw. A notification is shown where the buttons are: while one is active it stays, and the buttons are drawn when it goes.

### Navigation and Input

```cpp
Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
```

Handle user input:

- **LEFT/RIGHT**: Navigate between button items horizontally. A notification that is showing is dismissed first, because it covers the buttons
- **UP, DOWN, SELECT or the joystick press**: Activate selected button item (if enabled)
- **MENU**: Go to the screen set with [`setBackScreen()`](ContentScreen.md#back-navigation). When none is set, `_getSelectedButtonItemScreen(-1)` decides

### Lifecycle

```cpp
bool open() override;
```

Open the screen with a button selected. A selection made before the screen opens is kept when that button is enabled; otherwise the next enabled button is selected, which for a new screen is the first enabled one. Returns `false` when the parent's `open()` does.

```cpp
void loop() override;
```

Main update loop that handles notification timeouts and other base functionality.

## Protected Methods (For Derived Classes)

### Abstract Methods (Must Implement)

```cpp
virtual Screen *_getSelectedMenuItemScreen(int index) = 0;
```

Return the screen to navigate to when button item is selected:

- `index >= 0`: Selected button item index
- `index == -1`: Exit/back navigation

### Optional Override Methods

```cpp
virtual const char *_getMenuItemConfigValue(uint8_t index);
virtual const __FlashStringHelper *_getMenuItemConfigValueF(uint8_t index);
virtual bool _isMenuItemEnabled(uint8_t index) const;
```

Provide configuration values and enable/disable functionality for button items (using same index as button items).

## Layout and Display

### Footer Dimensions

- **Normal Display**: 32 pixels height (2 rows × 16 pixels)
- **Small Display**: 20 pixels height (2 rows × 10 pixels)
- **Text Size**: Size 2 for normal, Size 1 for small displays

### Item Distribution

- Screen width divided evenly among the items the display has room for: one for every 100 pixels of width, and at least one
- Items are centered within their allocated width
- Vertical borders in dark gray (`0x4208`) separate items (normal display only)

| Display width | Buttons visible |
| ------------- | --------------- |
| up to 199 px (128x64, 128x160) | 1 |
| 200 to 299 px (240x240) | 2 |
| 300 to 399 px (320x240) | 3 |
| 400 to 499 px (480x320) | 4 |

Each display shows the buttons it has room for, around the selected one, so two displays of different widths show different parts of the same bar.

### Buttons Beyond the Bar

When there are more buttons than the bar shows, a small filled triangle at an end of the bar says that buttons lie beyond it: at the left edge while buttons come before the first one shown, at the right edge while buttons follow the last one shown. A mark goes when the bar has reached that end of the list, and a bar that shows every button has none.

- **Size**: 6 pixels wide and 11 high; 4 by 7 on small displays. It points out of the bar and is centered on its height
- **Color**: that of the label of the button it stands in, so it shows on the selected button as on the others, and on monochrome displays
- **Text**: the label and the config value of that button keep clear of the mark, and are cut a little earlier where they have to be

A bar with room for one button, as on a 128-pixel panel, would otherwise look like a single button. It also shows which of the buttons that is, as `n/N`, for example `3/6`, in the second row. A button with a config value shows the value there instead, and the marks alone say that there are more.

### Text Handling

- Automatic truncation with "..." when text exceeds item width
- Both menu text and config values are truncated independently
- Centered alignment within each item's allocated space

## Color Scheme

- **Normal Items**: Black background, white text
- **Selected Items**: Yellow background, black text
- **Disabled Items**: Dark gray background, light gray text
- **Config Values**: Light gray text, `0xC618` (unless selected)

## Usage Example

```cpp
class MyHorizontalButtons : public ButtonScreen {
public:
    MyHorizontalButtons() : ButtonScreen() {
        setTitleF(F("Horizontal Menu"));

        const char* items[] = {"Option 1", "Option 2", "Option 3", "Option 4", "Option 5"};
        setButtonItems(items, 5);
    }

protected:
    void _drawContent() override {
        auto& gfx = M1Shield.getGFX();

        uint16_t contentY = _getContentTop();
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setTextSize(1);

        gfx.setCursor(10, contentY + 10);
        gfx.print(F("Select an option below:"));
    }

    Screen* _getSelectedButtonItemScreen(int index) override {
        if (index == -1) {
            return nullptr; // Exit menu
        }

        // Handle specific button selections
        switch (index) {
            case 0: return new MyOption1Screen();
            case 1: return new MyOption2Screen();
            // ... etc
            default: return nullptr;
        }
    }

    const char* _getButtonItemConfigValue(uint8_t index) override {
        switch (index) {
            case 0: return "ON";
            case 1: return "OFF";
            case 2: return "AUTO";
            default: return nullptr;
        }
    }

    bool _isButtonItemEnabled(uint8_t index) const override {
        // Example: disable option 2
        return index != 1;
    }
};
```

## Navigation Behavior

### Horizontal Movement

1. **Right Arrow**: Move to next enabled item

   - If at rightmost visible item, scroll view right by one position
   - Wrap to beginning when reaching end of list

2. **Left Arrow**: Move to previous enabled item
   - If at leftmost visible item, scroll view left by one position
   - Wrap to end when reaching beginning of list

### View Window Management

The view window automatically adjusts to ensure the selected item remains visible:

- Moving past right edge shifts all items left
- Moving past left edge shifts all items right
- Window bounds are maintained within total item count

## Memory Management

- Button items are managed by ContentScreen's existing system
- No additional dynamic allocation for menu functionality
- Automatic cleanup through ContentScreen's destructor
- Efficient reuse of existing infrastructure

## Integration with ContentScreen

ButtonScreen efficiently reuses ContentScreen's button items system:

- Button items normally displayed in footer are repurposed for horizontal menu
- Since horizontal menu replaces footer entirely, no conflict occurs
- Leverages existing string management and memory allocation
- Maintains compatibility with all ContentScreen features (notifications, progress bar, etc.)
- Uses notification system for temporary messages
- Respects header/title functionality
- Maintains progress bar functionality
- Follows standard screen lifecycle (open/close/loop)

The horizontal menu replaces the footer area entirely, providing a compact but feature-rich navigation interface suitable for devices with limited vertical screen space.
