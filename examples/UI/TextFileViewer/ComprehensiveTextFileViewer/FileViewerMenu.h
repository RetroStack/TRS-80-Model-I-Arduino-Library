/*
 * FileViewerMenu.h - The file menu of the ComprehensiveTextFileViewer example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef FILE_VIEWER_MENU_H
#define FILE_VIEWER_MENU_H

#include <MenuScreen.h>
#include <TextFileViewer.h>

// Menu with one row per text file; a row opens its file in a TextFileViewer, or the log in an EnhancedTextFileViewer
class FileViewerMenu : public MenuScreen
{
private:
    static Screen *_backToMenu(void *context);                                                                                        // Where the menu button leads from a viewer: a fresh file menu
    static TextFileViewer *_createFileViewer(const __FlashStringHelper *filename, const __FlashStringHelper *title, bool autoPaging); // Build and configure the viewer of a file

protected:
    Screen *_getSelectedMenuItemScreen(int index) override; // Build the viewer for a row; nothing for the menu button

public:
    FileViewerMenu(); // Constructor: sets title and rows, with SELECT named "[S] Open"
};

#endif /* FILE_VIEWER_MENU_H */
