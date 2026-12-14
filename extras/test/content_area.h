/*
 * content_area.h - The content area of a ContentScreen on a display of a size, for native (host) tests
 *
 * ContentScreen lays its content area out from the chrome of UITheme.h and
 * the rule of RenderTarget.h for a small display, both of them header-only:
 * the width of the display less a border pixel at either side, and the height
 * that the header, the footer, the progress bar and a padding after each of
 * them leave. A test computes the area here the way the screens do, so that
 * it follows the chrome when that changes: one that does not build the
 * screens, and one that works a layout out apart from the screen.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_CONTENT_AREA_H
#define TEST_CONTENT_AREA_H

#include "RenderTarget.h"
#include "UITheme.h"

// The chrome a display of a size gets
inline UIChrome chromeOf(uint16_t width, uint16_t height)
{
    return uiChrome(RenderTarget::isSmallSize(width, height), height);
}

// Width of the content area: the display less a border pixel at either side
inline uint16_t contentWidthOf(uint16_t width)
{
    return (uint16_t)(width - 2u);
}

// Height of the content area of a screen without a secondary area: what the
// header, the footer and the progress bar leave, and the padding after each
// of the three
inline uint16_t contentHeightOf(uint16_t width, uint16_t height)
{
    const UIChrome chrome = chromeOf(width, height);
    return (uint16_t)(height - chrome.headerHeight - chrome.footerHeight - chrome.progressBarHeight - 3 * chrome.padding);
}

#endif /* TEST_CONTENT_AREA_H */
