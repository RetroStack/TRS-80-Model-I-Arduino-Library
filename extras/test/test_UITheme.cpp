/*
 * test_UITheme.cpp - Native tests for the UI text metrics and palette
 *
 * A 1-bit panel shows a color as a lit pixel or an unlit one, so text is only
 * readable there when it and its background land on different sides of
 * rgb565IsMonoForeground(). The tests walk every background and text pair the
 * screens draw and require that, and they pin the values color panels get, so
 * that a change to the palette is a decision and not an accident. The rule by
 * which a display counts as small, and gets the small metrics, is pinned too.
 *
 * Run with: make -C extras/test
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "UITheme.h"
#include "RenderTarget.h"
#include "utils.h"
#include "check.h"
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

// The literals the screens carried before they shared this header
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
    CHECK(UI_COLOR_BUTTON_CONFIG_FG == 0xCCCC, "button value is 0xCCCC");
    CHECK(UI_COLOR_BUTTON_DIVIDER == 0x4444, "button divider is 0x4444");
    CHECK(UI_COLOR_TEXT_BG == 0x0000 && UI_COLOR_TEXT_FG == 0xFFFF, "console and viewer text is white on black");
    CHECK(UI_COLOR_STATUS_FG == 0x7BEF, "viewer status line is 0x7BEF");
    CHECK(UI_COLOR_ERROR_FG == 0xF800, "viewer errors are red");
    CHECK(UI_COLOR_HEX_ADDRESS_FG == 0xFFE0 && UI_COLOR_HEX_BYTES_FG == 0x07FF, "hex viewer is yellow addresses and cyan bytes");
    CHECK(UI_COLOR_LOG_INFO_FG == 0xFFFF && UI_COLOR_LOG_WARN_FG == 0xFFE0, "logger info is white, warnings yellow");
    CHECK(UI_COLOR_LOG_ERROR_FG == 0xF800 && UI_COLOR_LOG_DEBUG_FG == 0x07FF, "logger errors are red, debug cyan");
    CHECK(UI_COLOR_LOG_TIMESTAMP_FG == 0x7BEF, "logger timestamps are 0x7BEF");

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

static void testMonoFixedPairs()
{
    printf("1-bit panel: pairs that are the same on every panel\n");

    CHECK(readableOnMono(UI_COLOR_HEADER_BG, UI_COLOR_HEADER_FG), "header title");
    CHECK(readableOnMono(UI_COLOR_FOOTER_BG, UI_COLOR_FOOTER_FG), "footer labels");
    CHECK(readableOnMono(UI_COLOR_PROGRESS_BG, UI_COLOR_PROGRESS_FG), "progress bar");
    CHECK(readableOnMono(UI_COLOR_PROGRESS_BG, UI_COLOR_PROGRESS_SMALL_FG), "progress bar on small panels");
    CHECK(readableOnMono(UI_COLOR_SCREEN_BG, UI_COLOR_SCREEN_FG), "borders, error state and other messages on the content area");
    CHECK(readableOnMono(UI_COLOR_SCREEN_BG, UI_COLOR_ROW_FG), "\"No items\" on the content area");
    CHECK(readableOnMono(UI_COLOR_SCREEN_BG, UI_COLOR_PAGE_INDICATOR_FG), "page indicator on the content area");
    CHECK(readableOnMono(UI_COLOR_ALERT_BG, UI_COLOR_ALERT_FG), "alert");
    CHECK(readableOnMono(UI_COLOR_CONFIRM_BG, UI_COLOR_CONFIRM_FG), "confirmation");
    CHECK(readableOnMono(UI_COLOR_PAGING_BG, UI_COLOR_PAGING_FG), "paging prompt");
    CHECK(readableOnMono(UI_COLOR_TEXT_BG, UI_COLOR_TEXT_FG), "console and viewer text");
    CHECK(readableOnMono(UI_COLOR_SCREEN_BG, UI_COLOR_STATUS_FG), "text viewer status line");
    CHECK(readableOnMono(UI_COLOR_SCREEN_BG, UI_COLOR_ERROR_FG), "hex viewer errors");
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

// A target of a given size, to ask what the screens ask their target
class SizedTarget : public RenderTarget
{
private:
    uint16_t _width;
    uint16_t _height;
    Adafruit_GFX _gfx;

public:
    SizedTarget(uint16_t width, uint16_t height) : _width(width), _height(height) {}

    const char *getName() const override { return "sized"; }
    bool isEnabled() const override { return true; }
    void setEnabled(bool) override {}
    Adafruit_GFX &getGFX() override { return _gfx; }
    uint16_t getScreenWidth() const override { return _width; }
    uint16_t getScreenHeight() const override { return _height; }
    uint16_t convertColor(uint16_t color) override { return color; }
    bool display() override { return true; }
};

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
            SizedTarget target(width, height);
            sameAsRule = sameAsRule && target.isSmallDisplay() == RenderTarget::isSmallSize(width, height) && target.isSmallDisplay() == (width <= 128 || height <= 128);
        }
    }
    CHECK(sameAsRule, "a target answers isSmallDisplay() by that rule for its own width and height");
}

int main()
{
    testMetrics();
    testSmallDisplayRule();
    testColorPanelValues();
    testMonoFixedPairs();
    testMonoRowsAndButtons();
    testMonoColors();
    testNotificationText();

    return checkSummary();
}
