/*
 * EnhancedTextFileViewer.h - A TextFileViewer with a position bar
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef ENHANCED_TEXT_FILE_VIEWER_H
#define ENHANCED_TEXT_FILE_VIEWER_H

#include <TextFileViewer.h>

// A TextFileViewer that draws over what its parent has drawn.
//
// TextFileViewer gives the place in the file as numbers, "Page 3/7", in the
// status row at the bottom of its content. This class adds a bar at the right
// end of that row, with a marker where the current page lies in the file.
// The marker is yellow, and green while the viewer follows the file.
//
// It needs no timer of its own to follow a log file: with auto-paging on,
// TextFileViewer looks at the file once a second and shows its last page
// when it has grown. That redraw comes through _drawContent() as well.
class EnhancedTextFileViewer : public TextFileViewer
{
private:
    bool _showStatus; // Whether the position bar is drawn

    void drawStatusInfo(); // Draw the position bar over the status row

protected:
    void _drawContent() override; // Draw the page as TextFileViewer does, then the position bar

public:
    EnhancedTextFileViewer(const __FlashStringHelper *filename); // Constructor with filename from FlashString (F() macro); the position bar is on

    void setShowStatus(bool show); // Switch the position bar on or off
};

#endif /* ENHANCED_TEXT_FILE_VIEWER_H */
