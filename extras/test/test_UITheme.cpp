/*
 * test_UITheme.cpp - Native tests for the UI text metrics and palette
 *
 * A 1-bit panel shows a color as a lit pixel or an unlit one, so text is only
 * readable there when it and its background land on different sides of
 * rgb565IsMonoForeground(). The tests walk every background and text pair the
 * screens draw and require that, and they pin the values color panels get, so
 * that a change to the palette is a decision and not an accident. The rule by
 * which a display counts as small, and gets the small metrics, is pinned too,
 * and so is the chrome each supported display gets around its content.
 *
 * Run with: make -C extras/test
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "UITheme.h"
#include "RenderTarget.h"
#include "FakeRenderTarget.h"
#include "utils.h"
#include "check.h"
#include "content_area.h"
#include <cstdio>

// Whether a 1-bit panel shows this text on this background
static bool readableOnMono(uint16_t background, uint16_t foreground)
{
    return rgb565IsMonoForeground(background) != rgb565IsMonoForeground(foreground);
}

static bool isPair(UIColorPair pair, uint16_t background, uint16_t foreground)
{
    return pair.background == background && pair.foreground == foreground;
}

static void testMetrics()
{
    printf("text metrics\n");

    CHECK(UI_CHAR_WIDTH == 6 && UI_CHAR_HEIGHT == 8, "the character cell is 6x8 at text size 1");
    CHECK(uiCharWidth(1) == 6 && uiCharHeight(1) == 8, "text size 1 is 6x8");
    CHECK(uiCharWidth(2) == 12 && uiCharHeight(2) == 16, "text size 2 is 12x16");
    CHECK(uiCharWidth(3) == 18 && uiCharHeight(3) == 24, "text size 3 is 18x24");
    CHECK(uiCharWidth(0) == 0 && uiCharHeight(0) == 0, "text size 0 has no size");
    CHECK(uiCharWidth(255) == 1530 && uiCharHeight(255) == 2040, "the largest text size is not cut to 8 bits");
}

// The value of every color a color panel gets
static void testColorPanelValues()
{
    printf("color panel palette\n");

    CHECK(UI_COLOR_SCREEN_BG == 0x0000 && UI_COLOR_SCREEN_FG == 0xFFFF, "content area is white on black");
    CHECK(UI_COLOR_HEADER_BG == 0x07E0 && UI_COLOR_HEADER_FG == 0x0000, "header is black on green");
    CHECK(UI_COLOR_FOOTER_BG == 0x0000 && UI_COLOR_FOOTER_FG == 0xFFFF, "footer is white on black");
    CHECK(UI_COLOR_PROGRESS_BG == 0x0000 && UI_COLOR_PROGRESS_FG == 0xFFE0, "progress bar is yellow on black");
    CHECK(UI_COLOR_PROGRESS_SMALL_FG == 0xFFFF, "progress bar on small panels is white");
    CHECK(UI_COLOR_NOTIFICATION_BG == 0xFFE0, "default notification background is yellow");
    CHECK(UI_COLOR_ALERT_BG == 0x07FF && UI_COLOR_ALERT_FG == 0x0000, "alert is black on cyan");
    CHECK(UI_COLOR_CONFIRM_BG == 0xF81F && UI_COLOR_CONFIRM_FG == 0x0000, "confirmation is black on magenta");
    CHECK(UI_COLOR_PAGING_BG == 0x07FF && UI_COLOR_PAGING_FG == 0x0000, "paging prompt is black on cyan");
    CHECK(UI_COLOR_PAGE_INDICATOR_FG == 0xFFFF, "page indicator is white");
    CHECK(UI_COLOR_BUTTON_CONFIG_FG == 0xC618, "button value is light gray, 0xC618");
    CHECK(UI_COLOR_BUTTON_DIVIDER == 0x4208, "button divider is dark gray, 0x4208");
    CHECK(UI_COLOR_TEXT_BG == 0x0000 && UI_COLOR_TEXT_FG == 0xFFFF, "console and viewer text is white on black");
    CHECK(UI_COLOR_STATUS_FG == 0x7BEF, "viewer status line is 0x7BEF");
    CHECK(UI_COLOR_ERROR_FG == 0xF800, "error text, kept for sketches, is red");
    CHECK(UI_COLOR_HEX_ADDRESS_FG == 0xFFE0 && UI_COLOR_HEX_BYTES_FG == 0x07FF, "hex viewer is yellow addresses and cyan bytes");
    CHECK(UI_COLOR_LOG_INFO_FG == 0xFFFF && UI_COLOR_LOG_WARN_FG == 0xFFE0, "logger info is white, warnings yellow");
    CHECK(UI_COLOR_LOG_ERROR_FG == 0xF800 && UI_COLOR_LOG_DEBUG_FG == 0x07FF, "logger errors are red, debug cyan");
    CHECK(UI_COLOR_LOG_TIMESTAMP_FG == 0x7BEF, "logger timestamps are 0x7BEF");
    CHECK(UI_COLOR_LOG_INFO_ON_LIGHT_FG == 0x0000 && UI_COLOR_LOG_WARN_ON_LIGHT_FG == 0x8400 && UI_COLOR_LOG_DEBUG_ON_LIGHT_FG == 0x0410,
          "on a light background logger info is black, warnings dark yellow and debug dark cyan");

    CHECK(isPair(uiMenuRowColors(false, false, false, true), 0x4208, 0xFFFF), "menu row is white on 0x4208");
    CHECK(isPair(uiMenuRowColors(false, true, false, true), 0x39C7, 0xFFFF), "every second menu row is white on 0x39C7");
    CHECK(isPair(uiMenuRowColors(false, false, true, true), 0xFFE0, 0x0000), "selected menu row is black on yellow");
    CHECK(isPair(uiMenuRowColors(false, true, true, true), 0xFFE0, 0x0000), "selected second menu row is black on yellow");
    CHECK(isPair(uiMenuRowColors(false, false, false, false), 0x2104, 0x7BEF), "disabled menu row is 0x7BEF on 0x2104");
    CHECK(isPair(uiMenuRowColors(false, true, false, false), 0x18E3, 0x7BEF), "every second disabled menu row is 0x7BEF on 0x18E3");
    CHECK(isPair(uiMenuRowColors(false, false, true, false), 0x2104, 0x7BEF), "a disabled menu row is not highlighted when selected");
    CHECK(isPair(uiMenuRowColors(false, true, true, false), 0x18E3, 0x7BEF), "a disabled second menu row is not highlighted when selected");

    CHECK(isPair(uiButtonColors(false, false, true), 0x0000, 0xFFFF), "button is white on black");
    CHECK(isPair(uiButtonColors(false, true, true), 0xFFE0, 0x0000), "selected button is black on yellow");
    CHECK(isPair(uiButtonColors(false, false, false), 0x2104, 0x7BEF), "disabled button is 0x7BEF on 0x2104");
    CHECK(isPair(uiButtonColors(false, true, false), 0x2104, 0x7BEF), "a disabled button is not highlighted when selected");
}

// Whether an RGB565 color is a gray: red and blue, of 5 bits each, are equal,
// and green, of 6 bits, is that value with any lowest bit
static bool isGray(uint16_t color)
{
    const uint8_t red = (uint8_t)(color >> 11);
    const uint8_t green = (uint8_t)((color >> 5) & 0x3F);
    const uint8_t blue = (uint8_t)(color & 0x1F);

    return red == blue && (green >> 1) == red;
}

// Whether every channel of an RGB565 color is fully on or off: black, white,
// red, green, blue, yellow, cyan or magenta
static bool isFullColor(uint16_t color)
{
    const uint8_t red = (uint8_t)(color >> 11);
    const uint8_t green = (uint8_t)((color >> 5) & 0x3F);
    const uint8_t blue = (uint8_t)(color & 0x1F);

    return (red == 0 || red == 0x1F) && (green == 0 || green == 0x3F) && (blue == 0 || blue == 0x1F);
}

// Whether every channel of an RGB565 color is off or at half, as in the gray
// 0x8410: dark red, green, blue, yellow, cyan or magenta
static bool isHalfColor(uint16_t color)
{
    const uint8_t red = (uint8_t)(color >> 11);
    const uint8_t green = (uint8_t)((color >> 5) & 0x3F);
    const uint8_t blue = (uint8_t)(color & 0x1F);

    return (red == 0 || red == 0x10) && (green == 0 || green == 0x20) && (blue == 0 || blue == 0x10);
}

static void testGrays()
{
    printf("grays\n");

    CHECK(isGray(0x0000) && isGray(0xFFFF) && isGray(0x7BEF) && isGray(0x8410), "black, white and the grays on either side of half are grays");
    CHECK(!isGray(0xCCCC) && !isGray(0x4444), "0xCCCC is a tan and 0x4444 a green: a color of four equal hex digits is no gray");
    CHECK(!isGray(0xF800) && !isGray(0x07E0) && !isGray(0x001F) && !isGray(0xFFE0), "red, green, blue and yellow are no grays");

    // Every color the theme calls a gray
    CHECK(isGray(UI_COLOR_ROW_BG), "menu row background is a gray");
    CHECK(isGray(UI_COLOR_ROW_ALT_BG), "background of every second menu row is a gray");
    CHECK(isGray(UI_COLOR_DISABLED_BG), "disabled background is a gray");
    CHECK(isGray(UI_COLOR_DISABLED_ALT_BG), "disabled background of every second row is a gray");
    CHECK(isGray(UI_COLOR_DISABLED_FG), "disabled text is a gray");
    CHECK(isGray(UI_COLOR_BUTTON_CONFIG_FG), "button value is a gray");
    CHECK(isGray(UI_COLOR_BUTTON_DIVIDER), "button divider is a gray");
    CHECK(isGray(UI_COLOR_STATUS_FG), "viewer status line is a gray");
    CHECK(isGray(UI_COLOR_LOG_TIMESTAMP_FG), "logger timestamps are a gray");

    // And the palette as a whole: nothing in it is a color by accident
    const uint16_t palette[] = {
        UI_COLOR_SCREEN_BG, UI_COLOR_SCREEN_FG, UI_COLOR_HEADER_BG, UI_COLOR_HEADER_FG, UI_COLOR_FOOTER_BG, UI_COLOR_FOOTER_FG,
        UI_COLOR_PROGRESS_BG, UI_COLOR_PROGRESS_FG, UI_COLOR_PROGRESS_SMALL_FG, UI_COLOR_NOTIFICATION_BG, UI_COLOR_ALERT_BG,
        UI_COLOR_ALERT_FG, UI_COLOR_CONFIRM_BG, UI_COLOR_CONFIRM_FG, UI_COLOR_PAGING_BG, UI_COLOR_PAGING_FG, UI_COLOR_ROW_BG,
        UI_COLOR_ROW_ALT_BG, UI_COLOR_ROW_FG, UI_COLOR_SELECTED_BG, UI_COLOR_SELECTED_FG, UI_COLOR_DISABLED_BG,
        UI_COLOR_DISABLED_ALT_BG, UI_COLOR_DISABLED_FG, UI_COLOR_PAGE_INDICATOR_FG, UI_COLOR_BUTTON_BG, UI_COLOR_BUTTON_FG,
        UI_COLOR_BUTTON_CONFIG_FG, UI_COLOR_BUTTON_DIVIDER, UI_COLOR_TEXT_BG, UI_COLOR_TEXT_FG, UI_COLOR_STATUS_FG,
        UI_COLOR_ERROR_FG, UI_COLOR_HEX_ADDRESS_FG, UI_COLOR_HEX_BYTES_FG, UI_COLOR_LOG_INFO_FG, UI_COLOR_LOG_WARN_FG,
        UI_COLOR_LOG_ERROR_FG, UI_COLOR_LOG_DEBUG_FG, UI_COLOR_LOG_TIMESTAMP_FG, UI_COLOR_LOG_INFO_ON_LIGHT_FG,
        UI_COLOR_LOG_WARN_ON_LIGHT_FG, UI_COLOR_LOG_DEBUG_ON_LIGHT_FG, UI_MONO_ROW_BG, UI_MONO_ROW_FG, UI_MONO_SELECTED_BG,
        UI_MONO_SELECTED_FG};
    bool grayOrFull = true;
    for (uint16_t color : palette)
    {
        if (!isGray(color) && !isFullColor(color) && !isHalfColor(color))
        {
            printf("  0x%04X is neither a gray nor a full or half color\n", color);
            grayOrFull = false;
        }
    }
    CHECK(grayOrFull, "every color of the palette is a gray or has each channel off, or fully or half on");

    // The logger's colors for a light background read on white as well as the
    // error red and the gray time do, which the same lines keep
    CHECK(rgb565Luminance(UI_COLOR_LOG_INFO_ON_LIGHT_FG) < 128 && rgb565Luminance(UI_COLOR_LOG_WARN_ON_LIGHT_FG) <= rgb565Luminance(UI_COLOR_LOG_TIMESTAMP_FG) &&
              rgb565Luminance(UI_COLOR_LOG_DEBUG_ON_LIGHT_FG) <= rgb565Luminance(UI_COLOR_LOG_TIMESTAMP_FG),
          "the logger's colors for a light background are no lighter than its gray time");
    CHECK(rgb565Luminance(UI_COLOR_LOG_ERROR_FG) < 128 && rgb565Luminance(UI_COLOR_LOG_TIMESTAMP_FG) < 128,
          "its red errors and gray time are below half luminance, so they are kept on a light background");

    // A 1-bit panel shows the two grays of the buttons as lit pixels, which
    // is what it makes of 0xCCCC and 0x4444 too
    CHECK(rgb565IsMonoForeground(0xCCCC) && rgb565IsMonoForeground(UI_COLOR_BUTTON_CONFIG_FG),
          "a button value is a lit pixel on a 1-bit panel, as 0xCCCC is");
    CHECK(rgb565IsMonoForeground(0x4444) && rgb565IsMonoForeground(UI_COLOR_BUTTON_DIVIDER),
          "a button divider is a lit pixel on a 1-bit panel, as 0x4444 is");
}

static void testMonoFixedPairs()
{
    printf("1-bit panel: pairs that are the same on every panel\n");

    CHECK(readableOnMono(UI_COLOR_HEADER_BG, UI_COLOR_HEADER_FG), "header title");
    CHECK(readableOnMono(UI_COLOR_FOOTER_BG, UI_COLOR_FOOTER_FG), "footer labels");
    CHECK(readableOnMono(UI_COLOR_PROGRESS_BG, UI_COLOR_PROGRESS_FG), "progress bar");
    CHECK(readableOnMono(UI_COLOR_PROGRESS_BG, UI_COLOR_PROGRESS_SMALL_FG), "progress bar on small panels");
    CHECK(readableOnMono(UI_COLOR_SCREEN_BG, UI_COLOR_SCREEN_FG), "borders, error state and other messages on the content area");
    CHECK(readableOnMono(UI_COLOR_SCREEN_BG, UI_COLOR_PAGE_INDICATOR_FG), "page indicator on the content area");
    CHECK(readableOnMono(UI_COLOR_ALERT_BG, UI_COLOR_ALERT_FG), "alert");
    CHECK(readableOnMono(UI_COLOR_CONFIRM_BG, UI_COLOR_CONFIRM_FG), "confirmation");
    CHECK(readableOnMono(UI_COLOR_PAGING_BG, UI_COLOR_PAGING_FG), "paging prompt");
    CHECK(readableOnMono(UI_COLOR_TEXT_BG, UI_COLOR_TEXT_FG), "console and viewer text");
    CHECK(readableOnMono(UI_COLOR_SCREEN_BG, UI_COLOR_STATUS_FG), "text viewer status line");
    CHECK(readableOnMono(UI_COLOR_SCREEN_BG, UI_COLOR_ERROR_FG), "error text of a sketch on the content area");
    CHECK(readableOnMono(UI_COLOR_SCREEN_BG, UI_COLOR_HEX_ADDRESS_FG), "hex viewer addresses");
    CHECK(readableOnMono(UI_COLOR_SCREEN_BG, UI_COLOR_HEX_BYTES_FG), "hex viewer bytes");
    CHECK(readableOnMono(UI_COLOR_SCREEN_BG, UI_COLOR_TEXT_FG), "hex viewer characters");
    CHECK(readableOnMono(UI_COLOR_TEXT_BG, UI_COLOR_LOG_INFO_FG), "logger info lines");
    CHECK(readableOnMono(UI_COLOR_TEXT_BG, UI_COLOR_LOG_WARN_FG), "logger warnings");
    CHECK(readableOnMono(UI_COLOR_TEXT_BG, UI_COLOR_LOG_ERROR_FG), "logger errors");
    CHECK(readableOnMono(UI_COLOR_TEXT_BG, UI_COLOR_LOG_DEBUG_FG), "logger debug lines");
    CHECK(readableOnMono(UI_COLOR_TEXT_BG, UI_COLOR_LOG_TIMESTAMP_FG), "logger timestamps");
}

static void testMonoRowsAndButtons()
{
    char what[96];

    printf("1-bit panel: menu rows\n");

    // Every state a row can be drawn in: the label, the selection mark and the
    // value on the right all use the row's text color.
    for (int state = 0; state < 8; state++)
    {
        bool alternate = (state & 1) != 0;
        bool selected = (state & 2) != 0;
        bool enabled = (state & 4) != 0;
        UIColorPair row = uiMenuRowColors(true, alternate, selected, enabled);

        snprintf(what, sizeof(what), "%s%s%s menu row", enabled ? "enabled" : "disabled",
                 selected ? ", selected" : "", alternate ? ", second" : "");
        CHECK(readableOnMono(row.background, row.foreground), what);
    }

    for (int alternate = 0; alternate < 2; alternate++)
    {
        UIColorPair row = uiMenuRowColors(true, alternate != 0, false, true);
        UIColorPair selected = uiMenuRowColors(true, alternate != 0, true, true);
        UIColorPair disabled = uiMenuRowColors(true, alternate != 0, false, false);

        CHECK(!rgb565IsMonoForeground(row.background) && rgb565IsMonoForeground(row.foreground),
              "a menu row is light text on dark");
        CHECK(rgb565IsMonoForeground(selected.background) && !rgb565IsMonoForeground(selected.foreground),
              "the selected menu row is the inverse, dark text on light");
        CHECK(!rgb565IsMonoForeground(disabled.background) && rgb565IsMonoForeground(disabled.foreground),
              "a disabled menu row is light text on dark");
    }

    printf("1-bit panel: footer buttons\n");

    for (int state = 0; state < 4; state++)
    {
        bool selected = (state & 1) != 0;
        bool enabled = (state & 2) != 0;
        UIColorPair button = uiButtonColors(true, selected, enabled);

        snprintf(what, sizeof(what), "%s%s button label", enabled ? "enabled" : "disabled", selected ? ", selected" : "");
        CHECK(readableOnMono(button.background, button.foreground), what);

        // The selected button draws its value in the label color, which the
        // check above covers; every other one draws it in the value color.
        if (!selected)
        {
            snprintf(what, sizeof(what), "%s button value", enabled ? "enabled" : "disabled");
            CHECK(readableOnMono(button.background, UI_COLOR_BUTTON_CONFIG_FG), what);
        }
    }

    UIColorPair button = uiButtonColors(true, false, true);
    UIColorPair selected = uiButtonColors(true, true, true);
    UIColorPair disabled = uiButtonColors(true, false, false);

    CHECK(!rgb565IsMonoForeground(button.background) && rgb565IsMonoForeground(button.foreground),
          "a button is light text on dark");
    CHECK(rgb565IsMonoForeground(selected.background) && !rgb565IsMonoForeground(selected.foreground),
          "the selected button is the inverse, dark text on light");
    CHECK(!rgb565IsMonoForeground(disabled.background) && rgb565IsMonoForeground(disabled.foreground),
          "a disabled button is light text on dark");
}

// The pair a 1-bit panel draws a row or a button in, asked for directly
static void testMonoColors()
{
    printf("1-bit panel: the two pairs\n");

    CHECK(UI_MONO_ROW_BG == 0x0000 && UI_MONO_ROW_FG == 0xFFFF && UI_MONO_SELECTED_BG == 0xFFFF && UI_MONO_SELECTED_FG == 0x0000,
          "the palette of a 1-bit panel is black and white, with nothing in between that a threshold would have to decide");

    CHECK(isPair(uiMonoColors(false, true), 0x0000, 0xFFFF), "a row or button is white on black");
    CHECK(isPair(uiMonoColors(true, true), 0xFFFF, 0x0000), "the selected one is black on white");
    CHECK(isPair(uiMonoColors(false, false), 0x0000, 0xFFFF), "a disabled one looks like an enabled one: white on black");
    CHECK(isPair(uiMonoColors(true, false), 0x0000, 0xFFFF), "and is not drawn as selected when the selection stands on it");

    // Rows and buttons draw in the same pair, and a row does not alternate
    bool rowsMatch = true;
    bool buttonsMatch = true;
    for (int state = 0; state < 8; state++)
    {
        bool alternate = (state & 1) != 0;
        bool selected = (state & 2) != 0;
        bool enabled = (state & 4) != 0;
        UIColorPair pair = uiMonoColors(selected, enabled);

        rowsMatch = rowsMatch && isPair(uiMenuRowColors(true, alternate, selected, enabled), pair.background, pair.foreground);
        buttonsMatch = buttonsMatch && isPair(uiButtonColors(true, selected, enabled), pair.background, pair.foreground);
    }
    CHECK(rowsMatch, "a menu row is drawn in that pair in each of its states, every second row like the others");
    CHECK(buttonsMatch, "and so is a footer button");
}

// What tells a disabled item from an enabled one where the colors do not
static void testDisabledCues()
{
    printf("disabled items\n");

    CHECK(uiMenuSelector(false, true, true) == '>' && uiMenuSelector(true, true, true) == '>', "the selected row has > in its selector column on any panel");
    CHECK(uiMenuSelector(false, false, true) == ' ' && uiMenuSelector(true, false, true) == ' ', "a row that can be selected has a blank there");
    CHECK(uiMenuSelector(true, false, false) == '-' && uiMenuSelector(true, true, false) == '-', "on a 1-bit panel a disabled row has -, also where the selection stands on it");
    CHECK(uiMenuSelector(false, false, false) == ' ' && uiMenuSelector(false, true, false) == ' ', "on a color panel, where it is grayed out, a blank");

    CHECK(uiButtonValueColor(false, false, true) == UI_COLOR_BUTTON_CONFIG_FG, "the value of a button that is neither selected nor disabled is light gray");
    CHECK(uiButtonValueColor(false, true, true) == UI_COLOR_SELECTED_FG, "that of the selected button has the color of its label");
    CHECK(uiButtonValueColor(false, false, false) == UI_COLOR_DISABLED_FG && uiButtonValueColor(false, true, false) == UI_COLOR_DISABLED_FG,
          "that of a disabled button the gray of its label, not the brighter gray of a value");
    bool monoAsLabel = true;
    for (int state = 0; state < 4; state++)
    {
        const bool selected = (state & 1) != 0;
        const bool enabled = (state & 2) != 0;
        const uint16_t value = uiButtonValueColor(true, selected, enabled);
        monoAsLabel = monoAsLabel && ((selected && enabled) ? value == uiButtonColors(true, selected, enabled).foreground : rgb565IsMonoForeground(value));
    }
    CHECK(monoAsLabel, "on a 1-bit panel a value is lit where its label is lit and dark on the selected button");
}

static void testNotificationText()
{
    printf("notification text\n");

    CHECK(rgb565TextColorOn(UI_COLOR_NOTIFICATION_BG, false) == 0x0000, "black on the default yellow, on a color panel");
    CHECK(rgb565TextColorOn(UI_COLOR_NOTIFICATION_BG, true) == 0x0000, "black on the default yellow, on a 1-bit panel");

    CHECK(rgb565TextColorOn(0x07E0, false) == 0x0000, "black on green");
    CHECK(rgb565TextColorOn(0x07FF, false) == 0x0000, "black on cyan");
    CHECK(rgb565TextColorOn(0xFFFF, false) == 0x0000, "black on white");
    CHECK(rgb565TextColorOn(0x001F, false) == 0xFFFF, "white on blue");
    CHECK(rgb565TextColorOn(0xF800, false) == 0xFFFF, "white on red");
    CHECK(rgb565TextColorOn(0x0000, false) == 0xFFFF, "white on black");
    CHECK(rgb565TextColorOn(0x4208, false) == 0xFFFF, "white on dark gray");

    // 0x8410 (luminance 129) and 0x7BEF (124) are grays on either side of half
    // luminance.
    CHECK(rgb565Luminance(0x8410) >= 128 && rgb565TextColorOn(0x8410, false) == 0x0000, "black from half luminance up");
    CHECK(rgb565Luminance(0x7BEF) < 128 && rgb565TextColorOn(0x7BEF, false) == 0xFFFF, "white below half luminance");

    // A 1-bit panel lights red and leaves blue dark, so the text has to be the
    // other way round from what a color panel gets on red.
    CHECK(rgb565TextColorOn(0xF800, true) == 0x0000, "black on red on a 1-bit panel, where red is lit");
    CHECK(rgb565TextColorOn(0x001F, true) == 0xFFFF, "white on blue on a 1-bit panel, where blue is dark");

    uint32_t unreadable = 0;
    bool onlyBlackOrWhite = true;
    for (uint32_t color = 0; color < 65536ul; color++)
    {
        uint16_t onMono = rgb565TextColorOn((uint16_t)color, true);
        uint16_t onColor = rgb565TextColorOn((uint16_t)color, false);

        if (!readableOnMono((uint16_t)color, onMono))
        {
            unreadable++;
        }
        if ((onMono != 0x0000 && onMono != 0xFFFF) || (onColor != 0x0000 && onColor != 0xFFFF))
        {
            onlyBlackOrWhite = false;
        }
    }
    if (unreadable != 0)
    {
        printf("  %lu of 65536 backgrounds hide their text on a 1-bit panel\n", (unsigned long)unreadable);
    }
    CHECK(unreadable == 0, "the text shows on every one of the 65536 backgrounds on a 1-bit panel");
    CHECK(onlyBlackOrWhite, "the text is black or white on every background");
}

// Whether a target of this size counts as a small display, asked as the
// screens ask their target
static bool isSmall(uint16_t width, uint16_t height)
{
    FakeRenderTarget target("sized", width, height);
    const RenderTarget &asTarget = target;
    return asTarget.isSmallDisplay();
}

// The rule that picks the small header, footer, rows and text size
static void testSmallDisplayRule()
{
    printf("small display rule\n");

    CHECK(RenderTarget::isSmallSize(128, 64), "128x64 is small");
    CHECK(RenderTarget::isSmallSize(128, 160), "128x160 is small: its width is");
    CHECK(RenderTarget::isSmallSize(160, 128), "160x128 is small: its height is");
    CHECK(!RenderTarget::isSmallSize(320, 240) && !RenderTarget::isSmallSize(240, 320), "320x240 is not small, either way up");
    CHECK(RenderTarget::isSmallSize(128, 128) && !RenderTarget::isSmallSize(129, 129), "128 pixels is the last small size, 129 the first that is not");
    CHECK(RenderTarget::isSmallSize(128, 480) && RenderTarget::isSmallSize(480, 128), "one dimension of 128 is enough, however large the other");
    CHECK(RenderTarget::isSmallSize(0, 0) && RenderTarget::isSmallSize(0, 320), "a display without a size is small");
    CHECK(!RenderTarget::isSmallSize(65535, 65535), "the largest size is not small");

    bool sameAsRule = true;
    const uint16_t sizes[] = {0, 1, 64, 127, 128, 129, 160, 240, 320, 480, 65535};
    for (uint16_t width : sizes)
    {
        for (uint16_t height : sizes)
        {
            FakeRenderTarget target("sized", width, height);
            sameAsRule = sameAsRule && target.isSmallDisplay() == RenderTarget::isSmallSize(width, height) && target.isSmallDisplay() == (width <= 128 || height <= 128);
        }
    }
    CHECK(sameAsRule, "a target answers isSmallDisplay() by that rule for its own width and height");
    CHECK(isSmall(129, 128) && isSmall(128, 129), "128 on one side and 129 on the other is small, whichever side it is");
    CHECK(isSmall(1, 65535) && isSmall(65535, 1) && !isSmall(65535, 65535) && !isSmall(384, 384), "the largest sizes, and one whose low byte is 128, are not cut to 8 bits");
}


static bool isChrome(UIChrome chrome, uint8_t headerHeight, uint8_t headerTextSize, uint8_t footerHeight, uint8_t progressBarHeight, uint8_t padding)
{
    return chrome.headerHeight == headerHeight && chrome.headerTextSize == headerTextSize && chrome.footerHeight == footerHeight &&
           chrome.progressBarHeight == progressBarHeight && chrome.padding == padding;
}

// Rows a MenuScreen has in that area: 26 pixels each, 10 on a small display
static uint16_t menuRowsOf(uint16_t width, uint16_t height)
{
    return contentHeightOf(width, height) / (RenderTarget::isSmallSize(width, height) ? 10 : 26);
}

// Lines of size-1 text a ConsoleScreen has in that area
static uint16_t consoleLinesOf(uint16_t width, uint16_t height)
{
    return contentHeightOf(width, height) / uiCharHeight(1);
}

// Header, footer and progress bar of every supported display, and what they
// leave for the content
static void testChrome()
{
    printf("chrome\n");

    CHECK(isChrome(chromeOf(128, 64), 10, 1, 0, 2, 0), "128x64: header of 10 pixels for size-1 text, no footer, progress bar of 2, no padding");
    CHECK(isChrome(chromeOf(128, 160), 10, 1, 0, 2, 0), "128x160: the same, it is small");
    CHECK(isChrome(chromeOf(160, 128), 10, 1, 0, 2, 0), "160x128: the same, it is small");
    CHECK(isChrome(chromeOf(240, 240), 34, 3, 20, 10, 2), "240x240: header of 34 pixels for size-3 text, footer of 20, progress bar of 10, padding of 2");
    CHECK(isChrome(chromeOf(320, 240), 34, 3, 20, 10, 2), "320x240: the same");
    CHECK(isChrome(chromeOf(480, 320), 34, 3, 20, 10, 2), "480x320: the same");
    CHECK(isChrome(chromeOf(320, 480), 34, 3, 20, 10, 2), "320x480: the same");
    CHECK(isChrome(chromeOf(320, 170), 20, 2, 20, 10, 2), "320x170: header of 20 pixels for size-2 text, the rest as on a higher display");

    CHECK(contentHeightOf(128, 64) == 52 && menuRowsOf(128, 64) == 5 && consoleLinesOf(128, 64) == 6, "128x64: 52 pixels of content, 5 menu rows, 6 console lines");
    CHECK(contentHeightOf(128, 160) == 148 && menuRowsOf(128, 160) == 14 && consoleLinesOf(128, 160) == 18, "128x160: 148 pixels of content, 14 menu rows, 18 console lines");
    CHECK(contentHeightOf(160, 128) == 116 && menuRowsOf(160, 128) == 11 && consoleLinesOf(160, 128) == 14, "160x128: 116 pixels of content, 11 menu rows, 14 console lines");
    CHECK(contentHeightOf(240, 240) == 170 && menuRowsOf(240, 240) == 6 && consoleLinesOf(240, 240) == 21, "240x240: 170 pixels of content, 6 menu rows, 21 console lines");
    CHECK(contentHeightOf(320, 240) == 170 && menuRowsOf(320, 240) == 6 && consoleLinesOf(320, 240) == 21, "320x240: 170 pixels of content, 6 menu rows, 21 console lines");
    CHECK(contentHeightOf(480, 320) == 250 && menuRowsOf(480, 320) == 9 && consoleLinesOf(480, 320) == 31, "480x320: 250 pixels of content, 9 menu rows, 31 console lines");
    CHECK(contentHeightOf(320, 480) == 410 && menuRowsOf(320, 480) == 15 && consoleLinesOf(320, 480) == 51, "320x480: 410 pixels of content, 15 menu rows, 51 console lines");
    CHECK(contentHeightOf(320, 170) == 114 && menuRowsOf(320, 170) == 4 && consoleLinesOf(320, 170) == 14, "320x170: 114 pixels of content, 4 menu rows, 14 console lines");

    // Where the header changes
    CHECK(UI_SHORT_DISPLAY_HEIGHT == 200, "a display is short below 200 pixels of height");
    CHECK(chromeOf(320, 199).headerHeight == 20 && chromeOf(320, 200).headerHeight == 34, "199 pixels is the last height with the header of 20 pixels, 200 the first with that of 34");
    CHECK(chromeOf(129, 129).headerHeight == 20 && chromeOf(129, 129).headerTextSize == 2, "the smallest display that is not small is short");
    CHECK(chromeOf(170, 320).headerHeight == 34, "320x170 turned upright is not short: its height counts, not its width");
    CHECK(chromeOf(128, 199).headerHeight == 10 && chromeOf(480, 128).headerHeight == 10, "a small display has the small header whatever its height");

    // The title always has a row of pixels above and below it
    bool titleFits = true;
    bool sameBelowHeader = true;
    const uint16_t sizes[] = {0, 1, 64, 128, 129, 135, 160, 170, 199, 200, 240, 320, 480, 65535};
    for (uint16_t width : sizes)
    {
        for (uint16_t height : sizes)
        {
            const UIChrome chrome = chromeOf(width, height);
            const UIChrome high = chromeOf(width, 65535);

            titleFits = titleFits && chrome.headerHeight >= uiCharHeight(chrome.headerTextSize) + 2;
            sameBelowHeader = sameBelowHeader && (RenderTarget::isSmallSize(width, height) ||
                                                  (chrome.footerHeight == high.footerHeight && chrome.progressBarHeight == high.progressBarHeight &&
                                                   chrome.padding == high.padding));
        }
    }
    CHECK(titleFits, "the header is higher than its title on every display");
    CHECK(sameBelowHeader, "a display that is not small has the same footer, progress bar and padding at every height");
}

int main()
{
    testMetrics();
    testSmallDisplayRule();
    testChrome();
    testColorPanelValues();
    testGrays();
    testMonoFixedPairs();
    testMonoRowsAndButtons();
    testMonoColors();
    testDisabledCues();
    testNotificationText();

    return checkSummary();
}
