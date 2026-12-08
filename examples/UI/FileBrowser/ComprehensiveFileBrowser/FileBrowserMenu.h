/*
 * FileBrowserMenu.h - Screens for the ComprehensiveFileBrowser example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef FILE_BROWSER_MENU_H
#define FILE_BROWSER_MENU_H

#include <FileBrowser.h>
#include <MenuScreen.h>

// A browser of the whole card that lists the folders and only the .TXT and .LOG files
class TextOnlyBrowser : public FileBrowser
{
private:
    static FileBrowser *_create(); // Creates the browser a file viewer leads back to: a TextOnlyBrowser

protected:
    bool _isValidFile(const String &filename) override; // Whether a file is listed: only a .TXT or .LOG file

public:
    TextOnlyBrowser(); // Constructor: sets the title and the factory of the browser a viewer leads back to
};

// Main menu for selecting different browser configurations
class FileBrowserMenu : public MenuScreen
{
private:
    static Screen *_backToMenu(void *context); // Where the menu button leads from a browser: a fresh menu

protected:
    Screen *_getSelectedMenuItemScreen(int index) override;                      // Build the browser for a row, which leads back here; nothing for the menu button
    const __FlashStringHelper *_getMenuItemConfigValueF(uint8_t index) override; // Note at the right of a row: how its browser is set up

public:
    FileBrowserMenu(); // Constructor: sets title and rows
};

#endif /* FILE_BROWSER_MENU_H */
