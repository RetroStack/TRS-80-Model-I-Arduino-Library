/*
 * FileBrowserMenu.h - Screens for the ComprehensiveFileBrowser example
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef FILE_BROWSER_MENU_H
#define FILE_BROWSER_MENU_H

#include <new>
#include <M1Shield.h>
#include <FileBrowser.h>
#include <MenuScreen.h>

// Main menu for selecting different browser configurations
class FileBrowserMenu : public MenuScreen
{
public:
    FileBrowserMenu() : MenuScreen()
    {
        // Set up menu items
        const char *items[] = {
            "Browse Root Directory",
            "Browse Logs (Restricted)",
            "Browse Data (Pre-select)",
            "Browse with Custom Types",
            "Browse Documents Only"};
        setMenuItems(items, 5);

        setTitleF(F("FileBrowser Examples"));

        // This menu is the first screen: there is nothing for the menu button
        // to exit to, so the footer does not offer it
        const char *buttons[] = {"Select >"};
        setButtonItems(buttons, 1);
    }

protected:
    Screen *_getSelectedMenuItemScreen(int index) override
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
            browser = new (std::nothrow) FileBrowser("/logs", "", true);
            break;

        case 2:
            // Browse data directory and pre-select "config.txt"
            browser = new (std::nothrow) FileBrowser("/data", "config.txt");
            break;

        case 3:
            // Custom file type configuration
            browser = new (std::nothrow) FileBrowser("/");
            if (browser != nullptr)
            {
                browser->clearTextExtensions();
                browser->addTextExtension("cfg");
                browser->addTextExtension("ini");
                browser->addTextExtension("conf");
                browser->addTextExtension("log");
                browser->addTextExtension("txt");
            }
            break;

        case 4:
            // Documents-only browser (restricted to documents folder)
            browser = new (std::nothrow) FileBrowser("/documents", "", true);
            if (browser != nullptr)
            {
                browser->clearTextExtensions();
                browser->addTextExtension("txt");
                browser->addTextExtension("md");
                browser->addTextExtension("doc");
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

    // Where the menu button leads from a browser: a fresh menu
    static Screen *backToMenu(void *)
    {
        return new (std::nothrow) FileBrowserMenu();
    }

    const char *_getMenuItemConfigValue(uint8_t index) override
    {
        switch (index)
        {
        case 0:
            return "Full Access";
        case 1:
            return "Restricted";
        case 2:
            return "Pre-select";
        case 3:
            return "Custom Types";
        case 4:
            return "Docs Only";
        default:
            return nullptr;
        }
    }
};

#endif /* FILE_BROWSER_MENU_H */
