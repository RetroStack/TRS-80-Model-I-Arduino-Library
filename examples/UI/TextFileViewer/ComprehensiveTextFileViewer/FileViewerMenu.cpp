/*
 * FileViewerMenu.cpp - The file menu of the ComprehensiveTextFileViewer example
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "FileViewerMenu.h"
#include "EnhancedTextFileViewer.h"
#include <new>

FileViewerMenu::FileViewerMenu() : MenuScreen()
{
    setTitleF(F("File Viewer"));

    // Menu items for different file types
    const __FlashStringHelper *menuItems[] = {
        F("View README.TXT"),
        F("View CONFIG.TXT"),
        F("View DEBUG.LOG"),
        F("View SYSTEM.INI")};

    setMenuItemsF(menuItems, 4);

    // The footer shows the hints of the menu for its controls. The select
    // button opens a file here, so the hint for it is "[S] Open" in place of
    // "[S] Select". This menu is the first screen: no back screen is set, so
    // the footer does not offer the menu button.
    _setActivateHint(UI_HINT_OPEN);
}

Screen *FileViewerMenu::_getSelectedMenuItemScreen(int index)
{
    switch (index)
    {
    case 0:
        return _createFileViewer(F("readme.txt"), F("README File"), false);
    case 1:
        return _createFileViewer(F("config.txt"), F("Configuration"), false);
    case 2:
        return _createFileViewer(F("debug.log"), F("Debug Log"), true); // Auto-paging and a position bar for logs
    case 3:
        return _createFileViewer(F("system.ini"), F("System Settings"), false);
    }
    return nullptr;
}

Screen *FileViewerMenu::_backToMenu(void *)
{
    return new (std::nothrow) FileViewerMenu();
}

TextFileViewer *FileViewerMenu::_createFileViewer(const __FlashStringHelper *filename, const __FlashStringHelper *title, bool autoPaging)
{
    // A log gets the viewer of this sketch, which adds a position bar;
    // the other files get the viewer of the library as it is
    TextFileViewer *viewer = nullptr;
    if (autoPaging)
    {
        viewer = new (std::nothrow) EnhancedTextFileViewer(filename);
    }
    else
    {
        viewer = new (std::nothrow) TextFileViewer(filename);
    }
    if (viewer == nullptr)
    {
        return nullptr; // Out of memory: stay on the menu
    }

    // The menu button in the viewer comes back to this menu
    viewer->setBackScreen(_backToMenu);

    // Configure the viewer
    viewer->setTitleF(title);
    viewer->setAutoPaging(autoPaging);

    // Different colors for different file types
    if (autoPaging)
    {
        viewer->setTextColor(0x07E0); // Green for logs
    }
    else
    {
        viewer->setTextColor(0xFFFF); // White for regular files
    }

    viewer->setTextSize(1); // Small text for more content

    return viewer;
}
