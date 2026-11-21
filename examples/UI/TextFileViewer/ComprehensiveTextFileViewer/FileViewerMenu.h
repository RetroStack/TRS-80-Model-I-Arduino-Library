/*
 * FileViewerMenu.h - Screens for the ComprehensiveTextFileViewer example
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef FILE_VIEWER_MENU_H
#define FILE_VIEWER_MENU_H

#include <new>
#include <M1Shield.h>
#include <TextFileViewer.h>
#include <MenuScreen.h>

class FileViewerMenu : public MenuScreen
{
public:
    FileViewerMenu() : MenuScreen()
    {
        setTitleF(F("File Viewer"));

        // Menu items for different file types
        const char *menuItems[] = {
            "View README.TXT",
            "View CONFIG.TXT",
            "View DEBUG.LOG",
            "View SYSTEM.INI"};

        setMenuItems(menuItems, 4);

        // This menu is the first screen: there is nothing for the menu button
        // to exit to, so the footer does not offer it
        const char *buttons[] = {"[<>] Select"};
        setButtonItems(buttons, 1);
    }

protected:
    Screen *_getSelectedMenuItemScreen(int index) override
    {
        switch (index)
        {
        case 0:
            return createFileViewer("readme.txt", F("README File"), false);
        case 1:
            return createFileViewer("config.txt", F("Configuration"), false);
        case 2:
            return createFileViewer("debug.log", F("Debug Log"), true); // Auto-paging for logs
        case 3:
            return createFileViewer("system.ini", F("System Settings"), false);
        }
        return nullptr;
    }

private:
    // Where the menu button leads from a viewer: a fresh file menu
    static Screen *backToMenu(void *)
    {
        return new (std::nothrow) FileViewerMenu();
    }

    TextFileViewer *createFileViewer(const char *filename, const __FlashStringHelper *title, bool autoPaging)
    {
        TextFileViewer *viewer = new (std::nothrow) TextFileViewer(filename);
        if (viewer == nullptr)
        {
            return nullptr; // Out of memory: stay on the menu
        }

        // The menu button in the viewer comes back to this menu
        viewer->setBackScreen(backToMenu);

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
};

// Enhanced TextFileViewer with custom features
//
// It needs no timer of its own to follow a log file: with auto-paging on,
// TextFileViewer looks at the file once a second and shows its last page
// when it has grown. That redraw comes through _drawContent() below.
class EnhancedTextFileViewer : public TextFileViewer
{
private:
    bool showStatus;

public:
    EnhancedTextFileViewer(const char *filename) : TextFileViewer(filename)
    {
        showStatus = true;
    }

    void setShowStatus(bool show)
    {
        showStatus = show;
    }

protected:
    void _drawContent() override
    {
        // Draw the file content
        TextFileViewer::_drawContent();

        // Add status information if enabled
        if (showStatus)
        {
            drawStatusInfo();
        }
    }

private:
    void drawStatusInfo()
    {
        Adafruit_GFX &gfx = M1Shield.getGFX();
        
        uint16_t y = _getContentTop() + _getContentHeight() - 20;
        uint16_t x = _getContentLeft() + 5;

        // Status background
        gfx.fillRect(x - 2, y - 2, 200, 16, M1Shield.convertColor(0x2104)); // Dark background

        // Status text
        String status = "Page " + String(getCurrentPage()) + "/" + String(getTotalPages());
        if (isAutoPagingEnabled())
        {
            status += " [AUTO]";
        }

        gfx.setTextColor(M1Shield.convertColor(0xFFE0)); // Yellow text
        gfx.setTextSize(1);
        gfx.setCursor(x, y);
        gfx.print(status);
    }
};

#endif /* FILE_VIEWER_MENU_H */
