/*
 * FileBrowserMenu.h - Screens for the ComprehensiveFileBrowser example
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef FILE_BROWSER_MENU_H
#define FILE_BROWSER_MENU_H

#include <MenuScreen.h>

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
