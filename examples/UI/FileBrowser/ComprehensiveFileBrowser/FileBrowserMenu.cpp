/*
 * FileBrowserMenu.cpp - Screens for the ComprehensiveFileBrowser example
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "FileBrowserMenu.h"
#include <FileBrowser.h>
#include <new>

FileBrowserMenu::FileBrowserMenu() : MenuScreen()
{
    // Set up menu items
    const __FlashStringHelper *items[] = {
        F("Browse Root Directory"),
        F("Browse Logs (Restricted)"),
        F("Browse Data (Pre-select)"),
        F("Browse with Custom Types"),
        F("Browse Documents Only")};
    setMenuItemsF(items, 5);

    setTitleF(F("FileBrowser Examples"));

    // The footer needs no setup: the menu shows the hints for its controls
    // there, "[^v] Move" and "[S] Select". This menu is the first screen: no
    // back screen is set, so the footer does not offer the menu button.
}

Screen *FileBrowserMenu::_getSelectedMenuItemScreen(int index)
{
    FileBrowser *browser = nullptr;

    switch (index)
    {
    case 0:
        // Basic browsing from root
        browser = new (std::nothrow) FileBrowser();
        break;

    case 1:
        // Browse logs directory with root restriction
        // User cannot navigate above /logs directory
        browser = new (std::nothrow) FileBrowser(F("/logs"), F(""), true);
        break;

    case 2:
        // Browse data directory and pre-select "config.txt"
        browser = new (std::nothrow) FileBrowser(F("/data"), F("config.txt"));
        break;

    case 3:
        // Custom file type configuration
        browser = new (std::nothrow) FileBrowser(F("/"));
        if (browser != nullptr)
        {
            browser->clearTextExtensions();
            browser->addTextExtension(F("cfg"));
            browser->addTextExtension(F("ini"));
            browser->addTextExtension(F("conf"));
            browser->addTextExtension(F("log"));
            browser->addTextExtension(F("txt"));
        }
        break;

    case 4:
        // Documents-only browser (restricted to documents folder)
        browser = new (std::nothrow) FileBrowser(F("/documents"), F(""), true);
        if (browser != nullptr)
        {
            browser->clearTextExtensions();
            browser->addTextExtension(F("txt"));
            browser->addTextExtension(F("md"));
            browser->addTextExtension(F("doc"));
        }
        break;
    }

    // The menu button in the browser comes back to this menu. A menu
    // button on this menu arrives here as index -1 and opens nothing.
    if (browser != nullptr)
    {
        browser->setBackScreen(backToMenu);
    }
    return browser;
}

Screen *FileBrowserMenu::backToMenu(void *)
{
    return new (std::nothrow) FileBrowserMenu();
}

const __FlashStringHelper *FileBrowserMenu::_getMenuItemConfigValueF(uint8_t index)
{
    switch (index)
    {
    case 0:
        return F("Full Access");
    case 1:
        return F("Restricted");
    case 2:
        return F("Pre-select");
    case 3:
        return F("Custom Types");
    case 4:
        return F("Docs Only");
    default:
        return nullptr;
    }
}
