# FileBrowser Class

The FileBrowser class provides comprehensive SD card file and directory browsing capabilities through a MenuScreen-based interface. It automatically detects file types and opens appropriate viewers, supports directory navigation with ".." entries, and offers advanced features like directory restrictions and file pre-selection.

**Memory Efficient Design**: Uses dynamic arrays that grow as needed, providing optimal memory usage without the overhead of std::vector.

## Memory Management

- **Dynamic File Array**: Automatically sized based on directory contents
- **Dynamic Text Extensions**: Grows as extensions are added
- **No Fixed Limits**: Arrays expand as needed (limited only by available memory)
- **Automatic Cleanup**: Memory is properly freed when the FileBrowser is destroyed

## Table of Contents

- [Constructor](#constructor)
- [Directory Navigation](#directory-navigation)
- [File Type Management](#file-type-management)
- [Configuration Methods](#configuration-methods)
- [Protected Methods](#protected-methods)
- [Usage Examples](#usage-examples)
- [Integration Patterns](#integration-patterns)
- [Advanced Features](#advanced-features)

## Constructor

### Unified Constructor

```cpp
FileBrowser(String directoryOrPath = "/", String targetFile = "", bool restrictToRoot = false)
```

Creates a FileBrowser with intelligent parameter handling that supports all usage patterns.

**Parameters:**

- `directoryOrPath` - Directory to browse, or full file path (automatically parsed). Default: "/" (root)
- `targetFile` - Optional filename to pre-select (ignored if first parameter contains a file path)
- `restrictToRoot` - If true, prevents navigation above the starting directory. Default: false

  Paths are normalized before the check, so `.` and `..` segments are collapsed
  rather than passed through to the card, and containment is compared one path
  component at a time -- a root of `/logs` does not contain `/logsecret`. The
  restriction applies to `navigateToDirectory()` as well as to the on-screen
  navigation.

  The restriction lasts through a visit to a file viewer: the browser that
  MENU leads back to from the viewer has the same root, folder, selected file,
  text extensions, title and back destination as the one the file was opened
  from. A class derived from `FileBrowser` comes back as a plain `FileBrowser`
  with that configuration. A restricted browser that has no memory left to
  keep those shows "Out of memory" and does not open the file.

  A root the browser cannot represent is refused, never replaced by `/`: an
  empty path, a path with a `..` segment, or one longer than 127 characters.
  The browser then shows "Invalid root folder" and lists nothing.

**Smart Parameter Logic:**

- If `targetFile` is empty and `directoryOrPath` contains a file extension, the path is automatically parsed
- The directory component becomes the starting directory
- The filename component becomes the target file to pre-select

**Usage Examples:**

```cpp
// Browse from root directory
FileBrowser* browser1 = new FileBrowser();

// Browse specific directory
FileBrowser* browser2 = new FileBrowser("/logs");

// Pre-select file in specific directory
FileBrowser* browser3 = new FileBrowser("/logs", "error.log");

// Automatic file path parsing
FileBrowser* browser4 = new FileBrowser("/logs/system.log");

// Restricted browsing with file path
FileBrowser* browser5 = new FileBrowser("/data/config.txt", "", true);

// All parameters specified explicitly
FileBrowser* browser6 = new FileBrowser("/restricted", "target.txt", true);
```

**Equivalent Old API Patterns:**

```cpp
// Old: FileBrowser()
// New: FileBrowser() or FileBrowser("/")

// Old: FileBrowser("file.txt")
// New: FileBrowser("/", "file.txt") or FileBrowser("file.txt")

// Old: FileBrowser("/dir", "file.txt")
// New: FileBrowser("/dir", "file.txt")

// Old: FileBrowser("/dir", "file.txt", true)
// New: FileBrowser("/dir", "file.txt", true)
```

## Directory Navigation

### Public Navigation Methods

#### `bool navigateToDirectory(String directory)`

Navigate to a specific directory programmatically.

**Returns:** `true` if navigation successful, `false` otherwise

#### `String getCurrentDirectory() const`

Get the current directory path.

**Returns:** Current directory path as String

#### `void reloadDirectory()`

Refresh the current directory contents and update the display. The card is mounted again first, so this is also how a browser showing "No SD card" recovers once a card is in the slot. If the folder cannot be read, the reason replaces the listing.

The entry that was selected is selected again if the folder still has one of that name; otherwise the selection is on the first row.

## File Type Management

### Extension Configuration

#### `void addTextExtension(String extension)`

Add a file extension that should open with TextFileViewer.

**Parameters:**

- `extension` - File extension (without dot, e.g., "cfg")

#### `void clearTextExtensions()`

Empties the list of text file extensions. No file is a text file then, and every file opens with BinaryFileViewer, until extensions are added again with `addTextExtension()` or `setTextExtensions()`. Nothing falls back to the defaults.

#### `void resetTextExtensions()`

Puts the built-in list back in place of whatever the list holds: `log` and `txt`.

```cpp
browser->clearTextExtensions();
browser->addTextExtension("cfg"); // Only .cfg opens as text
browser->resetTextExtensions();   // .log and .txt open as text again, .cfg does not
```

#### ````cpp

void setTextExtensions(const String\* extensions, uint8_t count)

````
Sets the complete list of text file extensions from an array.

**Parameters:**
- `extensions` - Array of extension strings
- `count` - Number of extensions in the array (no limit, memory permitting)

**Example:**
```cpp
String textExts[] = {"txt", "log", "cfg", "ini", "md", "json"};
browser->setTextExtensions(textExts, 6);
````

Set the complete list of text file extensions.

**Parameters:**

- `extensions` - Vector of file extensions

### Default Text Extensions

By default, these extensions open with TextFileViewer:

- `txt` - Text files
- `log` - Log files

All other file types open with BinaryFileViewer for hex dump viewing. `resetTextExtensions()` returns to this list after it was changed.

## Configuration Methods

### Directory Display

The FileBrowser automatically shows:

- **Directories**: Displayed with "DIR" indicator
- **Parent Directory**: ".." entry with "UP" indicator (when available)
- **Files**: Displayed with file size (B, K, M format)

### Header

At its root the browser shows its title in the header: "File Browser", or the title it was given with `setTitle()`. The root is `/`, or the starting directory of a browser created with `restrictToRoot`. Below the root the header shows where the browser is: the path of the current directory, from the top of the card.

The header shows the path whole for as long as it can, at a smaller text size where it has to, as it does a title: a 320x240 display holds 17 characters at size 3, 26 at size 2 and 52 at size 1. A path that is too long at size 1 keeps its end, because the deepest folders say where you are. Three dots stand for the part that is cut off, and what follows them starts at a folder: `/GAMES/ARCADE/SET1/DISK2` reads `.../SET1/DISK2` in the 20 characters of a 128 pixel wide display, and is shown whole, at size 2, on a 320 pixel wide one. Every display gets the size and the cut that fit its own header, and a listing that shows its position there leaves the path the room beside it. On a small display the path takes the one header line that the title has at the root.

The title is not changed by this. `getTitle()` returns it at any depth, and it is back in the header when the browser returns to its root. A folder change raises no notification: the header says where it led.

### Keeping Your Place

- Going up through ".." selects the folder that was left
- [`reloadDirectory()`](#void-reloaddirectory) selects the entry that was selected before, if it is still there
- Coming back from a file viewer selects the file that was viewed

### File Filtering

By default every file and every folder is listed, except entries whose names start with a dot. The text extensions do not filter: they only choose the viewer a file opens with.

A subclass narrows the listing by overriding [`_isValidFile()`](#virtual-bool-_isvalidfileconst-string-filename):

```cpp
// Lists the cassette images of a folder and nothing else
class CassetteBrowser : public FileBrowser {
public:
    CassetteBrowser() : FileBrowser("/tapes") {}

protected:
    bool _isValidFile(const String &filename) override {
        String name = filename;
        name.toLowerCase();
        return name.endsWith(".cas");
    }
};
```

Folders and the ".." entry are not filtered, so every folder stays reachable. A folder with nothing left to list shows "Folder is empty".

## Protected Methods

### Core Virtual Method Overrides

#### `bool open() override`

Initializes the SD card, loads directory contents, and sets up the menu.

#### `Screen* _getSelectedMenuItemScreen(int index) override`

Handles file and directory selection:

- **Directories**: Navigates into the directory
- **Text Files**: Opens with TextFileViewer
- **Binary Files**: Opens with BinaryFileViewer

#### `const char* _getMenuItemConfigValue(uint8_t index) override`

Provides configuration values displayed on the right side of menu items:

- **Directories**: Shows "DIR"
- **Parent Directory**: Shows "UP"
- **Files**: Shows file size in human-readable format

### Filter Hook

#### `virtual bool _isValidFile(const String &filename)`

Decides whether a file is listed. The default returns `true` for every file.

- Called once for each file of a folder, every time that folder is listed (when the browser opens, on navigation and on `reloadDirectory()`)
- `filename` is the name of the file without its path, as the card reports it; `getCurrentDirectory()` is the folder being listed
- Not called for folders or for "..", which are always listed
- Not called for entries whose names start with a dot, which are never listed
- A listing of a folder with more entries than fit stops at the first file that finds no room; the files after it are not asked about

The array of entries is sized for the whole folder before its files are filtered. In a large folder a filter therefore saves the names and menu rows of the files it leaves out, but not their slots in that array (11 bytes each on the Mega 2560).

## Usage Examples

### Basic File Browsing

```cpp
// Simple root directory browsing
M1Shield.setScreen(new FileBrowser());
```

### Directory-Specific Browsing

```cpp
// Start in a specific directory
M1Shield.setScreen(new FileBrowser("/logs"));
```

### File Pre-selection

```cpp
// Navigate to directory and highlight specific file
M1Shield.setScreen(new FileBrowser("/config", "settings.txt"));
```

### Restricted Browsing

```cpp
// Restrict browsing to logs directory only
FileBrowser* browser = new FileBrowser("/logs", "", true);
M1Shield.setScreen(browser);
```

### Custom File Types

```cpp
// Add custom text file extensions
FileBrowser* browser = new FileBrowser("/");
browser->addTextExtension("cfg");
browser->addTextExtension("ini");
browser->addTextExtension("conf");
M1Shield.setScreen(browser);
```

## Integration Patterns

### With MenuScreen Applications

```cpp
class MainMenu : public MenuScreen {
protected:
    Screen* _getSelectedMenuItemScreen(int index) override {
        switch(index) {
            case 0: return new FileBrowser("/data");
            case 1: return new FileBrowser("/logs", "latest.log");
            case 2: return new FileBrowser("/config", "", true);
        }
        return nullptr;
    }
};
```

### Application Data Management

```cpp
// Application-specific file browser
class AppFileBrowser : public FileBrowser {
public:
    AppFileBrowser() : FileBrowser("/appdata", "", true) {
        // Open the application's files as text
        clearTextExtensions();
        addTextExtension("cfg");
        addTextExtension("dat");
        addTextExtension("log");
    }

protected:
    // Only show application files
    bool _isValidFile(const String &filename) override {
        String name = filename;
        name.toLowerCase();
        return name.endsWith(".cfg") || name.endsWith(".dat") || name.endsWith(".log");
    }
};
```

## Advanced Features

### Directory Restrictions

```cpp
// Prevent navigation above specified directory
FileBrowser* browser = new FileBrowser("/restricted", "", true);
```

This is useful for:

- **Security**: Prevent access to system directories
- **Organization**: Keep users in relevant folders
- **Applications**: Limit scope to application data

### File Pre-selection

```cpp
// Automatically scroll to and highlight file
FileBrowser* browser = new FileBrowser("/logs", "error.log");
```

Benefits:

- **User Experience**: Quick access to important files
- **Workflow**: Direct navigation to recently used files
- **Applications**: Context-aware file access

### Custom File Type Handling

```cpp
FileBrowser* browser = new FileBrowser("/");
browser->clearTextExtensions();
browser->addTextExtension("json");
browser->addTextExtension("xml");
browser->addTextExtension("csv");
```

Use cases:

- **Data Files**: Treat structured data as text
- **Configuration**: Application-specific config formats
- **Development**: Source code and markup files

## Navigation Controls

- **UP/DOWN**: Navigate through files and directories
- **SELECT, the joystick press, LEFT or RIGHT**: Open the selected file or enter the selected directory. The folder above is reached through its ".." entry
- **MENU**: Go to the screen set with [`setBackScreen()`](ContentScreen.md#back-navigation), from the listing and from an error message such as "No SD card" alike. Does nothing when none is set
- **SELECT**: While the browser shows "No SD card" or "Cannot read folder", read the card again (see [Retry](#retry))

### Footer Hints

Unless the sketch sets its own labels with `setButtonItems()`, the footer shows the control hints for the state the browser is in:

| State                                                    | Footer                                  |
| -------------------------------------------------------- | --------------------------------------- |
| Listing                                                  | `[M] Back`, `[^v] Move`, `[S] Open`     |
| A folder with nothing to select ("Folder is empty")      | `[M] Back`                              |
| "Loading..."                                             | Nothing: no button is read meanwhile    |
| "No SD card", "Cannot read folder"                       | `[M] Back`, `[S] Retry`                 |
| "Invalid root folder", "Out of memory"                   | `[M] Back`                              |

`[M] Back` is shown only when a back screen is set, and `[^v] Move` only when another entry can be selected. On a display narrower than 264 pixels the hints are compact (`[M]Back`), and a small display has no footer.

## File Size Display

Files show size in human-readable format:

- **Bytes**: 0-1023B (e.g., "512B")
- **Kilobytes**: 1-1023K (e.g., "64K")
- **Megabytes**: 1M+ (e.g., "5M")

## States

What the content area shows is one of the following. Each has its own text, so that none is taken for another:

| State | Shown | When |
| --- | --- | --- |
| Loading | "Loading..." | The card is being read and there are no rows to show meanwhile: before the first listing, and when the card is read again from one of the messages below. On a folder change and on `reloadDirectory()` the rows that are shown stay until the new ones replace them |
| Listing | The entries of the folder | The folder was read |
| Empty folder | A greyed row "Folder is empty", below the ".." entry where the folder has one | The folder has nothing to list, or a filter left nothing of it |
| Truncated listing | The entries that fit, and a notification such as "Showing 254 of 300" | The folder has more than 255 entries, or more than there is memory for. The rows that are shown open their own entries |
| Out of memory | "Out of memory" | Not even one entry fits |
| No card | "No SD card" | There is no card in the slot, when the browser opens and on `reloadDirectory()` |
| Card error | "Cannot read folder" | The folder could not be opened. The browser stays at the folder it was in |
| Invalid root | "Invalid root folder" | The browser has no root it can use: the path cannot be represented, or it may name a file and the card has nothing by that name |

The numbers of a truncated listing count files and folders; the ".." entry is in neither. The folder is counted before a subclass filters it, so once [`_isValidFile()`](#virtual-bool-_isvalidfileconst-string-filename) has left out a file the count is not the number of entries there are to list, and the notification reads "Not all files shown" instead. It reads the same when memory ran out while the rows were made.

### Retry

While the browser shows "No SD card" or "Cannot read folder", SELECT mounts the card again and reads the current directory again, as `reloadDirectory()` does. "Loading..." shows while it does, so the press is seen to do something even when it ends with the same message. MENU leaves as it does from a listing.

The footer names the keys that do something in that state: "[S] Retry", with "[M] Back" in front of it when a back screen is set, unless the sketch set labels of its own. The other messages are not about the card, and SELECT does nothing there.

### Progress Bar

A folder is listed in three steps: its entries are counted, read and sorted. The progress bar stands at 30 when they are counted and at 70 when they are read, and is empty again when the listing is shown. It is never full while there is work left.

### Notifications

- **Directory Not Found**: Shows error notification
- **Access Denied**: Shows restriction notification

## Memory Considerations

The FileBrowser uses std::vector for file list management:

- **Dynamic Allocation**: Memory usage scales with directory size
- **Sorting**: Files are sorted (directories first, then alphabetical)
- **Cleanup**: Automatic memory management through destructors

## Notes

- **MenuScreen Inheritance**: FileBrowser inherits all MenuScreen and ContentScreen features
- **SD Card Required**: Requires SD card initialization and presence
- **File System Support**: Works with standard Arduino SD library file systems
- **Path Handling**: Automatic path normalization and validation
- **Case Sensitivity**: File extension matching is case-insensitive
