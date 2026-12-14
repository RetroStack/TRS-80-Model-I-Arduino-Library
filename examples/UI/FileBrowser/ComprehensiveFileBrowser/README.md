# ComprehensiveFileBrowser Example

A menu of six `FileBrowser` configurations: the whole card, a browser confined to a folder, one that starts with a file selected, two with their own list of text extensions, and a subclass that lists only some of the files.

## What You'll Learn

- How to confine a browser to a folder
- How to start a browser with a file selected
- How to choose which extensions open in the text viewer with `clearTextExtensions()` and `addTextExtensionF()`
- How to open a browser from a menu and give it the way back with `setBackScreen()`
- How to narrow the listing with a subclass that overrides `_isValidFile()`, and bring the subclass back from a file viewer with `_setBrowserFactory()`

## What It Does

The menu "FileBrowser Examples" shows the kind of each browser at the right end of its row:

| Item | Value | Browser |
| --- | --- | --- |
| Whole card | Full | The root folder, with the default text extensions `txt` and `log` |
| Logs | Confined | `/logs`, confined: it has no `..` that leads above `/logs` |
| Data | Pre-select | `/data` with `config.txt` selected; `..` leads up to the root |
| Text types | Custom | The root folder, with the text extensions `cfg`, `ini`, `cnf`, `log` and `txt` |
| Docs folder | Confined | `/docs`, confined, with the text extensions `txt`, `md` and `doc` |
| Text only | Filtered | The root folder, titled "Text only", through the subclass `TextOnlyBrowser`: it lists the folders and only the `.txt` and `.log` files |

- Every browser has the menu as its back screen, so MENU leads back to it, and the footer, where the display has one, also shows `[M] Back`.
- The text extensions decide the viewer only. "Docs folder" lists every file of `/docs`; a file whose extension is not in the list opens as a hex dump. What a browser lists is narrowed by a subclass, as in "Text only": a folder that has files but no folder, and none of those files is such a file, shows "No matching files" there, and a folder with nothing listed in it "Folder is empty".
- MENU in the viewer of a file that "Text only" opened leads back to a `TextOnlyBrowser`, which still leaves the other files out: the factory set with `_setBrowserFactory()` creates the browser that the viewer goes back to.
- The items and values are short, so that a row of text size 2 holds both on a display 320 pixels wide.
- A folder that the card does not have shows "Cannot open folder" with `[S] Retry`.

Folder and file names follow the 8.3 form the SD library works with: at most eight characters, and at most three for an extension.

## Controls

The sketch does not activate the joystick. Menu, browsers and viewers show their hints in the footer. A small display, such as the 128x64 and 160x128 panels the sketch offers, has no footer: there a browser or a viewer shows hints only under a message, such as an error or an empty top folder, and the sketch prints the controls on Serial at the start.

| Screen | Hint | Input | Action |
| --- | --- | --- | --- |
| Menu | `[^v] Move` | UP, DOWN | Select the previous or next configuration |
| Menu | `[S] Select` | SELECT, LEFT, RIGHT | Open the browser |
| Menu | | MENU | Nothing: the menu is the first screen |
| Browser | `[^v] Move` | UP, DOWN | Select the previous or next entry |
| Browser | `[S] Open` | SELECT, LEFT, RIGHT | Enter the folder or open the file |
| Browser | `[S] Retry` | SELECT | Read the card again after a card or folder error, or a shortage of memory, and in an empty top folder |
| Browser | `[M] Back` | MENU | Back to the menu |
| Viewer | `[M] Back` | MENU | Back to the browser |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveFileBrowser.ino`
- An SD card (FAT16 or FAT32, see [SD Cards](../../../../docs/Compatibility.md#sd-cards)) with a folder `LOGS` that holds a few `.log` files, a folder `DATA` that holds `config.txt` and a folder `DOCS` with a few text files. A few files with other extensions in the root folder show the difference the fourth and the sixth item make.
- The card this sketch expects is in the repository: copy the files it keeps in [`extras/workbench/cards/files/`](../../../../extras/workbench/README.md#the-cards), with their folders, to the root folder of the card. On a Mac, run `dot_clean -m` on the card before you eject it, as [SD Card Problems](../../../../docs/Troubleshooting.md#sd-card-problems) shows.

## The Code

A confined browser takes its folder, no file to select, and `true`:

```cpp
browser = new (std::nothrow) FileBrowser(F("/logs"), F(""), true);
```

The list of text extensions is emptied and filled again:

```cpp
browser->clearTextExtensions();
browser->addTextExtensionF(F("txt"));
browser->addTextExtensionF(F("md"));
browser->addTextExtensionF(F("doc"));
```

A subclass narrows the listing. `_isValidFile()` is asked for each file of a folder that is listed; folders are always listed:

```cpp
bool TextOnlyBrowser::_isValidFile(const String &filename)
{
    String name = filename;
    name.toLowerCase();
    return name.endsWith(F(".txt")) || name.endsWith(F(".log"));
}
```

Its constructor sets the factory that creates the browser a file viewer leads back to, so that the filter comes back as well:

```cpp
TextOnlyBrowser::TextOnlyBrowser() : FileBrowser()
{
    setTitleF(F("Text only"));
    // A file viewer leads back to a browser that the factory creates, so
    // that the filter comes back with it
    _setBrowserFactory(_create);
}

FileBrowser *TextOnlyBrowser::_create()
{
    return new (std::nothrow) TextOnlyBrowser();
}
```

The way back to the menu is the same for all six:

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
