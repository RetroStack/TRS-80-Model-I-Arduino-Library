/*
 * UITheme.h - Text metrics, chrome metrics and color palette shared by the UI screens
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef UI_THEME_H
#define UI_THEME_H

#include <Arduino.h>

// Text metrics: the character cell of the classic Adafruit_GFX font at text
// size 1. Every other text size is a whole multiple of it.
constexpr uint8_t UI_CHAR_WIDTH = 6;  // Width of a character cell in pixels
constexpr uint8_t UI_CHAR_HEIGHT = 8; // Height of a character cell in pixels

constexpr uint16_t uiCharWidth(uint8_t textSize) { return (uint16_t)(UI_CHAR_WIDTH * textSize); }   // Character cell width at a text size
constexpr uint16_t uiCharHeight(uint8_t textSize) { return (uint16_t)(UI_CHAR_HEIGHT * textSize); } // Character cell height at a text size

// Chrome metrics: the regions a ContentScreen lays out around its content
// areas, in pixels. A small display (RenderTarget::isSmallSize()) has a header
// of one line of size-1 text, no footer and a thin progress bar. Every other
// display has a footer and a progress bar of full height. Its header holds a
// title in text size 3, or in text size 2 on a short display, where the rows
// that leaves the content count for more than the size of the title.
constexpr uint16_t UI_SHORT_DISPLAY_HEIGHT = 200; // A display that is not small is short below this height

// The chrome of one display
struct UIChrome
{
    uint8_t headerHeight;      // Height of the header
    uint8_t headerTextSize;    // Text size of the title in the header
    uint8_t footerHeight;      // Height of the footer with its labels; 0 where there is none
    uint8_t progressBarHeight; // Height of the progress bar
    uint8_t padding;           // Rows left free after the header, the content areas and the footer
};

// Chrome of a display of a height, which is small or not. The fields are set
// one by one: a braced list of them would be kept as a constant in SRAM.
inline UIChrome uiChrome(bool small, uint16_t height)
{
    const bool isShort = !small && height < UI_SHORT_DISPLAY_HEIGHT;

    UIChrome chrome;
    chrome.headerHeight = small ? 10 : (isShort ? 20 : 34);
    chrome.headerTextSize = small ? 1 : (isShort ? 2 : 3);
    chrome.footerHeight = small ? 0 : 20;
    chrome.progressBarHeight = small ? 2 : 10;
    chrome.padding = small ? 0 : 2;
    return chrome;
}

// Palette for color panels, as raw RGB565. Screens pass these through
// M1Shield.convertColor() when they draw.

// Screen layout
constexpr uint16_t UI_COLOR_SCREEN_BG = 0x0000;         // Content area background
constexpr uint16_t UI_COLOR_SCREEN_FG = 0xFFFF;         // Borders, separator line and messages drawn on the content area
constexpr uint16_t UI_COLOR_HEADER_BG = 0x07E0;         // Header background (green)
constexpr uint16_t UI_COLOR_HEADER_FG = 0x0000;         // Header title
constexpr uint16_t UI_COLOR_FOOTER_BG = 0x0000;         // Footer background
constexpr uint16_t UI_COLOR_FOOTER_FG = 0xFFFF;         // Footer button labels
constexpr uint16_t UI_COLOR_PROGRESS_BG = 0x0000;       // Unfilled part of the progress bar
constexpr uint16_t UI_COLOR_PROGRESS_FG = 0xFFE0;       // Filled part of the progress bar (yellow)
constexpr uint16_t UI_COLOR_PROGRESS_SMALL_FG = 0xFFFF; // Filled part of the progress bar on small panels

// Overlay bands. The text of a notification is chosen for its background by
// rgb565TextColorOn(), because notify() accepts any background.
constexpr uint16_t UI_COLOR_NOTIFICATION_BG = 0xFFE0; // Default notification background (yellow)
constexpr uint16_t UI_COLOR_ALERT_BG = 0x07FF;        // Alert background (cyan)
constexpr uint16_t UI_COLOR_ALERT_FG = 0x0000;        // Alert text
constexpr uint16_t UI_COLOR_CONFIRM_BG = 0xF81F;      // Confirmation background (magenta)
constexpr uint16_t UI_COLOR_CONFIRM_FG = 0x0000;      // Confirmation text
constexpr uint16_t UI_COLOR_PAGING_BG = 0x07FF;       // Console paging prompt background (cyan)
constexpr uint16_t UI_COLOR_PAGING_FG = 0x0000;       // Console paging prompt text

// Menu rows and footer buttons
constexpr uint16_t UI_COLOR_ROW_BG = 0x4208;            // Menu row background (dark gray)
constexpr uint16_t UI_COLOR_ROW_ALT_BG = 0x39C7;        // Menu row background, every second row (dark gray, a shade darker)
constexpr uint16_t UI_COLOR_ROW_FG = 0xFFFF;            // Menu row text
constexpr uint16_t UI_COLOR_SELECTED_BG = 0xFFE0;       // Selected row or button background (yellow)
constexpr uint16_t UI_COLOR_SELECTED_FG = 0x0000;       // Selected row or button text
constexpr uint16_t UI_COLOR_DISABLED_BG = 0x2104;       // Disabled row or button background (very dark gray)
constexpr uint16_t UI_COLOR_DISABLED_ALT_BG = 0x18E3;   // Disabled row background, every second row (very dark gray, a shade darker)
constexpr uint16_t UI_COLOR_DISABLED_FG = 0x7BEF;       // Disabled row or button text (gray)
constexpr uint16_t UI_COLOR_PAGE_INDICATOR_FG = 0xFFFF; // Dots that announce a further menu page
constexpr uint16_t UI_COLOR_BUTTON_BG = 0x0000;         // Footer button background
constexpr uint16_t UI_COLOR_BUTTON_FG = 0xFFFF;         // Footer button label
constexpr uint16_t UI_COLOR_BUTTON_CONFIG_FG = 0xC618;  // Value shown under the label of a button that is not selected (light gray)
constexpr uint16_t UI_COLOR_BUTTON_DIVIDER = 0x4208;    // Line between two footer buttons (dark gray)

// Console, logger and file viewers
constexpr uint16_t UI_COLOR_TEXT_BG = 0x0000;          // Background behind console and viewer text
constexpr uint16_t UI_COLOR_TEXT_FG = 0xFFFF;          // Console and viewer text
constexpr uint16_t UI_COLOR_STATUS_FG = 0x7BEF;        // Status line of the file viewers (gray)
constexpr uint16_t UI_COLOR_ERROR_FG = 0xF800;         // Error text (red); the library draws nothing in it since 2.1.0, kept for sketches
constexpr uint16_t UI_COLOR_HEX_ADDRESS_FG = 0xFFE0;   // Address column of the hex viewer (yellow)
constexpr uint16_t UI_COLOR_HEX_BYTES_FG = 0x07FF;     // Byte columns of the hex viewer (cyan)
constexpr uint16_t UI_COLOR_LOG_INFO_FG = 0xFFFF;      // Logger screen: info lines
constexpr uint16_t UI_COLOR_LOG_WARN_FG = 0xFFE0;      // Logger screen: warnings (yellow)
constexpr uint16_t UI_COLOR_LOG_ERROR_FG = 0xF800;     // Logger screen: errors (red)
constexpr uint16_t UI_COLOR_LOG_DEBUG_FG = 0x07FF;     // Logger screen: debug lines (cyan)
constexpr uint16_t UI_COLOR_LOG_TIMESTAMP_FG = 0x7BEF; // Logger screen: timestamps (gray)

// The level colors of the logger screen on a light console background, one of
// luminance 128 or more, where white, yellow and cyan would not be read. The
// errors stay red and the timestamps gray.
constexpr uint16_t UI_COLOR_LOG_INFO_ON_LIGHT_FG = 0x0000;  // Logger screen: info lines on a light background (black)
constexpr uint16_t UI_COLOR_LOG_WARN_ON_LIGHT_FG = 0x8400;  // Logger screen: warnings on a light background (dark yellow)
constexpr uint16_t UI_COLOR_LOG_DEBUG_ON_LIGHT_FG = 0x0410; // Logger screen: debug lines on a light background (dark cyan)

// Palette for 1-bit panels (isMonochrome()), which show a color as a lit pixel
// or an unlit one. Most of the grays above light the pixel just as white text
// does, so rows and buttons use a pair that stays apart: light on dark, and
// the inverse for the selection. One bit cannot dim anything, so a disabled
// row or button has the colors of an enabled one there. A disabled menu row
// carries a mark in its selector column instead (uiMenuSelector()); for a
// button the selection skipping it is the only cue.
constexpr uint16_t UI_MONO_ROW_BG = 0x0000;      // Row or button background
constexpr uint16_t UI_MONO_ROW_FG = 0xFFFF;      // Row or button text
constexpr uint16_t UI_MONO_SELECTED_BG = 0xFFFF; // Selected row or button background
constexpr uint16_t UI_MONO_SELECTED_FG = 0x0000; // Selected row or button text

// A background and the text drawn on it
struct UIColorPair
{
    uint16_t background; // Color of the background
    uint16_t foreground; // Color of the text drawn on it
};

// Colors of a row or button on a 1-bit panel
inline UIColorPair uiMonoColors(bool selected, bool enabled)
{
    if (selected && enabled)
    {
        return {UI_MONO_SELECTED_BG, UI_MONO_SELECTED_FG};
    }
    return {UI_MONO_ROW_BG, UI_MONO_ROW_FG};
}

// Character in the selector column of a menu row: '>' for the selected row,
// '-' for a disabled one on a 1-bit panel, where its colors are those of an
// enabled row, and a blank otherwise
inline char uiMenuSelector(bool monochrome, bool selected, bool enabled)
{
    if (selected && enabled)
    {
        return '>';
    }
    return (monochrome && !enabled) ? '-' : ' ';
}

// Colors of a menu row. The rows of a page alternate, starting with a row that is not an alternate one.
inline UIColorPair uiMenuRowColors(bool monochrome, bool alternate, bool selected, bool enabled)
{
    if (monochrome)
    {
        return uiMonoColors(selected, enabled);
    }
    if (!enabled)
    {
        return {alternate ? UI_COLOR_DISABLED_ALT_BG : UI_COLOR_DISABLED_BG, UI_COLOR_DISABLED_FG};
    }
    if (selected)
    {
        return {UI_COLOR_SELECTED_BG, UI_COLOR_SELECTED_FG};
    }
    return {alternate ? UI_COLOR_ROW_ALT_BG : UI_COLOR_ROW_BG, UI_COLOR_ROW_FG};
}

// Colors of a footer button
inline UIColorPair uiButtonColors(bool monochrome, bool selected, bool enabled)
{
    if (monochrome)
    {
        return uiMonoColors(selected, enabled);
    }
    if (!enabled)
    {
        return {UI_COLOR_DISABLED_BG, UI_COLOR_DISABLED_FG};
    }
    if (selected)
    {
        return {UI_COLOR_SELECTED_BG, UI_COLOR_SELECTED_FG};
    }
    return {UI_COLOR_BUTTON_BG, UI_COLOR_BUTTON_FG};
}

// Color of the value under the label of a footer button: that of the label on
// the selected button and on a disabled one, else the lighter gray of a value
inline uint16_t uiButtonValueColor(bool monochrome, bool selected, bool enabled)
{
    return (selected || !enabled) ? uiButtonColors(monochrome, selected, enabled).foreground : UI_COLOR_BUTTON_CONFIG_FG;
}

#endif /* UI_THEME_H */
