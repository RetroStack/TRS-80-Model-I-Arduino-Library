/*
 * FileBrowser.h - MenuScreen for browsing SD card directories and files
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef FILE_BROWSER_H
#define FILE_BROWSER_H

#include <Arduino.h>
#include <SD.h>
#include "MenuScreen.h"
#include "utils.h" // FILE_SIZE_TEXT_SIZE, the size of _sizeText
#include "TextFileViewer.h"
#include "BinaryFileViewer.h"

// Menu screen that lists the folders and files of the SD card and opens a file in a TextFileViewer or a BinaryFileViewer
class FileBrowser : public MenuScreen
{
protected:
    typedef FileBrowser *(*BrowserFactory)(); // Creates a browser of the class of a subclass, as its constructor leaves it; nullptr without the memory for one

private:
    // An entry of the current directory as the browser holds it
    struct FileEntry
    {
        String name;      // Name of the entry; ".." for the folder above
        bool isDirectory; // Whether it is a folder
        uint32_t size;    // Size of a file in bytes; 0 for a folder
    };

    struct ViewState; // What a file viewer holds of the browser it was opened from

    String _currentDirectory;       // Current directory path
    String _rootDirectory;          // Root directory (can't go above this); empty when the browser has none it can use
    String _targetFilename;         // File to select in the first listing that succeeds; empty once one has
    FileEntry *_files;              // Dynamic array of current directory contents
    uint8_t _fileCount;             // Number of files in _files array
    uint8_t _fileCapacity;          // Current capacity of _files array
    String *_textExtensions;        // Dynamic array of extensions to open with TextFileViewer
    uint8_t _textExtensionCount;    // Number of text extensions
    uint8_t _textExtensionCapacity; // Current capacity of _textExtensions array
    bool _hasRootRestriction;       // Whether root directory restriction is active
    bool _isRootUnsettled;          // Whether the root still holds the path as it was given, which the card has to tell apart as a folder or a file
    bool _isListingIncomplete : 1;  // Whether the current directory has entries that _files does not hold
    bool _isListingFiltered : 1;    // Whether _isValidFile() left a file of the current directory out of the listing; one byte with the flag above
    bool _isLoading;                // Whether the card is being read with no rows to show meanwhile, which "Loading..." stands in for
    bool _isReasonRetryable;        // Whether the message shown is one that SELECT tries again: every one but a root that cannot be used and a folder path that could not be copied
    uint16_t _entryTotal;           // Entries the counting pass found in the current directory, the one for the folder above included; 0 once a filter left a file out, when it is no longer the number there is to list
    char _sizeText[FILE_SIZE_TEXT_SIZE]; // What the row of an entry shows at its right end, the size of a file or the mark of a folder, held while the menu draws that row
    BrowserFactory _browserFactory; // Creates the browser a file viewer leads back to; nullptr for a plain FileBrowser

    // Dynamic array management
    bool _ensureTextExtensionCapacity(uint8_t minCapacity); // Ensure _textExtensions array has minimum capacity; false if it could not grow

    // Going back from a file viewer
    void _moveToViewState(ViewState &state, String &selectedFilename);   // Hand this browser's configuration and place over to a viewer
    void _takeViewState(ViewState &state);                               // Take the configuration and place of the browser a file viewer was opened from, in place of what the constructor set
    static Screen *_createFromViewState(void *context);                  // Back destination of the file viewers
    static void _freeViewState(void *context);                           // Release a state that no browser was rebuilt from

    // Directory operations
    bool _showDirectory(bool remount, String *previousDirectory = nullptr, const char *select = nullptr, bool selectTarget = false); // List the current directory, or show why it cannot be listed; a caller that moved there passes the directory it came from, which becomes the current one again when the new one cannot be listed. The entry of the name select is selected, or else with selectTarget the file the browser was given
    bool _settleRoot();                                                                     // Let the card decide whether the root names the folder to stay in or a file in it; false when it cannot: the root untouched where the card cannot open the path, emptied where the folder of a file could not be copied
    uint16_t _scanDirectory(File &dir, bool keep);                                          // Go once through the listing of the current directory, whose folder on the card is open: count the entries it has a place for and, if asked to, keep them in _files
    bool _keepEntry(const char *name, bool isDirectory, uint32_t size);                     // Add an entry to _files; false, and the listing incomplete, when there is no room for it or no memory for its name
    bool _hasEntryAbove() const;                                                            // Whether the listing of the current directory starts with the entry for the folder above
    bool _canReadAgain() const;                                                             // Whether SELECT reads the card again: while a reason _isReasonRetryable stands for is shown, and on a listing with no entry at all, an empty top folder
    void _drawEmptyTopHints(bool clear);                                                    // On a small display, where no footer shows them, the hints of an empty top folder, compact, on the line under the row that says it is empty; with clear, over a cleared line
    void _allocateEntries(uint16_t entryCount);                                             // Give _files room for as many of that many entries as uint8_t indices allow and the heap has room for, the entries of the folder shown before freed first
    void _sortEntries();                                                                    // Sort _files: the entry for the folder above first, then the folders, then the files, each in the order of their names
    bool _loadDirectoryContents(bool freshMount);                                           // Load files and directories into _files array; a listing on a mount that was not just made is read once more on a fresh one when it comes back empty
    bool _navigateToDirectory(const String &dir);                                           // Go to a directory and list it; stays where it was if that fails
    bool _refuseDirectory(const String &path, const __FlashStringHelper *reason);           // Log a debug line with a folder that is not entered, notify the reason and return false
    bool _entryPath(const String &name, String &path) const;                                // The path of an entry of the current directory into path; false when the copy of the folder or the addition of the name found no memory
    static bool _normalizePath(const String &path, String &out);                            // Normalize a directory path into out, in capitals; false, out untouched, when it is too long to represent
    static String _getParentDirectory(const String &path);                                  // Get parent directory path
    static void _parseFilePath(const String &filePath, String &directory, String &filename); // Parse file path into directory and filename components
    bool _isTextFile(const String &filename) const;                                         // Check if file should open with TextFileViewer
    void _normalizeTextExtension(String &extension, const __FlashStringHelper *function) const; // Lower-case a text extension and take one leading dot off it; warn, for the function named in flash, of one that no 8.3 name ends in

    // Menu generation
    bool _updateMenuItems(const char *select);      // Update menu items from _files array, with the entry of that name selected, or the first; false without the memory to hand any of them over, and the listing incomplete when only some rows could be kept
    UIHintSet _getBrowserHints() const;             // Hints for the state the browser is in: none while the card is read, back and retry while SELECT reads the card again, else those of the listing

protected:
    void _drawContent() override;                                          // Draw the rows, or "Loading..." while the card is read with none to show
    void _drawFooter() override;                                           // Draw the footer with the hints for the state the browser is in: none while the card is read, back and retry while SELECT reads the card again, else those of the listing
    const char *_getHeaderText(char *buffer, uint8_t size) const override; // Title at the root; below it the path of the current directory, its end kept when it does not fit
    bool _isMenuItemEnabled(uint8_t index) const override;                 // The empty-folder placeholder is not selectable
    Screen *_getSelectedMenuItemScreen(int index) override;                // Handle file/directory selection
    const char *_getMenuItemConfigValue(uint8_t index) override;           // Show file sizes

    virtual bool _isValidFile(const String &filename); // Whether a file is listed, asked once for each file of a folder that is being listed; every file by default. Folders are not asked about and are always listed
    void _setBrowserFactory(BrowserFactory factory);   // Set what creates the browser a file viewer leads back to. A subclass gives a function that creates an object of its own class, in its constructor: without one the browser that comes back is a plain FileBrowser, which has none of its overrides

public:
    // Starts in directoryOrPath with the entry targetFile selected. Without a
    // targetFile, a path whose last part has a dot is taken for a file, by a
    // restricted browser only once the card says so: the browser starts in its
    // folder and selects it. restrictToRoot confines the browser to that
    // folder; a root path it refuses, or one with a dot that the card has
    // nothing for, shows "Invalid root folder".
    explicit FileBrowser(String directoryOrPath = "/", String targetFile = "", bool restrictToRoot = false);
    explicit FileBrowser(const char *directoryOrPath, const char *targetFile = nullptr, bool restrictToRoot = false);                                 // The same from C strings; a null targetFile selects none
    explicit FileBrowser(const __FlashStringHelper *directoryOrPath, const __FlashStringHelper *targetFile = nullptr, bool restrictToRoot = false); // The same from FlashStrings (F() macro); a null targetFile selects none
    explicit FileBrowser(decltype(nullptr), const char *targetFile = nullptr, bool restrictToRoot = false);                                          // The same for a directoryOrPath of nullptr, which the two forms above would both take: the top of the card, or no root it can use

    ~FileBrowser() override; // Destructor

    bool open() override; // Initialize and load directory

    // Configuration
    bool addTextExtension(String extension);                         // Add file extension to open with TextFileViewer, in lower case and without one leading dot, with a warning for more than 3 characters; one in the list already is not added again; false when it is not in the list afterwards: no room or memory for it
    bool addTextExtension(const char *extension);                    // Add file extension to open with TextFileViewer, from a C string; false as above
    bool addTextExtensionF(const __FlashStringHelper *extension);    // Add file extension to open with TextFileViewer, from FlashString (F() macro); false as above
    void clearTextExtensions();                                      // Empty the list of text extensions: every file then opens with BinaryFileViewer
    bool resetTextExtensions();                                      // Put the built-in list of text extensions back: log and txt; false, the list as it was, without the memory for it
    bool setTextExtensions(const String *extensions, uint8_t count); // Replace the list of text extensions, each in lower case and without one leading dot; a count of 0 empties it; false for a null array, which changes nothing, and when fewer than count could be stored

    // Directory navigation
    bool navigateToDirectory(String directory);        // Go to a folder and list it; false, with the browser left in the folder it was in, when it cannot be entered or listed
    bool navigateToDirectory(const char *directory);   // Navigate to directory, from a C string
    bool navigateToDirectoryF(const __FlashStringHelper *directory); // Navigate to directory, from FlashString (F() macro)
    String getCurrentDirectory() const;                // Get current directory path
    bool reloadDirectory();                            // Mount the card again and reload the current directory; the selected entry stays selected if it is still there, and with none the file the browser was given is selected once; false if the folder cannot be listed

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override; // Handle input as a menu does; SELECT reads the card again while the browser shows a reason that reading again can change, and on an empty top folder
};

#endif /* FILE_BROWSER_H */
