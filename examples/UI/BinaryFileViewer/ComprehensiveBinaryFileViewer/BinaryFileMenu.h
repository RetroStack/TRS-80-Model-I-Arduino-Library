/*
 * BinaryFileMenu.h - Menu of the files the ComprehensiveBinaryFileViewer example offers
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef BINARY_FILE_MENU_H
#define BINARY_FILE_MENU_H

#include <MenuScreen.h>

// Menu with one row per file; a row opens its file in a HexDumpViewer
class BinaryFileMenu : public MenuScreen
{
private:
    static Screen *_backToMenu(void *context); // Back destination of the viewers: a new file menu

protected:
    Screen *_getSelectedMenuItemScreen(int index) override;                      // Build the viewer for a row; nothing for the menu button
    const __FlashStringHelper *_getMenuItemConfigValueF(uint8_t index) override; // Note at the right of the row of the file that is not on the card

public:
    BinaryFileMenu(); // Constructor: sets title, rows and footer
};

#endif /* BINARY_FILE_MENU_H */
