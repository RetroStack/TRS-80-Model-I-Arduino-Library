/*
 * FileViewerMenu.h - The file menu of the ComprehensiveTextFileViewer example
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef FILE_VIEWER_MENU_H
#define FILE_VIEWER_MENU_H

#include <MenuScreen.h>
#include <TextFileViewer.h>

class FileViewerMenu : public MenuScreen
{
private:
    static Screen *_backToMenu(void *context);                                                                  // Where the menu button leads from a viewer: a fresh file menu
    TextFileViewer *_createFileViewer(const __FlashStringHelper *filename, const __FlashStringHelper *title, bool autoPaging); // Build and configure the viewer of a file

protected:
    Screen *_getSelectedMenuItemScreen(int index) override;

public:
    FileViewerMenu();
};

#endif /* FILE_VIEWER_MENU_H */
