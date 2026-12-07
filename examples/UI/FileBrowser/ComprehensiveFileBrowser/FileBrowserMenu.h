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
    bool _isValidFile(const String &filename) override;

public:
    TextOnlyBrowser();
};

// Main menu for selecting different browser configurations
class FileBrowserMenu : public MenuScreen
{
private:
    static Screen *_backToMenu(void *context); // Where the menu button leads from a browser: a fresh menu

protected:
    Screen *_getSelectedMenuItemScreen(int index) override;
    const __FlashStringHelper *_getMenuItemConfigValueF(uint8_t index) override;

public:
    FileBrowserMenu();
};

#endif /* FILE_BROWSER_MENU_H */
