# ComprehensiveFileBrowser Example

A menu of five `FileBrowser` configurations: the whole card, a browser confined to a folder, one that starts with a file selected, and two with their own list of text extensions.

## What You'll Learn

- How to confine a browser to a folder
- How to start a browser with a file selected
- How to choose which extensions open in the text viewer with `clearTextExtensions()` and `addTextExtension()`
- How to open a browser from a menu and give it the way back with `setBackScreen()`

## What It Does

The menu "FileBrowser Examples" shows the kind of each browser at the right end of its row:

| Item | Value | Browser |
| --- | --- | --- |
| Whole card | Full | The root folder, with the default text extensions `txt` and `log` |
| Logs | Confined | `/logs`, confined: it has no `..` that leads above `/logs` |
| Data | Pre-select | `/data` with `config.txt` selected; `..` leads up to the root |
| Text types | Custom | The root folder, with the text extensions `cfg`, `ini`, `cnf`, `log` and `txt` |
| Docs folder | Confined | `/docs`, confined, with the text extensions `txt`, `md` and `doc` |

- Every browser has the menu as its back screen, so its footer also shows `[M] Back`.
- The text extensions decide the viewer only. A browser lists every file, also "Docs folder"; a file whose extension is not in the list opens as a hex dump.
- The items and values are short, so that a row of text size 2 holds both on a display 320 pixels wide.
- A folder that the card does not have shows "Cannot open folder" with `[S] Retry`.

Folder and file names follow the 8.3 form the SD library works with: at most eight characters, and at most three for an extension.

## Controls

The sketch does not activate the joystick. Menu, browsers and viewers show their hints in the footer.

| Screen | Hint | Input | Action |
| --- | --- | --- | --- |
| Menu | `[^v] Move` | UP, DOWN | Select the previous or next configuration |
| Menu | `[S] Select` | SELECT, LEFT, RIGHT | Open the browser |
| Menu | | MENU | Nothing: the menu is the first screen |
| Browser | `[^v] Move` | UP, DOWN | Select the previous or next entry |
| Browser | `[S] Open` | SELECT, LEFT, RIGHT | Enter the folder or open the file |
| Browser | `[S] Retry` | SELECT | Read the card again after a card or folder error, or a shortage of memory |
| Browser | `[M] Back` | MENU | Back to the menu |
| Viewer | `[M] Back` | MENU | Back to the browser |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveFileBrowser.ino`
- An SD card (FAT16 or FAT32) with a folder `LOGS` that holds a few `.log` files, a folder `DATA` that holds `config.txt` and a folder `DOCS` with a few text files. A few files with other extensions in the root folder show the difference the fourth item makes.

## The Code

A confined browser takes its folder, no file to select, and `true`:

```cpp
browser = new (std::nothrow) FileBrowser(F("/logs"), F(""), true);
```

The list of text extensions is emptied and filled again:

```cpp
browser->clearTextExtensions();
browser->addTextExtension(F("txt"));
browser->addTextExtension(F("md"));
browser->addTextExtension(F("doc"));
```

The way back is the same for all five:

```cpp
if (browser != nullptr)
{
    browser->setBackScreen(_backToMenu);
}
return browser;
```

## See Also

- [SimpleFileBrowser](../SimpleFileBrowser/README.md): one browser on the whole card
- [FileBrowser examples](../README.md): the states of the browser and the rule for names
- [FileBrowser reference](../../../../docs/FileBrowser.md)
- [MenuScreen examples](../../MenuScreen/README.md)
