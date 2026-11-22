/*
 * EnhancedTextFileViewer.cpp - A TextFileViewer with a position bar
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "EnhancedTextFileViewer.h"
#include <M1Shield.h>

// The status text of TextFileViewer starts at the left of the row and can
// take about 200 pixels of it. The bar is drawn only where the content is
// wide enough to hold both: on the 320 and 480 pixel wide panels.
static const uint16_t MIN_CONTENT_WIDTH = 300;
static const uint16_t BAR_WIDTH = 80;    // Pixels from one end of the bar to the other
static const uint16_t BAR_MARGIN = 5;    // Pixels between the bar and the right edge of the content
static const uint16_t MIN_MARKER_WIDTH = 4;

EnhancedTextFileViewer::EnhancedTextFileViewer(const __FlashStringHelper *filename) : TextFileViewer(filename)
{
    _showStatus = true;
}

void EnhancedTextFileViewer::setShowStatus(bool show)
{
    if (show != _showStatus)
    {
        _showStatus = show;
        _refreshContent();
    }
}

void EnhancedTextFileViewer::_drawContent()
{
    // Draw the file content
    TextFileViewer::_drawContent();

    // Add the position bar if enabled
    if (_showStatus)
    {
        drawStatusInfo();
    }
}

void EnhancedTextFileViewer::drawStatusInfo()
{
    const uint32_t pages = getTotalPages();
    if (pages == 0 || _getContentWidth() < MIN_CONTENT_WIDTH)
    {
        return; // No file to show a place in, or no room beside the status text
    }

    // The status row is the last row of the content. Its text is of size 1:
    // the bar takes the rows of that text, less one above and two below.
    const uint16_t x = _getContentLeft() + _getContentWidth() - BAR_MARGIN - BAR_WIDTH;
    const uint16_t y = _getContentTop() + _getContentHeight() - UI_CHAR_HEIGHT + 1;
    const uint16_t height = UI_CHAR_HEIGHT - 3;

    // The marker is as wide as the share one page has of the file, and
    // travels from the left end of the bar, on the first page, to the right
    // end, on the last
    uint16_t markerWidth = (pages < BAR_WIDTH) ? (uint16_t)(BAR_WIDTH / pages) : 0;
    if (markerWidth < MIN_MARKER_WIDTH)
    {
        markerWidth = MIN_MARKER_WIDTH;
    }
    uint16_t markerOffset = 0;
    if (pages > 1)
    {
        markerOffset = (uint16_t)((uint32_t)(BAR_WIDTH - markerWidth) * (getCurrentPage() - 1) / (pages - 1));
    }

    Adafruit_GFX &gfx = M1Shield.getGFX();
    gfx.fillRect(x, y, BAR_WIDTH, height, M1Shield.convertColor(0x2104)); // Dark gray
    gfx.fillRect(x + markerOffset, y, markerWidth, height,
                 M1Shield.convertColor(isAutoPagingEnabled() ? 0x07E0 : 0xFFE0)); // Green or yellow
}
