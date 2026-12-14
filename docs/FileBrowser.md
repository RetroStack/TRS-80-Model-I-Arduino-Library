# FileBrowser

`FileBrowser` is a [MenuScreen](MenuScreen.md) that lists the folders and files of the SD card in the slot of the shield. It moves from folder to folder and opens a file in a viewer: a [TextFileViewer](TextFileViewer.md) for a file with a text extension, a [BinaryFileViewer](BinaryFileViewer.md) for every other one. It needs no subclass: a sketch creates one with `new (std::nothrow) FileBrowser()` and hands it to `M1Shield.setScreen()`, which owns it from then on. The browser mounts the card itself, through [SDCard](SDCard.md), when it opens.

The SD library knows files and folders by their 8.3 names: up to 8 characters, a dot and up to 3. Every folder, file and extension a sketch names to the browser has to be one of those. `/DOCS` can be found, `/documents` cannot.

## Table of Contents

- [Constructor](#constructor)
  - [A Path That Names a File](#a-path-that-names-a-file)
  - [Restricting the Browser to a Folder](#restricting-the-browser-to-a-folder)
- [Text Extensions](#text-extensions)
- [Folders](#folders)
  - [bool navigateToDirectory(String directory)](#bool-navigatetodirectorystring-directory)
  - [String getCurrentDirectory() const](#string-getcurrentdirectory-const)
  - [bool reloadDirectory()](#bool-reloaddirectory)
- [The Listing](#the-listing)
  - [Header](#header)
  - [How Many Entries Fit](#how-many-entries-fit)
- [States and Input](#states-and-input)
- [Opening a File](#opening-a-file)
- [Subclassing](#subclassing)
  - [virtual bool \_isValidFile(const String &filename)](#virtual-bool-_isvalidfileconst-string-filename)
  - [void \_setBrowserFactory(BrowserFactory factory)](#void-_setbrowserfactorybrowserfactory-factory)
  - [Overrides of the Browser](#overrides-of-the-browser)
- [Notes](#notes)
- [Example](#example)
  - [A Restricted Browser Behind a Menu](#a-restricted-browser-behind-a-menu)
- [See Also](#see-also)

## Constructor

```cpp
explicit FileBrowser(String directoryOrPath = "/", String targetFile = "", bool restrictToRoot = false);
explicit FileBrowser(const char *directoryOrPath, const char *targetFile = nullptr, bool restrictToRoot = false);
explicit FileBrowser(const __FlashStringHelper *directoryOrPath, const __FlashStringHelper *targetFile = nullptr, bool restrictToRoot = false);
explicit FileBrowser(decltype(nullptr), const char *targetFile = nullptr, bool restrictToRoot = false);
~FileBrowser();
```

The browser keeps its paths in `String` objects whichever form it is given: a C string or an `F()` text is copied into one. A call with string literals takes the C string form, and one with `F()` texts the flash form; a call that mixes the two takes the `String` form. A null `targetFile` selects nothing, as an empty one does. `FileBrowser(nullptr)` starts at the top of the card, as a path without text does, and a restricted browser given `nullptr` has no root it can use.

- **`directoryOrPath`** is the folder the browser starts in. `.` and `..` segments are resolved and repeated slashes dropped, and a path is always taken from the top of the card: `LOGS` is `/LOGS`.
- **`targetFile`** is the name of an entry of that folder that is selected when the browser opens. Upper and lower case do not matter. When the folder has no such entry, the first row is selected.
- **`restrictToRoot`** confines the browser to the folder; see [below](#restricting-the-browser-to-a-folder).

The constructor reads nothing from the card. It sets the title "File Browser", which `setTitle()` replaces, and the two built-in [text extensions](#text-extensions). Without the memory for them the list stays empty, every file opens in a `BinaryFileViewer` until extensions are added, and an error line says so; it is skipped and counted while less than `ALLOC_FAILURE_LOG_STACK` (800) bytes are free between the heap and the stack, as every line about a failed allocation is (see [ILogger](ILogger.md#notes)). What the constructor logs goes to the logger of `M1Shield`, because the browser has no logger of its own yet. The destructor frees the listing and the extensions.

| Created with                               | Starts in | Selected   | Can leave the folder |
| ------------------------------------------ | --------- | ---------- | -------------------- |
| `FileBrowser()`                            | `/`       | First row  | Nothing to leave     |
| `FileBrowser(F("/LOGS"))`                  | `/LOGS`   | First row  | Yes                  |
| `FileBrowser(F("/LOGS"), F("BOOT.LOG"))`   | `/LOGS`   | `BOOT.LOG` | Yes                  |
| `FileBrowser(F("/LOGS/BOOT.LOG"))`         | `/LOGS`   | `BOOT.LOG` | Yes                  |
| `FileBrowser(F("/LOGS"), F(""), true)`     | `/LOGS`   | First row  | No                   |

### A Path That Names a File

When `targetFile` is empty and the last part of `directoryOrPath` has a dot in it, and is neither `.` nor `..`, the path is taken for that of a file: the browser starts in the folder the file is in and selects the file. An unrestricted browser does not ask the card about it: if the path names a folder with a dot in its name, that folder is selected in the folder above it. A restricted browser asks the card; see below.

### Restricting the Browser to a Folder

With `restrictToRoot` the folder given is the root of the browser. The root has no `..` entry, `navigateToDirectory()` refuses every path outside it, and the header shows the title there. Paths are compared part by part, so a root of `/LOGS` does not hold `/LOGS2`. The root and every folder a sketch names are kept in capitals, as the card lists its names, so a root given as `/logs` is `/LOGS` and holds `/LOGS/2026` however a sketch writes it. The restriction lasts through a visit to a file viewer and back.

Without `restrictToRoot` the root is `/`, the top of the card.

- **A root that cannot be used.** An empty path, a path with a `..` segment and a path of more than 127 characters are refused. The constructor logs an error that names it, such as `FileBrowser[File Browser]: FileBrowser(): '/A/../B' cannot be a root folder; nothing is listed`. The browser then opens, shows a message in place of the listing and lists nothing; it never falls back to the whole card. Nothing can be selected, and MENU leads to the back screen.
- **A path that may name a file.** Here the card decides, when the browser first lists a folder. If the path is a folder, it is the root. If it is a file, the folder it is in is the root and the file is selected. If the card has nothing by that name, the browser says that the root is invalid, and the card is asked again on SELECT and on the next `reloadDirectory()`.

## Text Extensions

```cpp
bool addTextExtension(String extension);
bool addTextExtension(const char *extension);
bool addTextExtensionF(const __FlashStringHelper *extension);
void clearTextExtensions();
bool resetTextExtensions();
bool setTextExtensions(const String *extensions, uint8_t count);
```

The list of text extensions decides which viewer a file opens in. It does not filter the listing. A file is a text file when what follows the last dot of its name is in the list; upper and lower case do not matter. A file without a dot is never one. The built-in list is `log` and `txt`.

An extension is given without the dot; one leading dot is taken off, so `.bas` is stored as `bas`. With 8.3 names it has 3 characters at most: a longer one, such as `json`, never matches a file. It is stored all the same, and the browser logs a warning that no 8.3 name ends in it.

- **`addTextExtension()`** adds an extension to the list, in lower case, unless the list has it already; `addTextExtensionF()` takes it from flash. The list holds 255 extensions at most. An extension that the list has no room or no memory for, or whose copy failed, is not added, and the browser logs an error that it cannot be stored. It returns `true` when the list has the extension afterwards, also when it had it already, and `false` when it is not added. For one that found no memory the error is skipped, and counted, while less than `ALLOC_FAILURE_LOG_STACK` (800) bytes are free between the heap and the stack, as every line about a failed allocation is (see [ILogger](ILogger.md#notes)).
- **`clearTextExtensions()`** empties the list. Every file then opens in a `BinaryFileViewer`, until extensions are added again; the built-in ones do not come back by themselves.
- **`resetTextExtensions()`** puts `log` and `txt` in place of whatever the list holds and returns `true`. Without the memory for two entries the list stays as it is, and it returns `false`.
- **`setTextExtensions()`** replaces the list with lower-case copies of `count` strings, each without one leading dot, and warns of each entry of more than 3 characters. A null array changes nothing and returns `false`, and a count of 0 empties the list. When memory is short, the list takes as many of them as it had room for before the call; an entry whose copy failed is left out. The browser then logs an error with the number of entries it could not store, which is skipped and counted in the same way while less than 800 bytes are free, and returns `false`; it returns `true` when it stored every entry. Entries that are given twice are stored twice.

A change holds from the next file that is opened. The list goes with the browser through a file viewer and back.

```cpp
#include <new>
#include <FileBrowser.h>
#include <M1Shield.h>

void showSourceBrowser() {
    FileBrowser *browser = new (std::nothrow) FileBrowser(F("/SRC"));
    if (browser != nullptr) {
        browser->addTextExtensionF(F("bas")); // log, txt and bas open as text

        String extensions[] = {"asm", "cfg", "txt"};
        browser->setTextExtensions(extensions, 3); // Only these three now

        browser->clearTextExtensions(); // Everything opens as a hex dump
        browser->resetTextExtensions(); // log and txt again
    }
    M1Shield.setScreen(browser); // Refuses a null pointer and keeps the current screen
}
```

## Folders

### `bool navigateToDirectory(String directory)`

```cpp
bool navigateToDirectory(String directory);
bool navigateToDirectory(const char *directory);
bool navigateToDirectoryF(const __FlashStringHelper *directory);
```

Goes to a folder and lists it, on an open browser. `..` is the folder above the current one, a path that starts with `/` is taken from the top of the card, and anything else from the current folder. Returns `true` when the folder is listed. Otherwise the browser stays in the folder it was in and the result is `false`:

- the browser has no root it can use
- the path has no text: `nullptr`, or a `String` that found no memory
- the folder lies outside the root of a restricted browser; a notification says so
- the card has no folder by that name, or cannot be mounted; a notification says which of the two. The folder is opened through [`SDCard.open()`](SDCard.md#card-swaps), so a card that was pulled and put back since it was mounted is mounted again and the folder entered
- the path of the folder, or of the folder above for `..`, could not be copied or built for want of memory; a notification says "Out of memory"
- the folder cannot be listed; the reason takes the place of the listing (see [States and Input](#states-and-input))

A path of more than 127 characters, once `.` and `..` are resolved, is refused like a folder the card does not have, and the notification says that the folder cannot be opened. Given to the constructor of an unrestricted browser, such a path stands for `/`, the top of the card, and the constructor logs a warning that names it: `FileBrowser[File Browser]: FileBrowser(): '/...' is too long; the browser starts at /`.

A folder outside the root, one the card does not have or cannot be asked for, and a path too long also write a debug line with the path as the browser built it, in front of the notification, such as `FileBrowser[File Browser]: _navigateToDirectory(): '/NOPE' is not entered`. A path that was too long is named as it was given.

### `String getCurrentDirectory() const`

Returns the path of the current folder from the top of the card, in capitals, without a slash at its end, and `/` for the top itself. It is empty for a browser whose root cannot be used.

### `bool reloadDirectory()`

Mounts the card again and lists the current folder again. The entry that was selected is selected again when the folder still has one of that name; otherwise the first row is. Where nothing was listed before, because the card could not be read when the browser opened, the file the browser was given to select is selected, also one that a root naming a file turned out to be. That file is selected once, by the first listing that succeeds, and never again in another folder. A first listing that a move makes, such as MENU to the folder above or `navigateToDirectory()`, does not select it and uses it up all the same. A folder that cannot be listed shows the reason in place of the listing. This is what SELECT does while the browser shows a reason it can try again or an empty top folder, and what a sketch calls after it has written a file to the folder. It returns `true` when the folder is listed, and `false` when the reason is shown instead.

## The Listing

A folder is listed in this order: the `..` entry, the folders, the files. Folders and files are each sorted by name, without regard to case.

- **`..`** leads to the folder above. It is there wherever the browser may go up: not at the top of the card, and not at the root of a restricted browser.
- **Metadata entries.** The SD library leaves out `.` and `..` and lists every other entry by its 8.3 short name. The short name of a long name that starts with a dot has no dot in front, so such an entry is listed. On a card a Mac has written, `.fseventsd` shows as `FSEVEN~1`, `.Trashes` as `TRASHE~1`, and the `._` twin the Mac writes beside a file or folder, `._notes.txt` beside `notes.txt`, under a short name such as `_NOTE~2.TXT`. A card Windows has used lists `System Volume Information` as `SYSTEM~1`. A twin holds no text, opens as unreadable bytes in a viewer and takes a place in the listing. [Troubleshooting](Troubleshooting.md#sd-card-problems) says how to remove them, and [`_isValidFile()`](#virtual-bool-_isvalidfileconst-string-filename) can leave the twins out; the folders are always listed.
- **Filtered files.** A subclass can leave files out; see [`_isValidFile()`](#virtual-bool-_isvalidfileconst-string-filename). A folder that has files and no folder, and whose files are all left out, shows one gray row that says "No matching files", below the `..` entry where there is one, in place of the row of an empty folder and like it.
- **Sizes.** The right end of a row shows the size of the file in whole bytes, kilobytes or megabytes, rounded down, with `B`, `K` or `M` behind the number. A folder and the `..` entry carry a mark of their own there.
- **An empty folder** shows one gray row that says "Folder is empty", below the `..` entry where there is one. That row cannot be selected. In an empty top folder, which has no `..` entry, SELECT reads the card again; see [States and Input](#states-and-input).

Activating an entry opens it: a folder is entered, `..` goes up and selects the folder that was left, and a file opens in its [viewer](#opening-a-file). While the card is read for a folder, the progress bar of the screen shows how far the listing has come, and is empty again when the rows are shown.

### Header

At its root the browser shows its title in the header. Below the root the header shows where the browser is: the path of the current folder from the top of the card. `getTitle()` returns the title at any depth.

The path is shown whole wherever it fits, at a smaller text size where it has to. One that is too long at text size 1 keeps its end, because the last folders say where the browser is. Three dots stand for the part that is cut, and what follows them starts at a folder wherever one fits: `/GAMES/ARCADE/SET1/DISK2` reads `.../SET1/DISK2` on a display 128 pixels wide. Each display gets the cut that fits its own header.

A folder with more rows than a page holds shows the [position](MenuScreen.md#position-in-the-header) of the selection at the right end of the header, as `n/N`. The `..` entry and the row of an empty folder count as rows.

### How Many Entries Fit

- **255 rows at most**, the `..` entry included, because a row index is a `uint8_t`.
- **What the heap has room for.** Before it reads a folder, the browser asks the heap for one block of 512 bytes and 45 bytes for each entry, through `heapHasRoom()` of `utils.h`, and lists as many entries as that succeeds for. On a Mega 2560 this is the limit that is met first: with 6 KB of free heap about 120 entries. The figures are the constants of `src/FileBrowser.cpp`; the 120 is computed from them, not measured.
- **A listing that is cut short** shows the entries that fit, and a notification says how many of how many are shown. The rows that are shown work as always. When a filter has left files out, or memory ran out while the rows were made, the notification only says that some are missing.
- **No memory for a single entry** shows a message in place of the listing.

## States and Input

The browser takes the input of a [MenuScreen](MenuScreen.md#selection-and-input): UP and DOWN move the selection, and SELECT, the joystick press, LEFT and RIGHT activate the selected entry. MENU leads to the back screen where one is set with [`setBackScreen()`](ContentScreen.md#back-navigation). Where none is, MENU goes to the folder above, as the `..` entry does, and selects the folder it left; it does nothing at the top of the card and at the root of a browser that is confined to it.

What the content area shows, and what the controls do, depends on the state the browser is in:

| State                                                                                                                          | Content area                       | SELECT                   | MENU                                                                                                       | Footer hints                                    |
| ------------------------------------------------------------------------------------------------------------------------------ | ---------------------------------- | ------------------------ | ---------------------------------------------------------------------------------------------------------- | ----------------------------------------------- |
| The card is being read and there are no rows to show                                                                           | A note that the browser is loading | Not read                 | Not read                                                                                                   | None                                            |
| A folder is listed                                                                                                             | The rows                           | Opens the selected entry | Back screen, or the folder above                                                                           | `[M] Back` or `[M] Up`, `[^v] Move`, `[S] Open` |
| A folder with a `..` entry is empty                                                                                            | `..`, and the row that says so     | Opens `..`               | Back screen, or the folder above                                                                           | `[M] Back` or `[M] Up`, `[S] Open`              |
| The top folder is empty: the top of the card, or the root of a confined browser                                                | The row that says so               | Reads the card again     | Back screen                                                                                                | `[M] Back` where one is set, `[S] Retry`        |
| No card answers, the card fails or holds no FAT volume, it lacks the folder or the root, or there is no memory for the listing | A message                          | Reads the card again     | Back screen, or the folder above                                                                           | `[M] Back` or `[M] Up`, `[S] Retry`             |
| The root cannot be used, or its path could not be copied                                                                       | A message                          | Nothing                  | Back screen                                                                                                | `[M] Back`                                      |
| The path of the folder to list could not be copied                                                                             | "Out of memory"                    | Nothing                  | Back screen; without one, the top of the card, which a confined browser refuses with "Outside root folder" | `[M] Back` or `[M] Up`                          |

- **Loading.** The note shows before the first listing, and when the card is read again from one of the messages. On a change of folder and on `reloadDirectory()` the rows that are shown stay until the new ones take their place.
- **Reading the card again.** SELECT, or the press of the joystick, does what `reloadDirectory()` does. After a message the loading note shows meanwhile, so that the press is seen to do something even when it ends with the same message. In an empty top folder no row leads anywhere and MENU has no folder above to go to, so SELECT reads the card there too, and a card that was filled meanwhile is listed. The row that says the folder is empty stays while the card is read, and the progress bar moves. LEFT and RIGHT do nothing in either state.
- **What the card is.** Where nothing is mounted, as when the browser opens without a card or after a card that could not be mounted, the browser asks the card what it is with [`SDCard.getStatus()`](SDCard.md#card-status), which mounts a card that answers and holds a FAT volume. The message then tells an empty slot, "No SD card", from a card that answers and gives up in its initialisation, "SD card not working", and from one without a FAT16 or FAT32 volume that the SD library reads, such as an exFAT or an unformatted card or one with a GUID partition map ([SD Cards](Compatibility.md#sd-cards)), "Card not FAT16/32"; after a card was pulled during a write, that message can also stand for a good card until reset ([Card Swaps](SDCard.md#card-swaps)). An empty slot costs its two seconds once, as a mount does; a card in the slot is initialised once more than by a mount alone. Where a mount is remembered, the browser mounts the card again, and a failure there shows "No SD card" whatever the cause; nothing is mounted afterwards, so SELECT then names it. A folder that a move cannot reach for want of a card is notified as "No SD card".
- **A button held on a folder** enters it once. The button or the direction of the stick then sends nothing more until it is let go, so that its repeat does not act on the entry for the folder above and go back and forth; see [`dropHeldInput()`](M1Shield.md#joystick-input).
- **A folder that cannot be read** leaves the browser at the folder it was in, so that the header and `reloadDirectory()` go with a folder that could be read.
- **Hints.** `[M] Back` is shown only where a back screen is set, `[M] Up` where none is and a folder is above, `[^v] Move` only where another entry can be selected, and `[S] Retry` while SELECT reads the card again: after a message and in an empty top folder. A display narrower than 264 pixels shows the compact form, a small display has no footer and shows the hints of an error under its message, in the order of the footer: `[M]Back` where a back screen is set or `[M]Up` where none is and a folder is above, then `[S]Retry` where SELECT reads the card again, and those of an empty top folder on the line under the row that says it is empty, or that no file matches. Both lines hold whole hints only and take a second line where they need one, as [ContentScreen](ContentScreen.md#error-state) describes. The line of an empty top folder follows its hints at once, as for a back screen set while it shows. Labels set with `setButtonItems()` take the place of the hints, as on every [MenuScreen](MenuScreen.md#footer-hints). The footer follows a change of folder in the frame that draws the new rows, and a step within a folder leaves it as it is. The browser names `[M] Up` with [`_setMenuButtonHint()`](MenuScreen.md#protected-members) each time it sets the rows of a folder.

## Opening a File

Activating a file creates its viewer, a `TextFileViewer` for a [text extension](#text-extensions) and a `BinaryFileViewer` otherwise, and returns it to `M1Shield`, which deletes the browser when the viewer takes over. The viewer logs to the logger of the browser, from before it opens. What its constructor logs goes to the logger of `M1Shield`, which the viewer has until the browser gives it its own.

The viewer is given a back screen that builds the browser again. MENU in the viewer therefore leads back to a browser with the same root and restriction, in the same folder, with the file selected, and with the text extensions, the title, the button labels, the logger and the back screen the first one had. Labels that were cleared with `clearButtonItems()` are not carried: the browser that comes back shows its hints. A title or labels that cannot be copied for lack of memory are left out, and the browser that comes back has those of its constructor; it takes the logger first, so the error that says so goes to the logger the first browser had.

- **A subclass comes back as itself** when it has told the browser how to create one of its class, with [`_setBrowserFactory()`](#void-_setbrowserfactorybrowserfactory-factory). One that has not returns as a plain `FileBrowser` with that configuration: its overrides, [`_isValidFile()`](#virtual-bool-_isvalidfileconst-string-filename) among them, are gone.
- **No memory for the path of the file.** A path to the file that cannot be built for want of memory opens nothing: a notification says "Out of memory", and the browser stays.
- **No memory for the viewer.** A notification says so, and the browser stays. An error line says so as well: `FileBrowser[File Browser]: _getSelectedMenuItemScreen(): cannot allocate the viewer or its way back`.
- **No memory for the way back.** A restricted browser does not open the file then, and neither does one with a browser factory, because the way back would lead to a plain browser that is confined to nothing; it logs the error line above. Any other opens it, and MENU in the viewer leads to a new browser of the whole card, with none of the settings of the first; an error line ends in `cannot allocate the way back; MENU leads to a browser of the whole card`.
- **The error lines** of both are skipped and counted while less than 800 bytes are free between the heap and the stack, as every line about a failed allocation is.

## Subclassing

### `virtual bool _isValidFile(const String &filename)`

Whether a file is listed. The default returns `true` for every file; a subclass overrides it to narrow the listing.

- It is asked once for each file of a folder, every time the folder is listed.
- `filename` is the name of the file without its path, as the card reports it. `getCurrentDirectory()` is the folder that is being listed.
- It is not asked about folders or `..`, which are always listed, so that every folder stays in reach. It is asked about every file the SD library reports, the twins a Mac writes among them.
- In a folder with more entries than fit, the files behind the last one that found room are not asked about.

```cpp
#include <new>
#include <FileBrowser.h>

// Lists the cassette images of the card and nothing else
class TapeBrowser : public FileBrowser {
private:
    static FileBrowser *create() {
        return new (std::nothrow) TapeBrowser();
    }

protected:
    bool _isValidFile(const String &filename) override {
        String name = filename;
        name.toLowerCase();
        return name.endsWith(F(".cas"));
    }

public:
    TapeBrowser() : FileBrowser(F("/TAPES")) {
        setTitleF(F("Tapes"));
        _setBrowserFactory(create); // A file viewer leads back to a TapeBrowser
    }
};
```

`create()` and the call of `_setBrowserFactory()` are what bring the filter back from a [file viewer](#opening-a-file); see below.

The twins a Mac writes beside files and folders of your own have short names that start with an underscore and hold a `~`. A filter that leaves those out keeps the listing of such a card to the files that were put there; a file of your own whose short name has both is left out as well:

```cpp
#include <new>
#include <FileBrowser.h>

// Lists every file but the twins a Mac writes, such as _NOTE~2.TXT
class CardBrowser : public FileBrowser {
private:
    static FileBrowser *create() {
        return new (std::nothrow) CardBrowser();
    }

protected:
    bool _isValidFile(const String &filename) override {
        return !(filename.charAt(0) == '_' && filename.indexOf('~') >= 0);
    }

public:
    CardBrowser() {
        _setBrowserFactory(create);
    }
};
```

The sixth item of [ComprehensiveFileBrowser](../examples/UI/FileBrowser/ComprehensiveFileBrowser/README.md) opens a browser of this kind, `TextOnlyBrowser`, which lists the folders and only the `.txt` and `.log` files, and comes back from a viewer as itself.

### `void _setBrowserFactory(BrowserFactory factory)`

```cpp
typedef FileBrowser *(*BrowserFactory)();
```

Sets the function that creates the browser a [file viewer](#opening-a-file) leads back to. `M1Shield` deletes the browser when a viewer takes over, so the way back creates a new one. Without a factory that is a plain `FileBrowser`, which has none of the overrides of a subclass: it lists every file again. A subclass calls this in its constructor, with a function that creates an object of its own class.

- **`factory`** takes no arguments and returns a new browser, created with `new (std::nothrow)`, or `nullptr` without the memory for one; the viewer then stays, says "Out of memory" in a notification and has no way back any more (see [Back Navigation](ContentScreen.md#back-navigation)). A static member function, as above, may call a constructor that is not public. `nullptr` in place of a function asks for a plain `FileBrowser` again.
- **What the new browser is given.** The browser the factory returns takes the root and its restriction, the folder, the selected file, the text extensions, the title, the button labels, the logger, the back screen and the factory of the browser that was left, in place of what its constructor set of them. The factory therefore has nothing to carry over.
- **What it is not given.** Members that a subclass adds are as its constructor leaves them.

### Overrides of the Browser

`FileBrowser` implements the hooks of its base classes. A subclass that overrides one of them calls the `FileBrowser` method for everything it does not handle itself.

```cpp
Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
bool open() override;
void _drawContent() override;
void _drawFooter() override;
const char *_getHeaderText(char *buffer, uint8_t size) const override;
bool _isMenuItemEnabled(uint8_t index) const override;
Screen *_getSelectedMenuItemScreen(int index) override;
const char *_getMenuItemConfigValue(uint8_t index) override;
```

- **`actionTaken()`** (public) reads the card again on SELECT while the browser shows a reason that reading again can change, and in an empty top folder, and hands everything else to `MenuScreen`.
- **`open()`** (public) opens the screen with the loading note, mounts the card again and lists the start folder. It returns `true` also when the folder cannot be listed: the browser is open and says why.
- **`_drawContent()`** draws the rows, or the loading note while the card is read and there are none.
- **`_drawFooter()`** draws the hints of the [state](#states-and-input) the browser is in.
- **`_getHeaderText()`** returns the title at the root and the fitted path below it.
- **`_isMenuItemEnabled()`** returns `false` for the row of an empty folder.
- **`_getSelectedMenuItemScreen()`** enters a folder and returns `nullptr`, or returns the viewer of a file. For -1, MENU on a browser without a back screen, it goes to the folder above where there is one and returns `nullptr`.
- **`_getMenuItemConfigValue()`** returns the size text of a file, or the mark of a folder.

The rows are the menu items of the browser, and a row has the index of its entry. Do not call `setMenuItems()` or `clearMenuItems()` on a browser.

## Notes

- **8.3 names.** Names appear in the listing as the SD library reports them, in their short form and in capitals. A name a sketch passes, a folder, a `targetFile` or an extension, has to fit that form; a folder is taken in capitals.
- **The card is mounted again** each time the browser opens and on every `reloadDirectory()`, because a card that was swapped could otherwise go unnoticed; see [Card Swaps](SDCard.md#card-swaps). With nothing mounted, `SDCard.getStatus()` mounts it and says what stands in the way; see [What the card is](#states-and-input). Entering a folder reuses the mount once the card has answered: the folder is opened through `SDCard.open()`, which reads one byte of it and mounts the card again when that fails. That byte can come from the block the SD library still holds, so a folder that lists nothing on a reused mount is read once more on a fresh one. An empty folder therefore costs a mount each time it is entered.
- **Every `File` is closed,** also one that did not open: the SD library allocates a block for the top folder even when it cannot open it, as on a FAT32 card that no longer answers.
- **Time.** A folder is read twice, once to count its entries and once to keep them, and then sorted with a bubble sort, whose time grows with the square of the number of entries. No button is read meanwhile. Not measured on a card.
- **Memory.** A `FileBrowser` is 96 bytes, as the compiler counts them for the Mega 2560. Each listed entry takes 11 bytes, two copies of its name on the heap and 2 bytes in the list of rows. All of that is freed before the next folder is read, and when the browser is deleted.
- **Logging.** An entry that is activated writes a debug line of `MenuScreen`, such as `MenuScreen[File Browser]: actionTaken(): item 2 'BOOT.LOG' activated`; MENU writes none. A notification writes an info line, such as `ContentScreen[File Browser]: notify(): 'Showing 120 of 300' for 3000 ms`. A folder that cannot be listed writes a warning with the message and a debug line with its path: `ContentScreen[File Browser]: _setErrorState(): 'Cannot open folder' is shown in place of the content` and `FileBrowser[File Browser]: _showDirectory(): '/GAMES' is not listed`. For "Out of memory" both are skipped while less than 800 bytes are free between the heap and the stack, and so is the info line of a notification that says it, which a viewer that finds no memory brings. A folder that is listed in place of such a message writes an info line, such as `FileBrowser[File Browser]: _showDirectory(): '/GAMES' is listed again`. A folder that is not entered writes a debug line with its path in front of the notification, such as `FileBrowser[File Browser]: _navigateToDirectory(): '/NOPE' is not entered`. What the constructor logs, a root it refuses, a path too long or no memory for the text extensions, goes to the logger of `M1Shield`. The viewer of a file that is opened writes its lines to the same logger, such as `TextFileViewer[ZORK.TXT]: _showProblem(): '/GAMES/ZORK.TXT' is not shown`. What the card is, where the browser asked it, is in the message and so in its warning, such as `ContentScreen[File Browser]: _setErrorState(): 'Card not FAT16/32' is shown in place of the content`; no line of its own is written, and the card is not asked again for one.

## Example

A browser for the whole card that also opens BASIC listings as text.

```cpp
#include <new>
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>
#include <FileBrowser.h>

Display_ST7789_320x240 displayProvider;

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }
    M1Shield.activateJoystick(); // The stick moves and opens like the buttons

    // Created here, not as a global: M1Shield owns the screen from now on
    FileBrowser *browser = new (std::nothrow) FileBrowser();
    if (browser != nullptr) {
        browser->addTextExtensionF(F("bas"));
    }
    if (!M1Shield.setScreen(browser)) {
        Serial.println(F("Browser failed to open"));
    }
}

void loop() {
    M1Shield.loop();
}
```

### A Restricted Browser Behind a Menu

A menu opens a browser that cannot leave `/LOGS` and gives it the way back. MENU in the browser leads to the menu, and MENU in a viewer to the browser.

```cpp
#include <new>
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>
#include <MenuScreen.h>
#include <FileBrowser.h>

Display_ST7789_320x240 displayProvider;

Screen *createMainMenu(void *context);

class MainMenu : public MenuScreen {
protected:
    Screen *_getSelectedMenuItemScreen(int index) override {
        if (index != 0) {
            return nullptr; // -1: MENU on a menu without a back screen
        }

        FileBrowser *browser = new (std::nothrow) FileBrowser(F("/LOGS"), F(""), true);
        if (browser != nullptr) {
            browser->setTitleF(F("Logs"));
            browser->setBackScreen(createMainMenu);
        }
        return browser; // nullptr without memory: the menu stays
    }

public:
    MainMenu() : MenuScreen() {
        const __FlashStringHelper *items[] = {F("Browse Logs")};
        setMenuItemsF(items, 1);
        setTitleF(F("Main Menu"));
    }
};

Screen *createMainMenu(void *context) {
    (void)context;
    return new (std::nothrow) MainMenu();
}

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }

    if (!M1Shield.setScreen(new (std::nothrow) MainMenu())) {
        Serial.println(F("Menu failed to open"));
    }
}

void loop() {
    M1Shield.loop();
}
```

## See Also

- [MenuScreen](MenuScreen.md) - the base class: selection, pages, the position in the header and the footer hints
- [ContentScreen](ContentScreen.md) - notifications, the progress bar and the back screen
- [TextFileViewer](TextFileViewer.md) - what a file with a text extension opens in
- [BinaryFileViewer](BinaryFileViewer.md) - what every other file opens in
- [SDCard](SDCard.md) - mounting the card, and what a card that was swapped does
- [FileBrowser examples](../examples/UI/FileBrowser/README.md) - two sketches for the class
