/*
 * FileBrowser.cpp - MenuScreen for browsing SD card directories and files
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "FileBrowser.h"
#include "M1Shield.h"
#include "SDCard.h"
#include "utils.h"
#include <Adafruit_GFX.h>
#include <new>

// Longest path this browser will build. SD short names are 12 characters, so
// this allows deep nesting while keeping the working buffer off the heap.
constexpr size_t MAX_PATH_LENGTH = 128;

// What a listing may take of the heap. Besides its FileEntry, an entry needs
// its name, the copy of the name that the menu keeps, a pointer in the menu's
// array and one in the array the menu is filled from. A short name is 12
// characters and a terminator, and the allocator adds 2 bytes to each block.
// The headroom stays free for what the browser does next. Opening a file takes
// the most: the viewer, the state that leads back here and the path of the
// file, a few hundred bytes together.
constexpr size_t LISTING_NAME_HEAP_BYTES = 13 + 2;
constexpr size_t LISTING_ENTRY_HEAP_BYTES = 2 * LISTING_NAME_HEAP_BYTES + 2 * sizeof(char *);
constexpr size_t LISTING_HEADROOM_BYTES = 512;

// A short name of the card and its terminator
constexpr size_t SHORT_NAME_SIZE = 13;

// Where the progress bar stands while a folder is listed. Its entries are
// counted, read and sorted, and the bar is empty again when the listing is
// made. It is never full while there is work left.
constexpr uint8_t PROGRESS_COUNTED = 30; // The entries are counted, and are read next
constexpr uint8_t PROGRESS_READ = 70;    // The entries are read, and are sorted next

// What a file viewer holds of the browser it was opened from, so that going
// back rebuilds that browser and not a default one. setScreen() deletes the
// browser before the viewer opens, so the strings and the extension list move
// in here instead of being copied, and the browser that is created on the way
// back takes them out again. The state also holds what creates that browser,
// for one of a subclass. Whatever is still inside when the state is destroyed
// is released with it: the browser's own back context through the function
// that came with it.
struct FileBrowser::ViewState
{
    String rootDirectory;                         // Empty for a browser without a usable root
    String currentDirectory;                      // Folder the file was opened from
    String selectedFilename;                      // The file, to select it again
    String *textExtensions;                       // The browser's extension array itself
    char *title;                                  // Copy of the title, nullptr for none
    BackScreenFactory backScreenFactory;          // The browser's own back destination
    void *backScreenContext;                      // Its context, owned by the state while it is in here
    BackScreenContextFree backScreenContextFree;  // What releases that context
    BrowserFactory browserFactory;                // What creates the browser; nullptr for a plain FileBrowser
    uint8_t textExtensionCount;
    uint8_t textExtensionCapacity;
    bool hasRootRestriction;

    ViewState();
    ~ViewState();
    ViewState(const ViewState &) = delete;
    ViewState &operator=(const ViewState &) = delete;
};

FileBrowser::ViewState::ViewState()
{
    textExtensions = nullptr;
    title = nullptr;
    backScreenFactory = nullptr;
    backScreenContext = nullptr;
    backScreenContextFree = nullptr;
    browserFactory = nullptr;
    textExtensionCount = 0;
    textExtensionCapacity = 0;
    hasRootRestriction = false;
}

FileBrowser::ViewState::~ViewState()
{
    if (backScreenContext != nullptr && backScreenContextFree != nullptr)
    {
        backScreenContextFree(backScreenContext);
    }

    delete[] textExtensions;
    free(title);
}

// Constructor - handles all usage patterns intelligently
FileBrowser::FileBrowser(String directoryOrPath, String targetFile, bool restrictToRoot) : MenuScreen()
{
    String directory = directoryOrPath;
    String filename = targetFile;

    // Initialize dynamic arrays
    _files = nullptr;
    _fileCount = 0;
    _fileCapacity = 0;
    _isListingIncomplete = false;
    _isLoading = false;
    _canRetry = false;
    _entryTotal = 0;
    _textExtensions = nullptr;
    _textExtensionCount = 0;
    _textExtensionCapacity = 0;
    _isRootUnsettled = false;
    _browserFactory = nullptr;

    // A path whose last part has a dot in it, given without a file to
    // select, may name a file to select or a folder to browse
    const bool mayBeFilePath = filename.length() == 0 && _isFilePath(directoryOrPath);

    // Smart path parsing logic. A browser that is not confined takes such a
    // path for a file: if it names a folder, that folder is selected in the
    // one above it, and nothing is out of reach.
    if (mayBeFilePath && !restrictToRoot)
    {
        // First parameter contains a file path - parse it
        _parseFilePath(directoryOrPath, directory, filename);
    }

    // Set up directory paths
    _targetFilename = filename;
    _hasRootRestriction = restrictToRoot;

    if (restrictToRoot)
    {
        // The folder the browser is confined to has to be exactly the one
        // that was asked for. One that cannot be represented leaves the root
        // empty; nothing lies within an empty root, and open() says so
        // instead of listing anything.
        //
        // A path that may name a file is kept whole. Taking it for a file
        // here would confine the browser to the folder above the one that
        // was asked for whenever it names a folder. Only the card can tell,
        // and it is asked when the folder is first listed. Until then the
        // root is the path itself, which nothing but that path lies within.
        char root[MAX_PATH_LENGTH];
        if (normalizeRootPath(directory.c_str(), root, sizeof(root)))
        {
            _rootDirectory = root;
            _isRootUnsettled = mayBeFilePath;
        }
        _currentDirectory = _rootDirectory;
    }
    else
    {
        _currentDirectory = _normalizePath(directory);
        _rootDirectory = "/";
    }

    // Set default text file extensions
    resetTextExtensions();

    // Set the title; the footer says that the selected entry is opened
    setTitleF(F("File Browser"));
    _setActivateHint(UI_HINT_OPEN);
}

// Take the configuration and place of the browser a file viewer was opened
// from. This browser was just created and has not been opened: what its
// constructor set of these gives way. Everything is taken out of the state,
// so that destroying the state afterwards releases nothing the browser now
// uses. The hint for activating an entry stays as the constructor left it.
void FileBrowser::_takeViewState(ViewState &state)
{
    _isRootUnsettled = false; // A file was opened from it, so it had been listed

    _rootDirectory = static_cast<String &&>(state.rootDirectory);
    _currentDirectory = static_cast<String &&>(state.currentDirectory);
    _targetFilename = static_cast<String &&>(state.selectedFilename);
    _hasRootRestriction = state.hasRootRestriction;

    delete[] _textExtensions;
    _textExtensions = state.textExtensions;
    _textExtensionCount = state.textExtensionCount;
    _textExtensionCapacity = state.textExtensionCapacity;
    state.textExtensions = nullptr;

    setTitle(state.title);

    setBackScreen(state.backScreenFactory, state.backScreenContext, state.backScreenContextFree);
    state.backScreenContext = nullptr;

    // Also for a subclass that sets it somewhere else than in its constructor
    _browserFactory = state.browserFactory;
}

// Hand this browser's configuration and place over to a file viewer. Strings
// and the extension array move, and only the title is copied, so nothing here
// can fail half way. The browser is left without a root and without entries,
// which lets it go nowhere and open nothing until setScreen() deletes it.
void FileBrowser::_moveToViewState(ViewState &state, String &selectedFilename)
{
    state.rootDirectory = static_cast<String &&>(_rootDirectory);
    state.currentDirectory = static_cast<String &&>(_currentDirectory);
    state.selectedFilename = static_cast<String &&>(selectedFilename);
    state.hasRootRestriction = _hasRootRestriction;

    state.textExtensions = _textExtensions;
    state.textExtensionCount = _textExtensionCount;
    state.textExtensionCapacity = _textExtensionCapacity;
    _textExtensions = nullptr;
    _textExtensionCount = 0;
    _textExtensionCapacity = 0;

    const char *title = getTitle();
    state.title = (title != nullptr) ? strdup(title) : nullptr;

    _releaseBackScreen(state.backScreenFactory, state.backScreenContext, state.backScreenContextFree);
    state.browserFactory = _browserFactory;

    _fileCount = 0;
}

// Back destination of the file viewers: the browser they were opened from
//
// It is created anew, by the function a subclass set for its class or else
// as a plain FileBrowser, and then given what the state holds. A plain,
// unrestricted browser may have had no memory for a state when the file was
// opened: the way back is then a browser of the whole card.
Screen *FileBrowser::_createFromViewState(void *context)
{
    ViewState *state = static_cast<ViewState *>(context);

    FileBrowser *browser = (state != nullptr && state->browserFactory != nullptr) ? state->browserFactory() : new (std::nothrow) FileBrowser();

    // If there is no memory for the browser, the state still holds
    // everything and releases it
    if (browser != nullptr && state != nullptr)
    {
        browser->_takeViewState(*state);
    }
    delete state;
    return browser;
}

// Release a state that no browser was rebuilt from
void FileBrowser::_freeViewState(void *context)
{
    delete static_cast<ViewState *>(context);
}

// Destructor
FileBrowser::~FileBrowser()
{
    _cleanupArrays();
}

// Clean up allocated arrays
void FileBrowser::_cleanupArrays()
{
    if (_files)
    {
        delete[] _files;
        _files = nullptr;
    }
    _fileCount = 0;
    _fileCapacity = 0;

    if (_textExtensions)
    {
        delete[] _textExtensions;
        _textExtensions = nullptr;
    }
    _textExtensionCount = 0;
    _textExtensionCapacity = 0;
}

// Ensure _files array has minimum capacity
bool FileBrowser::_ensureFileCapacity(uint8_t minCapacity)
{
    if (_fileCapacity >= minCapacity)
        return true;

    // Calculate new capacity (grow by 50% or minimum needed)
    uint8_t newCapacity = _fileCapacity + (_fileCapacity >> 1);
    if (newCapacity < minCapacity)
        newCapacity = minCapacity;

    // Plain new would run the constructors without looking at what the
    // allocation returned
    FileEntry *newFiles = new (std::nothrow) FileEntry[newCapacity];
    if (!newFiles)
    {
        // Out of memory - keep the existing array rather than losing it
        return false;
    }

    // Copy existing data
    for (uint8_t i = 0; i < _fileCount; i++)
    {
        newFiles[i] = _files[i];
    }

    // Clean up old array
    if (_files)
    {
        delete[] _files;
    }

    _files = newFiles;
    _fileCapacity = newCapacity;
    return true;
}

// Ensure _textExtensions array has minimum capacity
bool FileBrowser::_ensureTextExtensionCapacity(uint8_t minCapacity)
{
    if (_textExtensionCapacity >= minCapacity)
        return true;

    // Calculate new capacity (grow by 50% or minimum needed)
    uint8_t newCapacity = _textExtensionCapacity + (_textExtensionCapacity >> 1);
    if (newCapacity < minCapacity)
        newCapacity = minCapacity;

    // Plain new would run the constructors without looking at what the
    // allocation returned
    String *newExtensions = new (std::nothrow) String[newCapacity];
    if (!newExtensions)
    {
        // Out of memory - keep the existing array rather than losing it
        return false;
    }

    // Copy existing data
    for (uint8_t i = 0; i < _textExtensionCount; i++)
    {
        newExtensions[i] = _textExtensions[i];
    }

    // Clean up old array
    if (_textExtensions)
    {
        delete[] _textExtensions;
    }

    _textExtensions = newExtensions;
    _textExtensionCapacity = newCapacity;
    return true;
}

// Initialize and load directory
bool FileBrowser::open()
{
    // The first frame says that the card is being read, whatever the browser
    // showed when it was last open. The listing takes its place, or the
    // reason why there is none.
    _isLoading = true;
    _canRetry = false;
    _clearErrorState();

    // Call parent implementation first
    if (!MenuScreen::open())
    {
        return false;
    }

    // A failure here does not return false: the browser is open and says what
    // is wrong. Nothing can be selected then, and the menu button leads out
    // through the back destination when one was set with setBackScreen().
    //
    // The card is mounted here even when a mount is remembered: the root
    // folder of a FAT16 card opens without a read from the card, so a card
    // that was swapped would go unnoticed.
    if (_showDirectory(true) && _targetFilename.length() > 0)
    {
        // Pre-select target file if specified
        _findAndSelectFile(_targetFilename.c_str());
    }

    return true;
}

// List the current directory, or show why it cannot be listed. Every path
// that loads a folder ends here, so they all fail the same way: no rows, and
// the reason in their place.
//
// While the card is read, rows that are on the screen stay there. A reason
// that is on the screen gives way to "Loading...", so that trying again is
// seen to do something when it ends with the same reason.
//
// A caller that made another directory the current one passes the one it
// came from. That one is the current directory again when the new one cannot
// be listed, before the reason is drawn: the header and reloadDirectory()
// then go with a folder that could be read.
bool FileBrowser::_showDirectory(bool remount, String *previousDirectory)
{
    if (_hasErrorState())
    {
        _isLoading = true;
        _canRetry = false;
        _clearErrorState();
    }

    const __FlashStringHelper *problem = nullptr;
    bool isCardProblem = false;

    if (_rootDirectory.length() == 0)
    {
        problem = F("Invalid root folder");
    }
    else if (!(remount ? SDCard.remount() : SDCard.mount()))
    {
        problem = F("No SD card");
        isCardProblem = true;
    }
    else if (_isRootUnsettled && !_settleRoot())
    {
        problem = F("Invalid root folder");
    }
    else if (!_loadDirectoryContents())
    {
        problem = F("Cannot read folder");
        isCardProblem = true;
    }
    else if (_fileCount == 0 && _isListingIncomplete)
    {
        // The folder has entries and none of them could be listed
        problem = F("Out of memory");
    }
    else
    {
        _isLoading = false;

        // The header names the folder, so it is drawn again after a move. It
        // is not pushed here: the rows are when they are set, and a display
        // that has to be pushed then shows both.
        if (previousDirectory != nullptr && isActive())
        {
            M1Shield.renderAll([this]
                               {
                                   _drawHeader();
                               });
        }

        if (!_updateMenuItems())
        {
            // The entries could not be given to the menu
            problem = F("Out of memory");
        }
    }

    if (problem != nullptr)
    {
        if (previousDirectory != nullptr)
        {
            _currentDirectory = static_cast<String &&>(*previousDirectory);
        }

        // No entry and no row is left, so that the two cannot disagree. The
        // rows go without a redraw: the message draws the screen, once.
        _fileCount = 0;
        _freeMenuItems();
        _isLoading = false;
        _canRetry = isCardProblem;
        _setErrorState(problem);
        return false;
    }

    if (_isListingIncomplete)
    {
        // The entry for the folder above is neither a file that is shown nor
        // one of the files there are. Without a count of those, the notice
        // has no numbers.
        const uint8_t above = (_fileCount > 0 && _files[0].name == "..") ? 1 : 0;
        if (_entryTotal > _fileCount)
        {
            char text[24];
            snprintf_P(text, sizeof(text), PSTR("Showing %u of %u"), (unsigned int)(uint8_t)(_fileCount - above), (unsigned int)(uint16_t)(_entryTotal - above));
            notify(text);
        }
        else
        {
            notifyF(F("Not all files shown"));
        }
    }
    return true;
}

// Settle a root that still holds the path as the browser was given it, by
// what the card has there. A folder is the folder the browser is confined to.
// A file leaves the folder it is in as the root and becomes the file to
// select. A path the card does not have, or cannot open, is neither: the
// root stays as it is, nothing lies within it but the path itself, and the
// card is asked again when a folder is next listed.
//
// The root is cut short where it stands. A second string for the folder
// could fail to be allocated.
bool FileBrowser::_settleRoot()
{
    File entry = SD.open(_rootDirectory.c_str());
    if (!entry)
    {
        return false;
    }

    const bool isDirectory = entry.isDirectory();
    entry.close();

    if (!isDirectory)
    {
        const int lastSlash = _rootDirectory.lastIndexOf('/');
        if (lastSlash < 0)
        {
            return false;
        }

        _targetFilename = _rootDirectory.substring(lastSlash + 1);
        _rootDirectory.remove((lastSlash > 0) ? (unsigned int)lastSlash : 1u);
        _currentDirectory = _rootDirectory;

        // A copy that failed leaves no folder to list, and the browser
        // without a root
        if (_currentDirectory.length() == 0)
        {
            _rootDirectory.remove(0);
            return false;
        }
    }

    _isRootUnsettled = false;
    return true;
}

// One pass over the listing of the current directory: the entry for the
// folder above, where the browser may go there, and then the entries of the
// folder itself, which the caller has opened. Hidden entries and files
// without a name are never listed. Returns how many entries the pass came
// past that a listing has a place for.
//
// A pass that does not keep the entries is for that count, which is the
// capacity they need. _isValidFile() is not asked then but by the pass that
// keeps the entries, so that it is asked once for each file: the count is of
// everything the folder could list. Counted in 16 bits so a directory with
// more than 255 visible entries cannot wrap.
//
// A pass that keeps the entries adds them to the array. An entry that
// belongs in the listing and finds no room in the array makes the listing
// incomplete. A file that the filter leaves out takes the count of the
// folder from _entryTotal: it is then not the number of entries there are to
// list.
uint16_t FileBrowser::_scanDirectory(File &dir, bool keep)
{
    uint16_t entryCount = 0;

    // ".." entry if not at root or if root restriction allows it
    if (_currentDirectory != "/" && (!_hasRootRestriction || _currentDirectory != _rootDirectory))
    {
        entryCount++;

        if (keep)
        {
            if (_fileCount < _fileCapacity)
            {
                _files[_fileCount].name = "..";
                _files[_fileCount].isDirectory = true;
                _files[_fileCount].size = 0;

                // Kept only with its name, as every entry below is
                if (_files[_fileCount].name.length() > 0)
                {
                    _fileCount++;
                }
                else
                {
                    _isListingIncomplete = true;
                }
            }
            else
            {
                _isListingIncomplete = true;
            }
        }
    }

    // Directory entries
    File entry = dir.openNextFile();
    while (entry)
    {
        bool isDirectory = entry.isDirectory();

        // A pass that keeps the entries copies the name first and judges the
        // entry by that copy, which is what it stores. A pass that only
        // counts makes no copy.
        String entryName(keep ? entry.name() : nullptr);
        const char *name = keep ? entryName.c_str() : entry.name();

        // Hidden entries and files without a name are never listed
        if (isListedEntryName(name, isDirectory))
        {
            entryCount++;

            // Of the rest, folders are always kept, and files unless the
            // filter leaves them out
            if (keep && !isDirectory && !_isValidFile(entryName))
            {
                _entryTotal = 0;
            }
            else if (keep)
            {
                if (_fileCount >= _fileCapacity)
                {
                    _isListingIncomplete = true;
                    entry.close();
                    break;
                }

                _files[_fileCount].name = entryName;
                _files[_fileCount].isDirectory = isDirectory;
                _files[_fileCount].size = isDirectory ? 0 : entry.size();

                // A name that could not be copied ends the listing: an entry
                // without one cannot be shown, sorted or opened
                if (_files[_fileCount].name.length() == 0)
                {
                    _isListingIncomplete = true;
                    entry.close();
                    break;
                }
                _fileCount++;
            }
        }

        entry.close();
        entry = dir.openNextFile();
    }

    return entryCount;
}

// Load files and directories into _files array. The listing is cut short,
// and marked as incomplete, at what the heap has room for; the entries that
// were read stay usable.
bool FileBrowser::_loadDirectoryContents()
{
    // Clear existing files
    _fileCount = 0;
    _isListingIncomplete = false;
    _entryTotal = 0;

    File dir = SD.open(_currentDirectory.c_str());
    if (!dir)
    {
        return false;
    }

    if (!dir.isDirectory())
    {
        dir.close();
        return false;
    }

    // A scan starts from an empty bar, which it has unless something else
    // moved it
    if (getProgressValue() != 0)
    {
        setProgressValue(0);
    }

    // First pass: count entries to determine required capacity. The count is
    // clamped to the uint8_t capacity below.
    uint16_t entryCount = _scanDirectory(dir, false);

    setProgressValue(PROGRESS_COUNTED);

    dir.close();

    // The entries of the folder shown before go first, with their names and
    // the rows the menu holds for them, so that they do not count against
    // this one. The rows stay on the screen until the new ones are drawn.
    delete[] _files;
    _files = nullptr;
    _fileCapacity = 0;
    _freeMenuItems();

    // As many entries as uint8_t indices allow and the heap has room for,
    // found by asking for all of it in one block
    uint8_t capacity = (entryCount > 255) ? 255 : (uint8_t)entryCount;
    while (capacity > 0)
    {
        void *probe = malloc(LISTING_HEADROOM_BYTES + capacity * (sizeof(FileEntry) + LISTING_ENTRY_HEAP_BYTES));
        if (probe != nullptr)
        {
            free(probe);
            break;
        }
        capacity--;
    }
    _ensureFileCapacity(capacity); // Without the array, no entry below finds room

    // Reset directory position for second pass. A File that did not open
    // must not be read: the SD library does not check it.
    dir = SD.open(_currentDirectory.c_str());
    if (!dir)
    {
        setProgressValue(0); // Nothing is in progress any more
        return false;
    }

    // Second pass: add entries to array
    _entryTotal = entryCount;
    _scanDirectory(dir, true);

    // An entry that was counted and is not held, with no file left out by
    // the filter, was lost on the way: there was no memory for the copy of
    // its name that it is judged by
    if (_entryTotal > _fileCount)
    {
        _isListingIncomplete = true;
    }

    setProgressValue(PROGRESS_READ);

    dir.close();

    // Sort entries: directories first, then files, both alphabetically (simple bubble sort)
    for (uint8_t i = 0; i < _fileCount - 1; i++)
    {
        for (uint8_t j = 0; j < _fileCount - i - 1; j++)
        {
            bool swap = false;

            // ".." always comes first
            if (_files[j + 1].name == "..")
            {
                swap = true;
            }
            else if (_files[j].name == "..")
            {
                swap = false;
            }
            else if (_files[j].isDirectory != _files[j + 1].isDirectory)
            {
                // Directories before files
                swap = _files[j + 1].isDirectory;
            }
            else
            {
                // Alphabetical within same type (case-insensitive comparison)
                swap = strcasecmp(_files[j].name.c_str(), _files[j + 1].name.c_str()) > 0;
            }

            // The entries change places without their names being copied,
            // which could fail and leave an entry without one
            if (swap)
            {
                FileEntry temp = static_cast<FileEntry &&>(_files[j]);
                _files[j] = static_cast<FileEntry &&>(_files[j + 1]);
                _files[j + 1] = static_cast<FileEntry &&>(temp);
            }
        }
    }

    setProgressValue(0); // Nothing is in progress any more
    return true;
}

// Go to the specified directory and list it
bool FileBrowser::_navigateToDirectory(const String &dir)
{
    // Without a root there is nowhere the browser is allowed to be
    if (_rootDirectory.length() == 0)
    {
        return false;
    }

    String newPath;

    // The entries are replaced on the way, and dir may be the name of one
    const bool goesUp = (dir == "..");

    if (goesUp)
    {
        newPath = _getParentDirectory(_currentDirectory);
    }
    else if (dir.startsWith("/"))
    {
        newPath = _normalizePath(dir);
    }
    else
    {
        // Relative path
        newPath = _currentDirectory;
        _appendToPath(newPath, dir);
        newPath = _normalizePath(newPath);
    }

    // Check root restriction. Compared component-wise: a plain prefix test
    // accepts "/logsecret" for a root of "/logs".
    if (_hasRootRestriction && !pathIsWithin(newPath.c_str(), _rootDirectory.c_str()))
    {
        notifyF(F("Outside root folder"));
        return false;
    }

    // Verify directory exists. A card that was not mounted, because there was
    // none when the browser opened, gets its chance here.
    File testDir = SDCard.mount() ? SD.open(newPath.c_str()) : File();
    if (!testDir || !testDir.isDirectory())
    {
        if (testDir)
            testDir.close();
        notifyF(F("Folder not found"));
        return false;
    }
    testDir.close();

    // The folder becomes the current one only if it can be listed, so that a
    // failure leaves the browser at a folder reloadDirectory() can read. The
    // strings change places without being copied.
    String previousDirectory = static_cast<String &&>(_currentDirectory);
    _currentDirectory = static_cast<String &&>(newPath);
    if (!_showDirectory(false, &previousDirectory))
    {
        return false;
    }

    // Back in the folder above, the row of the folder that was left is the
    // selected one. Its name is what follows the last slash of its path.
    if (goesUp && previousDirectory.length() > 0)
    {
        _findAndSelectFile(previousDirectory.c_str() + previousDirectory.lastIndexOf('/') + 1);
    }

    return true;
}

// Extend the path of a folder to that of an entry in it
void FileBrowser::_appendToPath(String &path, const String &name)
{
    if (!path.endsWith("/"))
        path += "/";
    path += name;
}

// Normalize directory path
String FileBrowser::_normalizePath(const String &path) const
{
    char buffer[MAX_PATH_LENGTH];

    if (!normalizePath(path.c_str(), buffer, sizeof(buffer)))
    {
        // Too long to represent. Fall back to root rather than returning a
        // half-collapsed path that the containment check would then accept.
        return String("/");
    }

    return String(buffer);
}

// Get parent directory path
String FileBrowser::_getParentDirectory(const String &path) const
{
    if (path == "/")
        return "/";

    int lastSlash = path.lastIndexOf("/");
    if (lastSlash <= 0)
        return "/";

    return path.substring(0, lastSlash);
}

// Whether a file is listed. Every file is: this is where a subclass narrows
// the listing. It is asked once for each file of a folder that is being
// listed, with the name of the file and no path, and never about a hidden
// file or one without a name. Folders are not put to it. They are always
// listed, so that no file a subclass wants shown is out of reach.
bool FileBrowser::_isValidFile(const String &filename)
{
    (void)filename;
    return true;
}

// Set what creates the browser a file viewer leads back to
//
// setScreen() deletes the browser when a viewer takes over, and the way back
// creates one. For a subclass that is the function it gives here, which
// returns a new object of its class, or nullptr without the memory for one.
// The object is then given the root, the folder, the selected file, the text
// extensions, the title and the back screen of the browser that was left.
// What a subclass keeps in members of its own is as its constructor leaves
// it. Without a function, which nullptr asks for again, the browser that
// comes back is a plain FileBrowser.
void FileBrowser::_setBrowserFactory(BrowserFactory factory)
{
    _browserFactory = factory;
}

// Check if file should open with TextFileViewer
bool FileBrowser::_isTextFile(const String &filename) const
{
    int dotIndex = filename.lastIndexOf(".");
    if (dotIndex == -1)
        return false;

    String extension = filename.substring(dotIndex + 1);
    extension.toLowerCase();

    for (uint8_t i = 0; i < _textExtensionCount; i++)
    {
        if (extension == _textExtensions[i])
            return true;
    }

    return false;
}

// Find an entry of the current directory by its name and select it. The rows
// are on the screen with one of them selected, and are drawn again only for
// another.
void FileBrowser::_findAndSelectFile(const char *name)
{
    for (uint8_t i = 0; i < _fileCount; i++)
    {
        if (strcasecmp(_files[i].name.c_str(), name) == 0)
        {
            if (i != _getSelectedMenuItemIndex())
            {
                _setSelectedMenuItemIndex(i);
            }
            return;
        }
    }
}

// Update menu items from _files array. Row and entry share an index.
//
// A folder with nothing to list says so in a row of its own, which follows
// the entry for the folder above where there is one. That row is a message
// and not an entry: _isMenuItemEnabled() below reports it disabled, so it
// draws greyed and without the selection marker.
//
// The menu copies every name and may run out of memory doing so. A row it
// could not copy stays in its place without text and cannot be selected: the
// listing then counts as incomplete, and by how much is not known. With no
// row copied at all there is nothing to show, and that is reported as a
// failure.
bool FileBrowser::_updateMenuItems()
{
    const bool isEmpty = !_isListingIncomplete && (_fileCount == 0 || (_fileCount == 1 && _files[0].name == ".."));
    const uint8_t rowCount = (uint8_t)(_fileCount + (isEmpty ? 1 : 0));

    // Create menu item array
    const char **menuItems = new (std::nothrow) const char *[rowCount];
    if (!menuItems)
    {
        return false;
    }
    for (uint8_t i = 0; i < _fileCount; i++)
    {
        menuItems[i] = _files[i].name.c_str();
    }
    if (isEmpty)
    {
        menuItems[_fileCount] = "Folder is empty";
    }

    setMenuItems(menuItems, rowCount);
    delete[] menuItems;

    const uint8_t stored = _getStoredMenuItemCount();
    if (stored == 0)
    {
        return false;
    }
    if (stored < rowCount)
    {
        _isListingIncomplete = true;
        _entryTotal = 0;
    }
    return true;
}

// Convert file size to readable string
String FileBrowser::_getFileSizeString(uint32_t size) const
{
    if (size < 1024)
    {
        return String(size) + "B";
    }
    else if (size < 1024UL * 1024UL)
    {
        return String(size / 1024) + "K";
    }
    else
    {
        return String(size / (1024UL * 1024UL)) + "M";
    }
}

// Add file extension to open with TextFileViewer
void FileBrowser::addTextExtension(String extension)
{
    extension.toLowerCase();

    // Check if already exists
    for (uint8_t i = 0; i < _textExtensionCount; i++)
    {
        if (_textExtensions[i] == extension)
            return;
    }

    // A uint8_t count saturates at 255, where +1 truncates to 0 and skips the
    // grow entirely, leaving the write below past the end of the array.
    if (_textExtensionCount == 255)
        return;

    if (!_ensureTextExtensionCapacity((uint8_t)(_textExtensionCount + 1)))
        return;

    _textExtensions[_textExtensionCount] = extension;
    _textExtensionCount++;
}

// Empty the list of text extensions. No file is a text file then, and every
// file opens with BinaryFileViewer, until extensions are added again.
void FileBrowser::clearTextExtensions()
{
    _textExtensionCount = 0;
}

// Put the built-in list of text extensions back, in place of whatever the
// list holds. Without the memory for it the list stays as it is.
void FileBrowser::resetTextExtensions()
{
    if (_ensureTextExtensionCapacity(2))
    {
        _textExtensions[0] = "log";
        _textExtensions[1] = "txt";
        _textExtensionCount = 2;
    }
}

// Set text extensions array
void FileBrowser::setTextExtensions(const String *extensions, uint8_t count)
{
    if (!extensions)
        return;

    // A failed grow leaves the old, smaller array in place. Store what fits
    // rather than assigning the requested count and writing past the end.
    _ensureTextExtensionCapacity(count);
    if (count > _textExtensionCapacity)
        count = _textExtensionCapacity;

    _textExtensionCount = count;

    for (uint8_t i = 0; i < _textExtensionCount; i++)
    {
        _textExtensions[i] = extensions[i];
        _textExtensions[i].toLowerCase();
    }
}

// Public method to navigate to directory
bool FileBrowser::navigateToDirectory(String directory)
{
    return _navigateToDirectory(directory);
}

// Get current directory path
String FileBrowser::getCurrentDirectory() const
{
    return _currentDirectory;
}

// Refresh current directory contents. The card is mounted again first, which
// makes this the way out of "No SD card" once a card is in the slot.
//
// The selected entry is selected again if the folder still has it. The
// entries go with the reload, so its name is kept aside, and on the stack: a
// block on the heap would lie in the way of the new listing.
void FileBrowser::reloadDirectory()
{
    char selected[SHORT_NAME_SIZE] = "";
    const uint8_t index = _getSelectedMenuItemIndex();
    if (index < _fileCount && _files[index].name.length() > 0 && _files[index].name.length() < sizeof(selected))
    {
        strcpy(selected, _files[index].name.c_str());
    }

    if (_showDirectory(true) && selected[0] != '\0')
    {
        _findAndSelectFile(selected);
    }
}

// Handle an input as a menu does. While the browser shows that the card or a
// folder could not be read, the select button reads it again.
Screen *FileBrowser::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    if (isActive() && _canRetry && (action & BUTTON_SELECT))
    {
        reloadDirectory();
        return nullptr;
    }

    return MenuScreen::actionTaken(action, offsetX, offsetY);
}

// Text of the header. At the root that is the title. Below it the header
// says where the browser is: the path of the current directory, of which the
// end is kept when the header has no room for all of it.
const char *FileBrowser::_getHeaderText(char *buffer, uint8_t size) const
{
    if (_currentDirectory == _rootDirectory)
    {
        return getTitle();
    }

    fitPathTail(_currentDirectory.c_str(), buffer, size);
    return buffer;
}

// Draw the rows, or "Loading..." in their place while the card is read and
// there are none to show: before the first listing, and from a message that
// said why there was none
void FileBrowser::_drawContent()
{
    if (!_isLoading)
    {
        MenuScreen::_drawContent();
        return;
    }

    const uint8_t textSize = isSmallDisplay() ? 1 : 2;
    const uint16_t left = _getContentLeft();
    const uint16_t top = _getContentTop();
    const uint16_t width = _getContentWidth();
    const uint16_t height = _getContentHeight();

    char text[11];
    strcpy_P(text, PSTR("Loading..."));

    Adafruit_GFX &gfx = M1Shield.getGFX();
    gfx.fillRect(left, top, width, height, M1Shield.convertColor(UI_COLOR_SCREEN_BG));
    gfx.setTextColor(M1Shield.convertColor(UI_COLOR_SCREEN_FG));
    gfx.setTextSize(textSize);
    _drawCenteredText(text, left, top + centeredOffset(height, uiCharHeight(textSize)), width, uiCharWidth(textSize));
}

// Draw the footer with the hints for the state the browser is in: none while
// the card is read, the menu button where it leads back and SELECT while
// SELECT reads the card again, and otherwise those of the listing
void FileBrowser::_drawFooter()
{
    _drawFooterHints(fileBrowserHints(_isLoading, _canRetry, hasBackScreen(), _getMenuHints()));
}

// The row that says a folder is empty is a message, not a file
bool FileBrowser::_isMenuItemEnabled(uint8_t index) const
{
    return index < _fileCount;
}

// Handle file/directory selection
Screen *FileBrowser::_getSelectedMenuItemScreen(int index)
{
    if (index < 0 || index >= (int)_fileCount)
    {
        return nullptr;
    }

    FileEntry &selected = _files[index];

    if (selected.isDirectory)
    {
        // Navigate to directory; the header says where that is
        _navigateToDirectory(selected.name);
        return nullptr; // Stay on this screen
    }
    else
    {
        // Open file with appropriate viewer
        String fullPath = _currentDirectory;
        _appendToPath(fullPath, selected.name);

        // The viewer is given the way back to this browser as it is now. A
        // restricted browser does not open a file without it, and neither
        // does one of a subclass: the way back would be a plain browser that
        // is confined to nothing.
        ViewState *state = new (std::nothrow) ViewState();
        ContentScreen *viewer = nullptr;
        if (state != nullptr || (!_hasRootRestriction && _browserFactory == nullptr))
        {
            if (_isTextFile(selected.name))
            {
                viewer = new (std::nothrow) TextFileViewer(fullPath.c_str());
            }
            else
            {
                viewer = new (std::nothrow) BinaryFileViewer(fullPath.c_str());
            }
        }

        if (viewer == nullptr)
        {
            delete state;
            notifyF(F("Out of memory"));
            return nullptr;
        }

        // Nothing is taken out of this browser before the viewer exists
        if (state != nullptr)
        {
            _moveToViewState(*state, selected.name);
        }
        viewer->setBackScreen(_createFromViewState, state, _freeViewState);

        return viewer;
    }
}

// Show file sizes
const char *FileBrowser::_getMenuItemConfigValue(uint8_t index)
{
    if (index >= _fileCount)
        return nullptr;

    const FileEntry &entry = _files[index];

    if (entry.isDirectory)
    {
        if (entry.name == "..")
            return "UP";
        else
            return "DIR";
    }
    else
    {
        // The text is held in the browser: the menu draws it after this returns
        _sizeText = _getFileSizeString(entry.size);
        return _sizeText.c_str();
    }
}

// Check if a path contains a filename (has an extension)
bool FileBrowser::_isFilePath(const String &path) const
{
    int lastSlash = path.lastIndexOf('/');
    int lastDot = path.lastIndexOf('.');

    // If there's a dot after the last slash (or no slash), it's likely a filename
    return (lastDot > lastSlash);
}

// Parse a file path into directory and filename components
void FileBrowser::_parseFilePath(const String &filePath, String &directory, String &filename) const
{
    int lastSlash = filePath.lastIndexOf('/');

    if (lastSlash == -1)
    {
        // No slash found - treat as filename in root
        directory = "/";
        filename = filePath;
    }
    else
    {
        // Split at the last slash
        directory = filePath.substring(0, lastSlash);
        if (directory.length() == 0)
        {
            directory = "/"; // Root directory
        }
        filename = filePath.substring(lastSlash + 1);
    }
}
