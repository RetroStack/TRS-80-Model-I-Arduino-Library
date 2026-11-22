# ContentScreen Class

The `ContentScreen` class provides a structured layout template for screens with standardized header, content area, footer, and progress bar regions. It extends the basic `Screen` interface with automatic layout management, allowing developers to focus on content-specific functionality while maintaining consistent visual structure.

**Inherits from:** [Screen](Screen.md) - Includes all base screen functionality such as lifecycle management, input handling, and title management.

**NEW: Comprehensive String Support** - All text functions now support three formats:

- **C-strings** (`const char*`) - For simple static text
- **Arduino Strings** (`String`) - For dynamic content built at runtime
- **F-strings** (`F()` macro) - For memory-efficient static text stored in Flash

## Table of Contents

- [Constructor](#constructor)
- [String Function Overview](#string-function-overview)
- [Layout Structure](#layout-structure)
- [Protected Methods](#protected-methods)
  - [\_drawContent](#void-_drawcontent)
  - [\_drawSecondaryContent](#void-_drawsecondarycontent)
  - [\_drawMainContent](#void-_drawmaincontent)
  - [\_refreshContent](#void-_refreshcontent)
  - [\_getListPosition](#listposition-_getlistposition-const)
  - [\_restoreOverlayBand](#void-_restoreoverlayband)
  - [\_restoreOverlayContent](#void-_restoreoverlaycontentuint16_t-top-uint16_t-height)
  - [\_pollButtons](#uint16_t-_pollbuttonsuint16_t-buttons)
  - [\_getHeaderText](#virtual-const-char-_getheadertextchar-buffer-uint8_t-size-const)
  - [Error State](#error-state)
  - [Item Selection Helpers](#item-selection-helpers)
  - [Layout Getters](#layout-getters)
- [Public Methods](#public-methods)
  - [Progress Control](#progress-control)
    - [setProgressValue](#void-setprogressvalueint-value)
    - [getProgressValue](#uint8_t-getprogressvalue-const)
  - [Button Management](#button-management)
    - [setButtonItems](#button-functions)
    - [clearButtonItems](#void-clearbuttonitems)
  - [Content Area Utilities](#content-area-utilities)
    - [clearContentArea](#void-clearcontentarea)
    - [clearSecondaryContentArea](#void-clearsecondarycontentarea)
    - [drawText](#text-drawing-functions)
    - [drawSecondaryText](#void-drawsecondarytextuint16_t-x-uint16_t-y-const-char-text-uint16_t-color-uint8_t-size--1)
  - [Notification System](#notification-system)
    - [notify](#notification-functions)
    - [isNotificationActive](#bool-isnotificationactive-const)
    - [dismissNotification](#void-dismissnotification)
  - [Alert and Confirmation System](#alert-and-confirmation-system)
    - [alert](#alert-functions)
    - [confirm](#confirmation-functions)
  - [Back Navigation](#back-navigation)
    - [setBackScreen](#void-setbackscreenbackscreenfactory-factory-void-context--nullptr-backscreencontextfree-freecontext--nullptr)
    - [hasBackScreen](#bool-hasbackscreen-const)
- [Layout Regions](#layout-regions)
- [Secondary Content Area Usage](#secondary-content-area-usage)
- [Implementation Pattern](#implementation-pattern)
- [Examples](#examples)

## String Function Overview

All text-related functions in ContentScreen support three string formats for maximum flexibility:

| Function Type     | C-String                                 | Arduino String                                      | F-String (Flash)                             |
| ----------------- | ---------------------------------------- | --------------------------------------------------- | -------------------------------------------- |
| **Drawing**       | `drawText(x, y, "Text", color)`          | `drawText(x, y, String("Text"), color)`             | `drawTextF(x, y, F("Text"), color)`          |
| **Secondary**     | `drawSecondaryText(x, y, "Text", color)` | `drawSecondaryText(x, y, String("Text"), color)`    | `drawSecondaryTextF(x, y, F("Text"), color)` |
| **Notifications** | `notify("Text")`                         | `notify(String("Text"))`                            | `notifyF(F("Text"))`                         |
| **Alerts**        | `alert("Text")`                          | `alert(String("Text"))`                             | `alertF(F("Text"))`                          |
| **Confirmations** | `confirm("Text", "L", "R")`              | `confirm(String("Text"), String("L"), String("R"))` | `confirmF(F("Text"), F("L"), F("R"))`        |

**When to use each:**

- **C-strings**: Simple static text, constants
- **Arduino Strings**: Dynamic content, concatenation, runtime-built text
- **F-strings**: Static text that should be stored in Flash memory to save RAM

> **Note**: Title management (`setTitle`, `setTitleF`, `clearTitle`, `getTitle`) is inherited from the base [Screen](Screen.md#title-management) class and automatically displays in the header area.

## Constructor

```cpp
ContentScreen()
```

Creates a new `ContentScreen` instance with default layout settings:

- No title text
- No footer button labels
- Progress bar hidden (value 0)
- Content area maximized within available space

## Layout Structure

ContentScreen organizes the display into distinct regions, including an optional secondary content area:

```
+-----------------------------+
| Header (Title)              |
+-----------------------------+
|                             |
|     Primary Content Area    |
|   (implemented by           |
|    derived classes)         |
|                             |
+-----------------------------+
|   Secondary Content Area    |
|   (optional - override      |
|    _getSecondaryContentHeight|
|     to enable)              |
+-----------------------------+
| Footer (Buttons/Status)     |
+-----------------------------+
| Progress Bar                |
+-----------------------------+
```

**Layout Behavior:**

- **Primary content automatically shrinks** when secondary content is enabled
- **Secondary content appears below primary content** with automatic positioning
- **Only height needs to be specified** - position and width are handled automatically

## Protected Methods

### `void _drawContent()`

**Pure virtual method** - Derived classes must implement this to render their specific content within the designated content area bounds.

```cpp
class MyContentScreen : public ContentScreen {
protected:
    void _drawContent() override {
        uint16_t x = _getContentLeft();
        uint16_t y = _getContentTop();
        uint16_t w = _getContentWidth();
        uint16_t h = _getContentHeight();

        // Your content rendering here. drawText() counts from the top left
        // corner of the content area, so it takes neither x nor y.
        drawText(0, 0, "Custom content", 0xFFFF);
    }
};
```

### `void _drawSecondaryContent()`

**Virtual method** - Optional override for derived classes that need a secondary content area positioned below the primary content. Default implementation does nothing.

```cpp
class MyDualContentScreen : public ContentScreen {
protected:
    void _drawContent() override {
        // Primary content area rendering, 10 pixels in from its corner
        drawText(10, 10, "Main content", 0xFFFF);
    }

    void _drawSecondaryContent() override {
        // Secondary content area rendering (only called if height > 0).
        // drawSecondaryText() counts from the corner of the secondary area.
        drawSecondaryText(10, 5, "Secondary content below main", 0xFFFF);
    }

    // Only height needs to be overridden - position is automatic
    uint16_t _getSecondaryContentHeight() const override { return 40; }
};
```

### `void _drawMainContent()`

**Internal method** - Combines primary and secondary content areas with borders. Called automatically by `_drawScreen()`. Handles:

- Calls `_drawContent()` for primary content rendering
- Calls `_drawSecondaryContent()` if secondary area has non-zero size
- Draws decorative borders around both content areas (when not on small displays)

### `void _refreshContent()`

Redraws the primary and secondary content areas, with their borders, on every enabled render target and pushes each one. Header, footer and progress bar are left as they are, so this is the call for a change that only affects the content. It does nothing while the screen is not active.

One part of the header follows the content: the list position of a screen that has one (see [`_getListPosition()`](#listposition-_getlistposition-const)). Where a header shows another position than the screen has now, the position is drawn again in the same pass, before the push; the title is redrawn with it only when the list has another length.

Nothing is cleared first: `_drawContent()` and `_drawSecondaryContent()` have to paint over what they drew before, for example by filling their area.

On a display without a footer a notification takes the bottom of the content area. One that is active is drawn again on top of the content, so it stays visible.

Called inside a render pass, it draws on the display of that pass alone and pushes nothing, so it can be one step of a larger redraw that pushes when it is done.

### `ListPosition _getListPosition() const`

**Virtual** - Says where the selection stands in a list that the screen shows a page at a time, as a `ListPosition`: the `index` of the selected item, the `count` of items, and how many of them one page holds, `perPage`, on the display that is being drawn. The default says that the screen has no list, a `count` of 0.

```cpp
struct ListPosition {
    uint8_t index;   // Index of the selected item
    uint8_t count;   // Items in the list; 0 when there is no list
    uint8_t perPage; // Items one page holds on the display being drawn
};
```

The header shows the position as `n/N`, item `index + 1` of `count`, at its right end, on every display whose page does not hold the whole list; a list that fits one page shows none, and the header of such a display is the title alone. The title gives way: the header keeps room for the longest position of the list, a title that would reach into that room is centered in what is left of it and cut with `...`, and a shorter one stays centered where it is without a position. The text is formatted on the stack; nothing is allocated. While an error is shown in place of the content there is no position.

`_refreshContent()` keeps the position current, so a screen that moves its selection and refreshes its content has nothing else to do. `MenuScreen` overrides this hook; see [Position in the Header](MenuScreen.md#position-in-the-header).

```cpp
// The part of a screen that lists tracks, ten pixels to a row
class TrackList : public ContentScreen {
    uint8_t _selected = 0;    // Index of the selected track
    uint8_t _trackCount = 40; // Tracks in the list

    uint8_t _rowsPerPage() const { return (uint8_t)(_getContentHeight() / 10); }

protected:
    ListPosition _getListPosition() const override {
        return {_selected, _trackCount, _rowsPerPage()};
    }

    // _drawContent() draws the page that holds _selected, and actionTaken()
    // moves it and calls _refreshContent()
};
```

### `void _restoreOverlayBand()`

Puts back what an overlay band covered, on every enabled render target, and pushes each one (inside a render pass: on the display of that pass, which the pass pushes). On a display with a footer that is the footer. A display without one lent the band the bottom of its content area: there the band is cleared to the screen background and `_restoreOverlayContent()` draws the content again. It does nothing while the screen is not active.

`ContentScreen` calls it when a notification goes. An alert or a confirmation is taken away in the same way, with every row its band covered: it is higher than the overlay band when its message has several lines. A screen that draws a band of its own with `_drawOverlayBand()` calls it to take that band away, as `ConsoleScreen` does for its paging prompt.

### `void _restoreOverlayContent(uint16_t top, uint16_t height)`

**Virtual** - Draws again what a notification, alert or confirmation covered of the primary content area. `ContentScreen` calls it when the overlay goes, inside a render pass, wherever the overlay took rows above the footer: on a display without a footer, where it stands at the bottom of the content area, and on every display for a dialog whose message has several lines. Those rows, `height` of them from `top` down, have been cleared to the screen background across the display before. The default draws the primary content again, or the error state shown in its place. `ContentScreen` draws the secondary content and the borders itself afterwards.

Override it in a screen that cannot draw its content a second time. `ConsoleScreen` does: it keeps no copy of its text, so it fills the rows it is given with the console background and leaves the rest of the console as it is.

### `uint16_t _pollButtons(uint16_t buttons)`

Polls the buttons named in `buttons` by their `ActionTaken` bits, once each, and returns the bits of those that were pressed; `BUTTON_ANY` names all seven. `alert()`, `confirm()` and the paging prompt of `ConsoleScreen` wait through it, so they agree on what a press is. A press counts once however long the button is held: a button that is down when the wait begins, such as the one that opened the dialog, answers only after it was let go and pressed again. A press that is polled here is taken, and `M1Shield.loop()` does not send it to `actionTaken()` as well. The press of a button that is not named stays for `M1Shield.loop()`.

### `virtual const char* _getHeaderText(char* buffer, uint8_t size) const`

**Virtual** - Returns the text the header shows. The default returns the title, and ignores the buffer.

Override it in a screen whose header shows something other than its title, without giving the title up. Build the text in `buffer` and return `buffer`; `size` is the room in it, the terminator included. The room is what fits the header of the display that is being drawn at text size 1 (`size - 1` characters, and never more than 79), so a text that is too long can be shortened where it matters least. The header then shows the text at the largest size at which all of it fits, as it does a title. A text that is returned longer than the header holds at size 1 is cut at its end, as a title is. Return `nullptr` or an empty text for an empty header.

It is called each time a header is drawn, once for every display. `FileBrowser` overrides it to show the path of the current directory below its root, and keeps the end of a path that does not fit.

### Error State

- `void _setErrorState(const __FlashStringHelper* message)`
- `void _setErrorState(const char* message)`
- `void _setErrorState(String message)`

Show a message centered in the primary content area in place of what `_drawContent()` draws, for a screen that is open and cannot show its content. The FlashString form keeps the pointer it is given. The C-string and `String` forms keep a copy of the text, so a message that is built at runtime can be shown: `_setErrorState(String("Cannot open ") + name)`. Without the memory for that copy the screen shows "Out of memory" instead. `_clearErrorState()` brings the content back and frees the copy.

### Item Selection Helpers

For a screen that keeps a selection in a list of items. Both ask `_isItemEnabled()` whether an item can be selected, and only about items below `itemCount`.

- `bool _findEnabledItem(uint8_t &index, bool forward, uint8_t itemCount) const`: Settles `index` on an item that can be selected: the item itself or, if it cannot be selected, the next one that can, searching forward or backward and wrapping at either end. An index past the end starts from the last item.
- `bool _stepEnabledItem(uint8_t &index, bool forward, uint8_t itemCount) const`: Moves `index` one step to the next item that can be selected, wrapping at either end. The only such item stays selected.

Both return `false` and leave `index` untouched when the list is empty or none of its items can be selected.

- `static ItemAction _itemActionOf(ActionTaken action, int8_t offsetX, int8_t offsetY, bool vertical)`: Says what an input asks of a list whose items follow each other from top to bottom (`vertical`) or from left to right. `MenuScreen` and `ButtonScreen` read their inputs through it. The answer is one of `ITEM_ACTION_ACTIVATE`, `ITEM_ACTION_BACK`, `ITEM_ACTION_PREVIOUS`, `ITEM_ACTION_NEXT` and `ITEM_ACTION_NONE`:
  - An input along the list selects the item before or after: up and down in a vertical list, left and right in a horizontal one.
  - An input across the list activates the selected item, as the select button and the push of the joystick do.
  - The menu button leaves the screen.
  - Of inputs that arrive together, activating comes first, then leaving, then the item before.
  - A diagonal of the joystick counts for the axis the stick is further out on, by `offsetX` and `offsetY`, and for neither when it is as far out on both.
- `const char* _flashTextOrLog(const char* copy, const __FlashStringHelper* failureFormat) const`: Returns `copy`, the copy that was made of a flash string in memory. When there was no memory for it and `copy` is `nullptr`, it logs `failureFormat`, a line with one `%s` for the title of the screen. `MenuScreen` and `ButtonScreen` show a config value from flash through it.

### Layout Getters

Access content area boundaries for positioning:

**Primary Content Area:**

- `uint16_t _getContentLeft()`: Returns X coordinate of content area left edge
- `uint16_t _getContentTop()`: Returns Y coordinate of content area top edge
- `uint16_t _getContentWidth()`: Returns content area width in pixels
- `uint16_t _getContentHeight()`: Returns content area height in pixels

**Secondary Content Area (Virtual - Override for Custom Layout):**

- `uint16_t _getSecondaryContentLeft()`: Returns X coordinate of secondary content area left edge (default: 1, same as primary content)
- `uint16_t _getSecondaryContentTop()`: Returns Y coordinate of secondary content area top edge (default: positioned below primary content)
- `uint16_t _getSecondaryContentWidth()`: Returns secondary content area width in pixels (default: full screen width)
- `uint16_t _getSecondaryContentHeight()`: Returns secondary content area height in pixels (default: 0 - **override this to enable secondary content**)

**Overlay Band (notifications, alerts and confirmations):**

- `uint16_t _getOverlayTop()`: Returns Y coordinate of the band the overlays draw into (the footer; on small displays, where the footer has no height, the bottom of the content area)
- `uint16_t _getOverlayHeight()`: Returns the height of that band in pixels
- `uint8_t _getOverlayTextSize()`: Returns the text size the band can carry (1 on small displays, otherwise 2)
- `void _drawOverlayBand(uint16_t top, uint16_t height, uint16_t backgroundColor, uint16_t textColor, uint8_t textSize)`: Fills a band across the full width of the display and selects the color and size of the text drawn into it; colors are RGB565 and converted for the display
- `void _drawTruncatedText(const char* text, uint16_t x0, uint16_t y, uint16_t availableWidth, uint8_t charWidth, bool centered)`: Draws text into a region `availableWidth` pixels wide that starts at `x0`, in the color and size that are set, for characters `charWidth` pixels wide. A text that does not fit ends in "...". It starts at the left edge of the region or, with `centered` set, is centered in it. The characters are written straight from `text`: nothing is allocated

**Secondary Content Design Pattern:**

- **Secondary content appears below the primary content area**
- **Primary content height automatically reduces** when secondary content is enabled (height > 0)
- **Only the height needs to be overridden** - position and width are handled automatically
- **Invisible by default** - override `_getSecondaryContentHeight()` to make it visible

## Public Methods

### Progress Control

Control progress bar visibility and value:

#### `void setProgressValue(int value)`

Sets progress bar value (0-100):

- `0`: Progress bar hidden
- `1-100`: Progress bar visible with percentage fill

**Example:**

```cpp
setProgressValue(0);   // Hide progress bar
setProgressValue(50);  // Show 50% progress
setProgressValue(100); // Show complete
```

#### `uint8_t getProgressValue() const`

Returns the current progress bar value (0-100).

### Button Management

Manage button labels in the footer:

#### `void setButtonItems(const char** buttonItems, uint8_t buttonItemCount)`

Sets button labels displayed in the footer region with dynamic memory allocation.

**Parameters:**

- `buttonItems`: Array of string pointers for button labels
- `buttonItemCount`: Number of strings in the array

**Example:**

```cpp
const char* buttons[] = {"< Back", "Select >"};
setButtonItems(buttons, 2);

// Clear all buttons
setButtonItems(nullptr, 0);
```

#### `void setButtonItemsF(const __FlashStringHelper** buttonItems, uint8_t buttonItemCount)`

Sets button labels from FlashString array (F() macro) for memory efficiency. The FlashStrings are converted to regular strings and stored using the same dynamic allocation as `setButtonItems()`.

**Parameters:**

- `buttonItems`: Array of FlashString pointers from F() macro
- `buttonItemCount`: Number of FlashStrings in the array

**Example:**

```cpp
// More memory efficient button definitions
static const __FlashStringHelper* buttons[] = {
    F("< Back"),
    F("Select >"),
    F("Menu"),
    F("Exit")
};
setButtonItemsF(buttons, 4);

// Clear all buttons
setButtonItemsF(nullptr, 0);
```

**Memory Benefits:**

- Stores button text in flash memory instead of RAM
- Significant RAM savings with multiple buttons
- Automatically converted and allocated as needed
- Same dynamic management as regular button items

#### `void clearButtonItems()`

Clears all button labels and frees allocated memory.

### Content Area Utilities

Utilities for content rendering:

#### `void clearContentArea()`

Clears the content area to background color while preserving header, footer, and progress bar areas.

Inside `_drawContent()`, or any other render pass, it clears the area on the display that is being drawn and pushes nothing: the pass shows the frame once it is complete. Called from anywhere else, such as `loop()`, it clears the area on every enabled render target and pushes each one, so the cleared area is on screen when it returns, on a buffered OLED as well.

#### `void clearSecondaryContentArea()`

Clears the secondary content area to background color. Only performs clearing if the secondary content area has non-zero dimensions. This method is useful when you need to refresh or reset the secondary content display.

It pushes by the same rule as `clearContentArea()`: not inside a render pass, and every enabled render target otherwise.

#### `void drawText(uint16_t x, uint16_t y, const char* text, uint16_t color, uint8_t size = 1)`

Draws text within the content area with clipping.

The text goes to the display that is being drawn and is not pushed, so this is a call for `_drawContent()` and `_drawSecondaryContent()`. Outside a render pass it reaches the primary display only, and a buffered display does not show it until something pushes. To change the content from `loop()` or `actionTaken()`, change what `_drawContent()` draws and call `_refreshContent()`.

**Parameters:**

- `x`: X position relative to content area
- `y`: Y position relative to content area
- `text`: Text to display
- `color`: Text color
- `size`: Text size multiplier (default: 1)

#### `void drawTextF(uint16_t x, uint16_t y, const __FlashStringHelper* text, uint16_t color, uint8_t size = 1)`

Draws text within the content area from FlashString (F() macro) for memory efficiency.

**Parameters:**

- `x`: X position relative to content area
- `y`: Y position relative to content area
- `text`: FlashString text to display (from F() macro)
- `color`: Text color
- `size`: Text size multiplier (default: 1)

**Example:**

```cpp
// Memory-efficient static text rendering
drawTextF(10, 20, F("Status: Ready"), M1Shield.GREEN, 1);
drawTextF(10, 40, F("Memory: 75% free"), M1Shield.YELLOW, 1);
drawTextF(10, 60, F("Connection: Active"), M1Shield.BLUE, 2);
```

#### `void drawSecondaryText(uint16_t x, uint16_t y, const char* text, uint16_t color, uint8_t size = 1)`

#### `void drawSecondaryText(uint16_t x, uint16_t y, String text, uint16_t color, uint8_t size = 1)`

#### `void drawSecondaryTextF(uint16_t x, uint16_t y, const __FlashStringHelper* text, uint16_t color, uint8_t size = 1)`

Draw text within the secondary content area, as `drawText()` and `drawTextF()` do within the primary one. `drawText()` cannot reach the secondary area: it counts from the corner of the primary area and skips everything below it.

Like `drawText()`, these are calls for a draw hook, here `_drawSecondaryContent()`: the text goes to the display that is being drawn and is not pushed. To change the text from `loop()` or `actionTaken()`, change what `_drawSecondaryContent()` draws and call `_refreshContent()`.

Text that starts outside the area is skipped. Nothing is drawn on a screen without a secondary area, or on a display for which `_getSecondaryContentHeight()` returns 0. `drawSecondaryTextF()` hands the FlashString to the display, which reads it from flash as it draws, so the text is never copied to RAM.

**Parameters:**

- `x`: X position relative to the secondary content area
- `y`: Y position relative to the secondary content area
- `text`: Text to display
- `color`: Text color as RGB565, converted for each display
- `size`: Text size multiplier (default: 1)

**Example:**

```cpp
void _drawSecondaryContent() override {
    clearSecondaryContentArea();
    drawSecondaryTextF(5, 5, F("Status:"), 0xFFFF);
    drawSecondaryText(53, 5, String(_currentValue), 0x07E0); // Green
}
```

**Memory Benefits:**

- **Flash Storage**: Text stored in flash memory instead of RAM
- **Static Text**: Perfect for UI labels, status messages, and fixed content
- **Automatic Conversion**: FlashString automatically converted for display
- **Same Functionality**: Identical behavior to regular `drawText()` method

### Notification System

The notification system provides a way to temporarily display important messages to the user by replacing the footer area with a highlighted notification banner. Custom background colors are supported for semantic color coding.

#### `void notify(const char* text, unsigned long durationMs = 3000, uint16_t backgroundColor = 0xFFE0)`

Shows a notification that temporarily replaces the footer area with customizable background color.

**Parameters:**

- `text`: Notification text to display (dynamically allocated copy made)
- `durationMs`: How long to show notification in milliseconds (default: 3000ms)
- `backgroundColor`: RGB565 background color (default: 0xFFE0 = yellow)

**Visual Appearance:**

- **Background**: Customizable color for semantic meaning (default: yellow)
- **Text Color**: Black on a light background, white on a dark one (below half luminance, such as red or blue); on a monochrome panel, whichever of the two the background is not
- **Positioning**: Replaces footer area temporarily
- **Duration**: Configurable timeout with automatic restoration

**Common Colors:**

- **Yellow (0xFFE0)**: Default - general information
- **Green (0x07E0)**: Success, enabled states
- **Red (0xF800)**: Errors, warnings, disabled states
- **Cyan (0x07FF)**: Updates, changes, neutral information
- **Blue (0x001F)**: System messages
- **Magenta (0xF81F)**: Special alerts

**Example:**

```cpp
// Default yellow notification
notify("File saved successfully!");

// Green for success
notify("Operation completed", 3000, 0x07E0);

// Red for warnings
notify("Warning: Low battery", 5000, 0xF800);

// Cyan for updates
notify("Settings updated", 2000, 0x07FF);
```

#### `void notify(String text, unsigned long durationMs = 3000, uint16_t backgroundColor = 0xFFE0)`

Shows a notification from Arduino String object with customizable background color.

**Parameters:**

- `text`: Arduino String notification text
- `durationMs`: How long to show notification in milliseconds (default: 3000ms)
- `backgroundColor`: RGB565 background color (default: 0xFFE0 = yellow)

**Example:**

```cpp
String status = enabled ? "Feature enabled" : "Feature disabled";
uint16_t color = enabled ? 0x07E0 : 0xF800; // Green or red
notify(status, 3000, color);
```

#### `void notifyF(const __FlashStringHelper* text, unsigned long durationMs = 3000, uint16_t backgroundColor = 0xFFE0)`

Shows a notification from FlashString (F() macro) for memory efficiency with customizable background color.

**Parameters:**

- `text`: FlashString notification text (automatically converted and copied)
- `durationMs`: How long to show notification in milliseconds (default: 3000ms)
- `backgroundColor`: RGB565 background color (default: 0xFFE0 = yellow)

**Example:**

```cpp
// Memory-efficient notification with custom colors
notifyF(F("System initialized"), 2000, 0x07E0);  // Green
notifyF(F("Error occurred"), 4000, 0xF800);      // Red
notifyF(F("Update available"), 3000, 0x07FF);    // Cyan
```

#### `bool isNotificationActive() const`

Checks if a notification is currently being displayed.

**Returns:** `true` if notification is active, `false` otherwise

**Example:**

```cpp
if (!isNotificationActive()) {
    notify("Ready for new operation");
}
```

#### `void dismissNotification()`

Manually dismisses the current notification immediately.

**Example:**

```cpp
// Dismiss notification on user action
if (M1Shield.wasMenuPressed() && isNotificationActive()) {
    dismissNotification();
}
```

#### Notification Behavior

- **Automatic Expiration**: Notifications automatically disappear after the specified duration
- **Footer Restoration**: Original footer content is restored when notification expires
- **Single Notification**: Only one notification can be active at a time (new ones replace existing)
- **Memory Management**: Notification text is dynamically allocated and automatically freed
- **Screen Updates**: Calling `notify()` automatically triggers a screen refresh if the screen is active
- **Small Display Handling**: Text size 1. A screen without a footer there shows the notification on the bottom line of its content area; when it goes, that line is cleared and the content is drawn again

#### Use Cases

- **Success Messages**: "File saved successfully", "Connection established"
- **Warnings**: "Low battery", "Network timeout", "Invalid input"
- **Status Updates**: "Processing...", "Upload complete", "System ready"
- **Error Notifications**: "Operation failed", "File not found", "Access denied"

### Alert and Confirmation System

The alert and confirmation system provides blocking dialog functionality for critical user interactions. Unlike notifications, these dialogs block execution until the user responds, ensuring important messages are acknowledged and decisions are made.

#### `void alert(const char* text)`

Shows a blocking alert dialog that halts execution until acknowledged.

**Parameters:**

- `text`: Alert message to display (each line centered; wrapped at spaces and at `\n` when it is longer than one line)

**Visual Appearance:**

- **Background**: Cyan color for high attention and urgency
- **Text Color**: Black text for maximum contrast
- **Positioning**: A band at the bottom of the display, in place of the footer; it grows upwards over the content by a line of text for every further line of the message
- **Blocking**: Execution halts until a button is pressed: MENU, SELECT, LEFT, RIGHT, UP, DOWN or the push of the joystick

**Example:**

```cpp
// Show critical alert
alert("System error detected!");

// Execution continues only after the user presses a button
notify("Alert acknowledged", 2000);
```

#### `void alertF(const __FlashStringHelper* text)`

Shows a blocking alert dialog from FlashString (F() macro) for memory efficiency.

**Parameters:**

- `text`: FlashString alert message (automatically converted)

**Example:**

```cpp
// Memory-efficient alert
alertF(F("Low battery warning!"));
alertF(F("File save failed"));
```

#### `ConfirmResult confirm(const char* text, const char* leftText = "Cancel", const char* rightText = "OK")`

Shows a blocking confirmation dialog that requires user choice.

**Parameters:**

- `text`: Main confirmation message (centered between the two button texts; when it does not fit there on one line, it is wrapped over rows of its own above them)
- `leftText`: Left button text (default: "Cancel", left-aligned)
- `rightText`: Right button text (default: "OK", right-aligned)

**Returns:**

- `CONFIRM_LEFT` if the LEFT button was pressed
- `CONFIRM_RIGHT` if the RIGHT or the SELECT button was pressed

**Visual Layout:**

```
[Cancel]        Delete all files?        [Delete]
```

**Example:**

```cpp
// Basic confirmation
ConfirmResult result = confirm("Delete file?");
if (result == CONFIRM_RIGHT) {
    // User chose OK/right option
    deleteFile();
    notify("File deleted", 2000);
} else {
    // User chose Cancel/left option
    notify("Operation cancelled", 2000);
}

// Custom button labels
ConfirmResult choice = confirm("Save changes?", "Discard", "Save");
if (choice == CONFIRM_RIGHT) {
    saveChanges();
}
```

#### `ConfirmResult confirm(String text, String leftText = "Cancel", String rightText = "OK")`

Shows a blocking confirmation dialog from Arduino String objects, with the same default button texts as the C-string form: `confirm(String("Delete ") + name + "?")`.

**Returns:** `CONFIRM_LEFT` or `CONFIRM_RIGHT`

#### `ConfirmResult confirmF(const __FlashStringHelper* text)`

#### `ConfirmResult confirmF(const __FlashStringHelper* text, const __FlashStringHelper* leftText, const __FlashStringHelper* rightText)`

Shows a blocking confirmation dialog from FlashString (F() macro).

**Parameters:**

- `text`: FlashString main message
- `leftText`, `rightText`: FlashString button labels. Give both, or neither: with the message alone the buttons are "Cancel" and "OK", which are kept in flash as well

**Returns:** `CONFIRM_LEFT` or `CONFIRM_RIGHT`

The dialog measures and shortens its texts in RAM, so the FlashStrings are copied to the heap for as long as the dialog is shown.

**Example:**

```cpp
// Memory-efficient confirmation with the default buttons
if (confirmF(F("Delete file?")) == CONFIRM_RIGHT) {
    deleteFile();
}

// With button texts all three arguments are FlashStrings: mixing F() with
// plain literals is exactly the pattern the project's own rules forbid, and
// it does not compile.
ConfirmResult result = confirmF(F("Format disk?"), F("Cancel"), F("Format"));
if (result == CONFIRM_RIGHT) {
    formatDisk();
}
```

#### Alert/Confirmation Behavior

- **Blocking Execution**: Functions do not return until user responds
- **Button Response**: Any button dismisses an `alert()`. A `confirm()` is answered by LEFT (the left choice) and by RIGHT or SELECT (the right choice); LEFT counts when it is pressed together with one of the others. MENU, UP, DOWN and the joystick do not answer a confirmation and are not polled by it: the dialog stays, and a press of one of them that is still held when the dialog is answered reaches the screen afterwards. A button that is held when a dialog opens does not answer it until it was let go and pressed again
- **Long Messages**: The message is shown whole. It breaks at spaces and at `\n`, and a word longer than a line is split. Every further line makes the band higher by a line of text, on each display by as much as the message needs there, at most up to the header. A message that needs more lines than that is drawn in text size 1 where the band has size 2, and ends in "..." on its last line when it still does not fit. Button texts that are together wider than the display are cut and end in "..." too. A message of one line that fits looks as it always did
- **M1Shield Processing**: `M1Shield.loop()` continues during blocking to maintain system responsiveness
- **Screen Restoration**: Original screen content is automatically restored after dialog dismissal
- **Conflict Prevention**: Any active notifications are cleared before showing dialogs
- **Small Display Handling**: Text size 1. A screen without a footer there shows the dialog at the bottom of its content area; when it is answered, the rows it took are cleared and the content is drawn again
- **Memory Management**: The C-string forms allocate nothing: the message is wrapped as it is drawn. The `String` and FlashString forms hold their copies while the dialog is shown

#### Multi-Step Confirmations

Alert and confirmation dialogs can be chained for complex decision workflows:

```cpp
// Multi-step critical operation
ConfirmResult step1 = confirm("Format drive?", "Cancel", "Continue");
if (step1 == CONFIRM_RIGHT) {
    ConfirmResult step2 = confirm("This will erase ALL data!", "Cancel", "Format");
    if (step2 == CONFIRM_RIGHT) {
        ConfirmResult step3 = confirm("Are you ABSOLUTELY sure?", "No", "Yes");
        if (step3 == CONFIRM_RIGHT) {
            alert("Formatting started...");
            performFormat();
            notify("Format complete!", 3000);
        }
    }
}
```

#### Use Cases

- **Critical Alerts**: System errors, low battery, connection failures
- **Delete Confirmations**: File deletion, data clearing, factory reset
- **Save Dialogs**: Unsaved changes, export operations, configuration updates
- **Action Verification**: Irreversible operations, dangerous commands
- **Multi-Step Processes**: Complex workflows requiring multiple confirmations

### Back Navigation

A screen can be told where the menu button leads back to. `MenuScreen`, `ButtonScreen`, `FileBrowser`, `ConsoleScreen`, `LoggerScreen`, `TextFileViewer` and `BinaryFileViewer` all honour it. A screen of your own that derives from `ContentScreen` directly does so by returning `_handleBackAction(action)` from its `actionTaken()` when that is not `nullptr`.

The destination is a factory function, not a screen pointer: `M1Shield.setScreen()` deletes the outgoing screen, so the screen to go back to no longer exists and has to be built again.

#### `void setBackScreen(BackScreenFactory factory, void* context = nullptr, BackScreenContextFree freeContext = nullptr)`

Sets the factory that builds the screen the menu button goes to. `setBackScreen(nullptr)` removes it.

- `factory`: `Screen* (*)(void* context)`. Returns the new screen, or `nullptr` to stay. A lambda without captures works: `setBackScreen([](void*) -> Screen* { return new MainMenu(); })`.
- `context`: optional, whatever the factory needs to rebuild the screen.
- `freeContext`: optional, `void (*)(void* context)`. Releases a context the factory never received.

**Who owns the context:**

- The screen owns it from the call on.
- When the menu button is pressed, the factory receives it and owns it from then on: it uses it up or releases it, also when it returns `nullptr`. The screen forgets a destination that had a context, so a context reaches the factory once.
- When the screen is destroyed, or given another destination, before that, it passes the context to `freeContext`.
- A destination without a context stays set, and its factory runs again on every press.

#### `bool hasBackScreen() const`

Returns whether a back destination is set.

#### `void _releaseBackScreen(BackScreenFactory& factory, void*& context, BackScreenContextFree& freeContext)`

Protected. Hands the back destination to the caller and makes the screen forget it; the caller owns the context from then on. `FileBrowser` uses it to pass its own back destination through a file viewer.

#### `void _drawFooterHints(UIHintSet hints)`

Protected. Draws the footer of a screen whose controls depend on its state. Where the sketch set labels with `setButtonItems()`, or cleared them with `clearButtonItems()`, those are drawn and the hints are not. Otherwise the footer shows the hints given, which are those of [`UIHints.h`](../Code-Structure.md#ui-hints-uihintsh): in the order of `UIHint`, in full on a display 264 pixels wide or wider and compact (`[M]Back`) on a narrower one. A screen overrides `_drawFooter()` to call it with the hints for its state; `backHint(hasBackScreen())` is `[M] Back` exactly when a back screen is set. `_drawFooter()` itself draws the labels and no hints.

#### `void _syncFooterHints(UIHintSet hints)`

Protected. Draws the footer again unless these are the hints it was last drawn for. A screen calls it where its state may have changed without the whole screen being drawn, as `MenuScreen::refreshMenu()` does. A display without a footer is not drawn on and not pushed.

#### `bool _beginAction(ActionTaken action, Screen*& result)`

Protected. Begins `actionTaken()` on a screen whose menu button only leads back, as the file viewers do. It returns `false` when the screen is not active, or when the menu button was pressed and the back screen was built: `result` is then what `actionTaken()` has to return, `nullptr` or the back screen. It returns `true` when the input is the screen's to handle. That includes the menu button where no back destination is set or its factory returned `nullptr`.

**Example:**

```cpp
class MainMenu : public MenuScreen
{
public:
    explicit MainMenu(uint8_t selected = 0)
    {
        const char *items[] = {"Browse Logs", "Read Me"};
        setMenuItems(items, 2);
        _setSelectedMenuItemIndex(selected);
    }

protected:
    Screen *_getSelectedMenuItemScreen(int index) override;
};

// No context: MENU builds a fresh main menu
Screen *backToMainMenu(void *)
{
    return new MainMenu();
}

// With a context: MENU builds the main menu with the same row selected.
// The factory owns the context once it is called, so it releases it.
Screen *backToMainMenuAt(void *context)
{
    uint8_t *selected = static_cast<uint8_t *>(context);
    MainMenu *menu = new MainMenu(*selected);
    delete selected;
    return menu;
}

// Called instead when the screen goes away without MENU having been pressed
void freeSelected(void *context)
{
    delete static_cast<uint8_t *>(context);
}

Screen *MainMenu::_getSelectedMenuItemScreen(int index)
{
    if (index == 0)
    {
        FileBrowser *browser = new FileBrowser("/logs");
        browser->setBackScreen(backToMainMenu);
        return browser;
    }

    if (index == 1)
    {
        TextFileViewer *viewer = new TextFileViewer("/readme.txt");
        viewer->setBackScreen(backToMainMenuAt, new uint8_t(1), freeSelected);
        return viewer;
    }

    return nullptr;
}
```

## Layout Regions

The heights depend on the display, and `uiChrome()` in `UITheme.h` is where they are decided:

| Display                                   | Header | Title text size | Footer | Progress bar | Padding between regions |
| ----------------------------------------- | ------ | --------------- | ------ | ------------ | ----------------------- |
| Small: width or height of 128 or less     | 10     | 1               | none   | 2            | 0                       |
| Short: not small, height below 200        | 20     | 2               | 20     | 10           | 2                       |
| Every other display                       | 34     | 3               | 20     | 10           | 2                       |

All values are pixels. On a 320x170 display that leaves 114 pixels for the content area, which is four rows of a `MenuScreen` or 14 lines of a console.

### Header Region

- **Purpose**: Title display and status indicators
- **Height**: 34 pixels with the title in text size 3; 20 pixels and text size 2 on a short display; 10 pixels and text size 1 on a small one
- **Content**: Title text, system status, current mode
- **Title size**: The text size above is the largest a title has. A title that does not fit the header line at that size is drawn at the largest smaller size at which all of it fits, beside the list position where there is one, and centered in the height of the header. Each display decides for its own width, so a title can be size 3 on a 480 pixel wide display and size 2 on a 320 pixel wide one. A 320 pixel wide header holds 17 characters at size 3, 26 at size 2 and 52 at size 1; a 240 pixel wide one 13, 19 and 39. Only a title that does not fit at size 1 is cut, and ends in `...`
- **List position**: `n/N` at the right end for a screen whose list is longer than one page, see [`_getListPosition()`](#listposition-_getlistposition-const)

### Content Region

- **Purpose**: Main application area (implemented by subclasses)
- **Size**: Remaining space after header, footer, and progress bar
- **Content**: Custom rendering by derived classes

### Footer Region

- **Purpose**: Button labels and help text
- **Height**: Automatically calculated based on button labels
- **Labels**: Centered at equal distances across the width. Labels that would run into each other or off the display that way share the width in equal slots instead, and a label wider than its slot is cut to it and ends in `...`
- **Content**: Action prompts, navigation hints, status text

### Progress Region

- **Purpose**: Progress indicator for long operations
- **Height**: 10 pixels, 2 on a small display. The band is reserved at every value, 0 included, so that nothing moves when a bar appears
- **Content**: Horizontal progress bar with percentage fill

## Secondary Content Area Usage

The secondary content area is positioned below the primary content area and provides an additional rendering space for derived classes. This is perfect for status panels, summary information, or secondary controls.

### Basic Secondary Content Pattern

The simplest way to enable secondary content is to override only the height method:

```cpp
class MyContentScreen : public ContentScreen {
protected:
    void _drawContent() override {
        // Primary content rendering, relative to the primary content area
        drawText(10, 10, "Main Content", 0xFFFF);
    }

    void _drawSecondaryContent() override {
        // Secondary content rendering (only called if height > 0),
        // relative to the secondary content area
        drawSecondaryText(10, 10, "Status Info", 0xFFFF);
    }

    uint16_t _getSecondaryContentHeight() const override {
        return 40; // Enable secondary area with 40 pixels height
    }
};
```

### Advanced Secondary Content Layout

For more control over secondary content positioning, override additional layout methods:

```cpp
class AdvancedContentScreen : public ContentScreen {
protected:
    uint16_t _getSecondaryContentHeight() const override {
        return 60; // Secondary area height
    }

    uint16_t _getSecondaryContentLeft() const override {
        return _getContentLeft() + 20; // Indent secondary content
    }

    uint16_t _getSecondaryContentWidth() const override {
        return _getContentWidth() - 40; // Narrower secondary content
    }

    void _drawSecondaryContent() override {
        // Custom positioned secondary content. The coordinates count from
        // the corner of the area, wherever the overrides above put it.
        drawSecondaryText(0, 5, "Secondary Area", 0xFFFF);
        drawSecondaryText(0, 20, "Custom Layout", 0xFFFF);
    }
};
```

### Secondary Content Best Practices

1. **Height-Only Override**: For most use cases, only override `_getSecondaryContentHeight()` - positioning is automatic
2. **Automatic Layout**: Primary content height automatically adjusts when secondary content is enabled
3. **Border Management**: Borders around both areas are drawn automatically by `_drawMainContent()`
4. **Clearing**: Use `clearSecondaryContentArea()` to refresh the secondary area
5. **Performance**: Secondary content is only rendered when height > 0
6. **Text**: Use `drawSecondaryText()` or `drawSecondaryTextF()` with coordinates relative to the secondary area; `drawText()` draws into the primary area only

### Use Cases for Secondary Content

- **Status Panels**: Real-time system information, connection status, performance metrics
- **Summary Information**: Data statistics, progress summaries, current settings
- **Secondary Controls**: Additional buttons, mini-menus, quick actions
- **Information Display**: Help text, tooltips, contextual information

## Implementation Pattern

Derived classes follow this standard pattern:

```cpp
class MyContentScreen : public ContentScreen {
private:
    int _currentValue;

protected:
    void _drawContent() override {
        // Get content area bounds
        uint16_t x = _getContentLeft();
        uint16_t y = _getContentTop();
        uint16_t w = _getContentWidth();
        uint16_t h = _getContentHeight();

        // Render content within bounds
        drawText(x + 10, y + 10, "Current Value:");
        drawText(x + 10, y + 30, String(_currentValue).c_str());
    }

public:
    MyContentScreen() : ContentScreen() {
        setTitle("My Screen");

        const char* buttons[] = {"< Back", "Select >"};
        setButtonItems(buttons, 2);

        setProgressValue(0);  // Hide progress bar
        _currentValue = 42;
    }

    void loop() override {
        // Update content as needed
        _currentValue++;
        if (_currentValue > 100) _currentValue = 0;
    }

    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_MENU) {
            return nullptr;  // Handle back navigation
        }
        return nullptr;  // Stay on current screen
    }
};
```

## Notes

- **Automatic Layout**: All layout calculations are handled automatically
- **Memory Management**: Title and button labels are dynamically managed
- **Change Detection**: Only modified regions are redrawn for efficiency
- **Consistent Styling**: All ContentScreen implementations share visual consistency
- **Responsive Design**: Layout adapts to different display sizes automatically

## Example

```cpp
#include <ContentScreen.h>

class StatusScreen : public ContentScreen {
private:
    uint8_t _batteryLevel;
    bool _wifiConnected;

protected:
    void _drawContent() override {
        uint16_t x = _getContentLeft();
        uint16_t y = _getContentTop();

        // Draw status information
        drawText(x + 10, y + 10, "System Status");

        String battery = "Battery: " + String(_batteryLevel) + "%";
        drawText(x + 10, y + 30, battery.c_str());

        String wifi = "WiFi: " + String(_wifiConnected ? "Connected" : "Disconnected");
        drawText(x + 10, y + 50, wifi.c_str());
    }

public:
    StatusScreen() : ContentScreen() {
        setTitle("Device Status");

        const char* buttons[] = {"< Back", "Refresh"};
        setButtonItems(buttons, 2);

        _batteryLevel = 85;
        _wifiConnected = true;
    }

    void loop() override {
        // Update status periodically
        static unsigned long lastUpdate = 0;
        if (millis() - lastUpdate > 5000) {
            _batteryLevel = random(0, 101);
            _wifiConnected = random(0, 2);
            lastUpdate = millis();
        }
    }

    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_MENU) {
            return previousScreen;  // Navigate back
        }
        if (action & BUTTON_RIGHT) {
            // Refresh status
            _batteryLevel = random(0, 101);
            _wifiConnected = random(0, 2);
        }
        return nullptr;
    }
};
```

## FlashString Example

This example demonstrates the memory-efficient FlashString methods using the F() macro:

```cpp
#include <ContentScreen.h>

class FlashStringDemo : public ContentScreen {
protected:
    void _drawContent() override {
        // Draw demonstration content using FlashString methods
        drawTextF(10, 20, F("FlashString Demo"), M1Shield.WHITE, 1);
        drawTextF(10, 40, F("Using F() macro for"), M1Shield.YELLOW, 1);
        drawTextF(10, 60, F("memory efficiency"), M1Shield.YELLOW, 1);

        drawTextF(10, 100, F("Title and buttons use"), M1Shield.GREEN, 1);
        drawTextF(10, 120, F("flash memory storage"), M1Shield.GREEN, 1);

        // Demonstrate mixed usage with regular drawText for dynamic content
        String timestamp = "Time: " + String(millis() / 1000) + "s";
        drawText(10, 140, timestamp.c_str(), M1Shield.CYAN, 1);
    }public:
    FlashStringDemo() : ContentScreen() {
        // Set title using FlashString - saves RAM
        setTitleF(F("Flash Memory Demo"));

        // Set button items using FlashString array - very memory efficient
        static const __FlashStringHelper* flashButtons[] = {
            F("Memory"),  // Stored in flash, not RAM
            F("Test"),
            F("Demo"),
            F("Exit")
        };
        setButtonItemsF(flashButtons, 4);
    }

    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_MENU) {
            // Change title dynamically using FlashString
            setTitleF(F("Menu Pressed!"));
        }
        if (action & BUTTON_RIGHT) {
            // Different button set using FlashString
            static const __FlashStringHelper* altButtons[] = {
                F("Home"),
                F("Settings")
            };
            setButtonItemsF(altButtons, 2);
        }
        return nullptr;
    }
};
```

**Memory Comparison:**

- **Regular methods**: All text stored in RAM (scarce resource)
  - `setTitle("text")`, `setButtonItems()`, `drawText()`
- **FlashString methods**: Text stored in flash memory (abundant)
  - `setTitleF(F("text"))`, `setButtonItemsF()`, `drawTextF()`
- **RAM savings**: Significant, especially with:
  - Multiple UI labels and status messages (`drawTextF`)
  - Menu items and button labels (`setButtonItemsF`)
  - Screen titles and headers (`setTitleF`)
- **Best practices**: Use FlashString for static text, regular methods for dynamic content

## Notification System Example

This example demonstrates the notification system for user feedback:

```cpp
class NotificationExampleScreen : public ContentScreen {
private:
    int _operationCount;
    unsigned long _lastOperation;

public:
    NotificationExampleScreen() : ContentScreen() {
        setTitleF(F("Notification Demo"));

        const char* buttons[] = {"Save", "Load", "Reset", "Exit"};
        setButtonItems(buttons, 4);

        _operationCount = 0;
        _lastOperation = 0;
    }

protected:
    void _drawContent() override {
        // Draw some content
        drawTextF(10, 10, F("Press buttons to see notifications:"), M1Shield.WHITE, 1);

        drawText(10, 30, "Operations completed: ", M1Shield.WHITE, 1);
        drawText(160, 30, String(_operationCount).c_str(), M1Shield.YELLOW, 1);

        if (isNotificationActive()) {
            drawTextF(10, 50, F("Notification is active"), M1Shield.GREEN, 1);
        } else {
            drawTextF(10, 50, F("No notification"), M1Shield.RED, 1);
        }
    }

public:
    void loop() override {
        // Update content periodically
        if (millis() - _lastOperation > 100) {
            refresh();
            _lastOperation = millis();
        }
    }

    Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override {
        if (action & BUTTON_LEFT) {
            // Save operation
            _operationCount++;
            notify("File saved successfully!", 2000);
        }
        else if (action & BUTTON_RIGHT) {
            // Load operation
            _operationCount++;
            notifyF(F("File loaded"), 3000);
        }
        else if (action & BUTTON_UP) {
            // Reset operation with warning
            _operationCount = 0;
            notify("System reset - all data cleared", 4000);
        }
        else if (action & BUTTON_DOWN) {
            // Manual dismiss
            if (isNotificationActive()) {
                dismissNotification();
                notify("Notification dismissed", 1500);
            } else {
                notify("No notification to dismiss", 2000);
            }
        }
        else if (action & BUTTON_MENU) {
            // Exit
            return nullptr; // Return to previous screen
        }

        return this; // Stay on this screen
    }
};
```

**Key Features Demonstrated:**

- **Success Messages**: Confirming save operations
- **Memory-Efficient Notifications**: Using `notifyF()` with FlashString
- **Warning Messages**: Reset confirmation with longer duration
- **Manual Control**: Dismissing notifications with button press
- **Status Checking**: Using `isNotificationActive()` to adapt UI
- **Automatic Expiration**: Different durations for different message types
