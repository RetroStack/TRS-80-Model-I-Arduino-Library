/*
 * FileBrowser.cpp - MenuScreen for browsing SD card directories and files
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

// Built only into a sketch that brings both the SD library and the Adafruit
// GFX Library in, as including this screen's header does. The test comes
// before every include: avr-gcc 7.3 skips an #include of a header that an
// earlier __has_include did not find (GCC bug 80753), and arduino-cli would
// then not add the library to the build. CONTRIBUTING.md has the rule.
#if __has_include(<SD.h>) && __has_include(<Adafruit_GFX.h>)

#include "FileBrowser.h"
#include "M1Shield.h"
#include "SDCard.h"
#include "utils.h"
#include <new>

// The name of the entry for the folder above and the path of the top of the
// card, in flash, and the tests and texts made of them
static const char UP_NAME[] PROGMEM = "..";
static const char TOP_PATH[] PROGMEM = "/";

static bool isUpName(const String &name) { return strcmp_P(name.c_str(), UP_NAME) == 0; }
// A path that could not be copied has no text, and is not the top
static bool isTopPath(const String &path)
{
    const char *text = path.c_str();
    return text != nullptr && strcmp_P(text, TOP_PATH) == 0;
}
static const __FlashStringHelper *upName() { return reinterpret_cast<const __FlashStringHelper *>(UP_NAME); }
static const __FlashStringHelper *topPath() { return reinterpret_cast<const __FlashStringHelper *>(TOP_PATH); }

// Longest path this browser will build. SD short names are 12 characters, so
// this allows deep nesting while keeping the working buffer off the heap.
constexpr size_t MAX_PATH_LENGTH = 128;

// What a listing may take of the heap. Besides its FileEntry, an entry needs
// its name, the copy of the name that the menu keeps, a pointer in the menu's
// array and one in the array the menu is filled from. A short name is 12
// characters and a terminator, and the allocator adds 2 bytes to each block.
// heapHasRoom() keeps its headroom free beside them for what the browser does
// next. Opening a file takes the most: the viewer, the state that leads back
// here and the path of the file, a few hundred bytes together.
constexpr size_t LISTING_NAME_HEAP_BYTES = 13 + 2;
constexpr size_t LISTING_ENTRY_HEAP_BYTES = 2 * LISTING_NAME_HEAP_BYTES + 2 * sizeof(char *);

// A short name of the card and its terminator
constexpr size_t SHORT_NAME_SIZE = 13;

// Where the progress bar stands while a folder is listed. Its entries are
// counted, read and sorted, and the bar is empty again when the listing is
// made. It is never full while there is work left.
constexpr uint8_t PROGRESS_COUNTED = 30; // The entries are counted, and are read next
constexpr uint8_t PROGRESS_READ = 70;    // The entries are read, and are sorted next

// Mount the card for a listing, and say what stands in the way when that
// fails: UI_TEXT_COUNT for a card that is mounted. A mount that is remembered
// is made again where remount asks for it, and one that fails then shows that
// there is no card, whatever the cause. With none, the card is asked what it
// is. That initialises it once, as a mount does, so an empty slot costs its
// time-out once; it mounts a card that answers and holds a FAT volume, and
// tells a card that fails and one without such a volume from an empty slot.
// A card in the slot is initialised once more than by a mount alone.
static UIText mountCard(bool remount)
{
    if (SDCard.isMounted())
    {
        return (!remount || SDCard.remount()) ? UI_TEXT_COUNT : UI_TEXT_NO_CARD;
    }

    return cardStatusText(SDCard.getStatus());
}

// Write a text from flash into buffer with first in place of its first "%u"
// and second in place of the next, in decimal, as snprintf() would for that
// format: cut short at size - 1 characters and always terminated, and
// nothing written for a size of 0. No other format is taken.
static void formatCounts(char *buffer, uint8_t size, const __FlashStringHelper *text, uint16_t first, uint16_t second)
{
    if (size == 0)
    {
        return;
    }

    const char *next = reinterpret_cast<const char *>(text);
    uint8_t length = 0;
    for (char c = pgm_read_byte(next); c != '\0'; c = pgm_read_byte(++next))
    {
        // What goes into the buffer for this character, the last first: the
        // character itself, or the digits of the number "%u" stands for
        char pending[5];
        uint8_t count = 0;
        if (c == '%' && pgm_read_byte(next + 1) == 'u')
        {
            next++;
            uint16_t number = first;
            first = second;
            do
            {
                pending[count++] = (char)('0' + number % 10);
                number /= 10;
            } while (number != 0);
        }
        else
        {
            pending[count++] = c;
        }

        while (count > 0 && length + 1 < size)
        {
            buffer[length++] = pending[--count];
        }
    }
    buffer[length] = '\0';
}

// What a file viewer holds of the browser it was opened from, so that going
// back rebuilds that browser and not a default one. setScreen() deletes the
// browser before the viewer opens, so the strings and the extension list move
// in here instead of being copied, and the browser that is created on the way
// back takes them out again. The title and the button labels are copies. The
// state also holds what creates that browser, for one of a subclass.
// Whatever is still inside when the state is destroyed is released with it:
// the browser's own back context through the function that came with it.
struct FileBrowser::ViewState
{
    String rootDirectory;                         // Empty for a browser without a usable root
    String currentDirectory;                      // Folder the file was opened from
    String selectedFilename;                      // The file, to select it again
    String *textExtensions;                       // The browser's extension array itself
    char *title;                                  // Copy of the title, nullptr for none
    char *buttonItems;                            // Copy of the button labels, one behind the other with their terminators; nullptr for none
    ILogger *logger;                              // The browser's logger; nullptr for none
    BackScreenFactory backScreenFactory;          // The browser's own back destination
    void *backScreenContext;                      // Its context, owned by the state while it is in here
    BackScreenContextFree backScreenContextFree;  // What releases that context
    BrowserFactory browserFactory;                // What creates the browser; nullptr for a plain FileBrowser
    uint8_t textExtensionCount;
    uint8_t textExtensionCapacity;
    uint8_t buttonItemCount;                      // Labels in buttonItems
    bool hasRootRestriction;
    bool keepsTitle;                              // Whether title is the browser's title; false when its copy failed

    ViewState();
    ~ViewState();
    ViewState(const ViewState &) = delete;
    ViewState &operator=(const ViewState &) = delete;
};

// An empty state, which has nothing to release
FileBrowser::ViewState::ViewState()
{
    textExtensions = nullptr;
    title = nullptr;
    buttonItems = nullptr;
    logger = nullptr;
    backScreenFactory = nullptr;
    backScreenContext = nullptr;
    backScreenContextFree = nullptr;
    browserFactory = nullptr;
    textExtensionCount = 0;
    textExtensionCapacity = 0;
    buttonItemCount = 0;
    hasRootRestriction = false;
    keepsTitle = false;
}

// Release what is still inside: the back context through its function, the extension array, the title and the labels
FileBrowser::ViewState::~ViewState()
{
    if (backScreenContext != nullptr && backScreenContextFree != nullptr)
    {
        backScreenContextFree(backScreenContext);
    }

    delete[] textExtensions;
    free(title);
    free(buttonItems);
}

// Constructor - handles all usage patterns intelligently
FileBrowser::FileBrowser(String directoryOrPath, String targetFile, bool restrictToRoot) : MenuScreen(),
                                                                                           _files(nullptr),
                                                                                           _fileCount(0),
                                                                                           _fileCapacity(0),
                                                                                           _textExtensions(nullptr),
                                                                                           _textExtensionCount(0),
                                                                                           _textExtensionCapacity(0),
                                                                                           _hasRootRestriction(restrictToRoot),
                                                                                           _isRootUnsettled(false),
                                                                                           _isListingIncomplete(false),
                                                                                           _isListingFiltered(false),
                                                                                           _isLoading(false),
                                                                                           _canRetry(false),
                                                                                           _entryTotal(0),
                                                                                           _browserFactory(nullptr)
{
    String directory = directoryOrPath;
    String filename = targetFile;

    // A path whose last part has a dot in it, given without a file to
    // select, may name a file to select or a folder to browse
    const bool mayBeFilePath = filename.length() == 0 && pathNamesFile(directoryOrPath.c_str());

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

    // A path that is refused is named in the log once the title is set
    bool isPathRefused = false;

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
        //
        // The root is kept in capitals, as the card lists its names, so that
        // it compares with the paths of the folders below it byte for byte.
        char root[MAX_PATH_LENGTH];
        if (normalizeRootPath(directory.c_str(), root, sizeof(root)))
        {
            pathToUpperCase(root);
            _rootDirectory = root;
            _isRootUnsettled = mayBeFilePath;
        }
        else
        {
            isPathRefused = true;
        }
        _currentDirectory = _rootDirectory;
    }
    else
    {
        // A path too long to represent leaves the browser at the top of the
        // card rather than at a half-collapsed path. A path without text,
        // nullptr or a String that found no memory, stands for the top too.
        if (!_normalizePath(directory, _currentDirectory))
        {
            _currentDirectory = topPath();
            isPathRefused = (directory.c_str() != nullptr);
        }
        _rootDirectory = topPath();
    }

    // Set default text file extensions
    const bool hasTextExtensions = resetTextExtensions();

    // Set the title; the footer says that the selected entry is opened
    setTitleF(F("File Browser"));
    _setActivateHint(UI_HINT_OPEN);

    // What was refused or lost above, with the title in the line; the lines
    // go to the logger of M1Shield, as the browser has none of its own yet
    if (isPathRefused)
    {
        const char *path = directoryOrPath.c_str(); // Null for a path without text
        if (path == nullptr)
        {
            path = "";
        }
        if (restrictToRoot)
        {
            ILogger::logErrF(getLogger(), F("FileBrowser[%s]: FileBrowser(): '%s' cannot be a root folder; nothing is listed"), _logName(), path);
        }
        else
        {
            ILogger::logWarnF(getLogger(), F("FileBrowser[%s]: FileBrowser(): '%s' is too long; the browser starts at /"), _logName(), path);
        }
    }
    if (!hasTextExtensions)
    {
        _logAllocFailure(F("FileBrowser[%s]: FileBrowser(): cannot allocate the text extensions; every file opens in BinaryFileViewer"));
    }
}

// Constructor from C strings. A null targetFile selects none, as an empty
// one does; a null path is a String without text, as the String form takes
// one that found no memory.
FileBrowser::FileBrowser(const char *directoryOrPath, const char *targetFile, bool restrictToRoot)
    : FileBrowser(String(directoryOrPath), String((targetFile != nullptr) ? targetFile : ""), restrictToRoot)
{
}

// Constructor from FlashStrings (F() macro). A null targetFile selects none:
// a String made from a null FlashString has no text on the board.
FileBrowser::FileBrowser(const __FlashStringHelper *directoryOrPath, const __FlashStringHelper *targetFile, bool restrictToRoot)
    : FileBrowser(String(directoryOrPath), (targetFile != nullptr) ? String(targetFile) : String(), restrictToRoot)
{
}

// Constructor for a path of nullptr, which the forms that take a C string and
// a FlashString would both take
FileBrowser::FileBrowser(decltype(nullptr), const char *targetFile, bool restrictToRoot)
    : FileBrowser((const char *)nullptr, targetFile, restrictToRoot)
{
}

// Take the configuration and place of the browser a file viewer was opened
// from. This browser was just created and has not been opened: what its
// constructor set of these gives way. Everything is taken out of the state,
// or copied from it, so that destroying the state afterwards releases nothing
// the browser now uses. The hint for activating an entry stays as the
// constructor left it, and so does the title when its copy had failed. The
// logger comes first, so that what the title and the labels log reaches it.
void FileBrowser::_takeViewState(ViewState &state)
{
    if (ILogger::isSet(state.logger))
    {
        setLogger(*state.logger);
    }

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

    if (state.keepsTitle)
    {
        setTitle(state.title);
    }

    // setButtonItems() copies the labels; it is handed one pointer to each
    if (state.buttonItems != nullptr)
    {
        const char **labels = new (std::nothrow) const char *[state.buttonItemCount];
        if (labels != nullptr)
        {
            const char *label = state.buttonItems;
            for (uint8_t i = 0; i < state.buttonItemCount; i++)
            {
                labels[i] = label;
                label += strlen(label) + 1;
            }
            setButtonItems(labels, state.buttonItemCount);
            delete[] labels;
        }
    }

    setBackScreen(state.backScreenFactory, state.backScreenContext, state.backScreenContextFree);
    state.backScreenContext = nullptr;

    // Also for a subclass that sets it somewhere else than in its constructor
    _browserFactory = state.browserFactory;
}

// Hand this browser's configuration and place over to a file viewer. Strings
// and the extension array move. The title and the button labels are copied,
// each in one block: a copy that fails leaves that part out, and the browser
// that is rebuilt has what its constructor gives it instead. The browser is
// left without a root and without entries, which lets it go nowhere and open
// nothing until setScreen() deletes it.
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
    state.keepsTitle = (title == nullptr || state.title != nullptr);

    // A label that could not be copied when it was set is an empty one here
    const uint8_t labelCount = _getButtonItemCount();
    size_t labelBytes = 0;
    for (uint8_t i = 0; i < labelCount; i++)
    {
        const char *label = _getButtonItem(i);
        labelBytes += ((label != nullptr) ? strlen(label) : 0) + 1;
    }
    state.buttonItems = (labelCount > 0) ? (char *)malloc(labelBytes) : nullptr;
    if (state.buttonItems != nullptr)
    {
        char *copy = state.buttonItems;
        for (uint8_t i = 0; i < labelCount; i++)
        {
            const char *label = _getButtonItem(i);
            strcpy(copy, (label != nullptr) ? label : "");
            copy += strlen(copy) + 1;
        }
        state.buttonItemCount = labelCount;
    }
    state.logger = getLogger();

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
    delete[] _files;
    delete[] _textExtensions;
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

    // Move the existing extensions: a move allocates nothing and cannot
    // fail, where a copy that found no memory would lose an extension
    for (uint8_t i = 0; i < _textExtensionCount; i++)
    {
        newExtensions[i] = static_cast<String &&>(_textExtensions[i]);
    }

    // Clean up old array
    delete[] _textExtensions;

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
    // that was swapped would go unnoticed. The file the browser was given is
    // selected by the first listing that succeeds, once.
    _showDirectory(true, nullptr, nullptr, true);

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
//
// The rows are drawn once, with the entry selected that the caller names, or
// else, with selectTarget, the file the browser was given. That file is
// looked up here and not by the caller: settling the root can set it. Any
// listing that succeeds uses it up, with selectTarget or without.
bool FileBrowser::_showDirectory(bool remount, String *previousDirectory, const char *select, bool selectTarget)
{
    // A listing that follows a reason shown in its place says that the
    // folder is listed again
    const bool wasError = _hasErrorState();
    if (wasError)
    {
        _isLoading = true;
        _canRetry = false;
        _clearErrorState();
    }

    // Every reason but a root that cannot be used, or the loss of the root or
    // of the folder to list, may be gone when the card is read again.
    // UI_TEXT_COUNT stands for none.
    UIText problem = UI_TEXT_COUNT;
    bool canRetry = true;

    // A mount made here has just reached the card, which a remembered one
    // may not have done
    const bool freshMount = remount || !SDCard.isMounted();

    if (_rootDirectory.length() == 0)
    {
        // A root that was refused, or whose copy found no memory and has no
        // text
        problem = (_rootDirectory.c_str() == nullptr) ? UI_TEXT_NO_MEMORY : UI_TEXT_NO_ROOT;
        canRetry = false;
    }
    else if (_currentDirectory.length() == 0)
    {
        // The copy of the folder to list failed
        problem = UI_TEXT_NO_MEMORY;
        canRetry = false;
    }
    else if ((problem = mountCard(remount)) != UI_TEXT_COUNT)
    {
        // The card cannot be mounted, for the reason the text names
    }
    else if (_isRootUnsettled && !_settleRoot())
    {
        // The card has nothing by the name of the root, or could not say;
        // it is asked again
        problem = UI_TEXT_NO_ROOT;
    }
    else if (!_loadDirectoryContents(freshMount))
    {
        // A listing that failed because the card could not be mounted again
        // says that there is no card, as _navigateToDirectory() does
        problem = SDCard.isMounted() ? UI_TEXT_NO_FOLDER : UI_TEXT_NO_CARD;
    }
    else if (_fileCount == 0 && _isListingIncomplete)
    {
        // The folder has entries and none of them could be listed
        problem = UI_TEXT_NO_MEMORY;
    }
    else
    {
        _isLoading = false;

        // The header names the folder, so it is drawn again after a move:
        // with the rows when they are set, its path laid out beside the
        // position in the new listing, and both in one push
        if (previousDirectory != nullptr)
        {
            _invalidateHeader();
        }

        if (select == nullptr && selectTarget && _targetFilename.length() > 0)
        {
            select = _targetFilename.c_str();
        }
        if (!_updateMenuItems(select))
        {
            // The entries could not be given to the menu
            problem = UI_TEXT_NO_MEMORY;
        }
        else
        {
            // Any listing that succeeds uses up the file the browser was
            // given, also one a move made, which does not select it: it is
            // never selected in another folder later
            _targetFilename.remove(0);
        }
    }

    if (problem != UI_TEXT_COUNT)
    {
        // The warning of the error state has the reason; this has the folder.
        // Without memory, only while the stack has room for the line.
        if (ILogger::isSet(getLogger()) && (problem != UI_TEXT_NO_MEMORY || hasAllocFailureLogStack()))
        {
            const char *path = _currentDirectory.c_str(); // Null when the copy of the folder failed
            getLogger()->debugF(F("FileBrowser[%s]: _showDirectory(): '%s' is not listed"), _logName(), (path != nullptr) ? path : "");
        }

        if (previousDirectory != nullptr)
        {
            _currentDirectory = static_cast<String &&>(*previousDirectory);
        }

        // No entry and no row is left, so that the two cannot disagree. The
        // rows go without a redraw: the message draws the screen, once.
        _fileCount = 0;
        _freeMenuItems();
        _isLoading = false;
        _canRetry = canRetry;
        _setErrorState(uiText(problem));
        return false;
    }

    if (wasError)
    {
        ILogger::logInfoF(getLogger(), F("FileBrowser[%s]: _showDirectory(): '%s' is listed again"), _logName(), _currentDirectory.c_str());
    }

    if (_isListingIncomplete)
    {
        // The entry for the folder above is neither a file that is shown nor
        // one of the files there are. Without a count of those, the notice
        // has no numbers.
        const uint8_t above = (_fileCount > 0 && isUpName(_files[0].name)) ? 1 : 0;
        if (_entryTotal > _fileCount)
        {
            char text[24];
            formatCounts(text, sizeof(text), uiText(UI_TEXT_SHOWN_OF), (uint8_t)(_fileCount - above), (uint16_t)(_entryTotal - above));
            notify(text);
        }
        else
        {
            notifyF(uiText(UI_TEXT_NOT_ALL_SHOWN));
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
        entry.close(); // What the SD library allocated is freed also for a File that did not open
        return false;
    }

    const bool isDirectory = entry.isDirectory();
    entry.close();

    if (!isDirectory)
    {
        // The root starts with "/", as normalizeRootPath() gives it, so a
        // slash is found
        const int lastSlash = _rootDirectory.lastIndexOf('/');

        _targetFilename = pathBaseName(_rootDirectory.c_str());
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
// list. It also marks the listing as filtered, so that a folder left with no
// row does not say it is empty.
uint16_t FileBrowser::_scanDirectory(File &dir, bool keep)
{
    uint16_t entryCount = 0;

    // ".." entry if not at root or if root restriction allows it
    if (_hasEntryAbove())
    {
        entryCount++;

        if (keep)
        {
            char up[sizeof(UP_NAME)];
            strcpy_P(up, UP_NAME);
            _keepEntry(up, true, 0);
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
                _isListingFiltered = true;
            }
            else if (keep && !_keepEntry(name, isDirectory, isDirectory ? 0 : entry.size()))
            {
                // An entry that finds no room ends the listing, and so does a
                // name that could not be copied: an entry without one cannot
                // be shown, sorted or opened
                entry.close();
                break;
            }
        }

        entry.close();
        entry = dir.openNextFile();
    }

    return entryCount;
}

// Whether the listing of the current directory starts with the entry for the
// folder above: not at the top of the card, not at the root of a browser
// that is confined to it, and not without a root, where nothing is entered
bool FileBrowser::_hasEntryAbove() const
{
    return _rootDirectory.length() > 0 && !isTopPath(_currentDirectory) && (!_hasRootRestriction || _currentDirectory != _rootDirectory);
}

// Whether SELECT reads the card again. It does while a reason that reading
// can change is shown, and on a listing without a single entry: a folder
// with no entry for the folder above is the top of the card or the root of a
// confined browser, and with nothing in it no row can be selected and MENU
// has nowhere to go up to. A card that was filled meanwhile is listed then.
bool FileBrowser::_canReadAgain() const
{
    return _canRetry || (!_isLoading && !_hasErrorState() && _fileCount == 0);
}

// Add an entry to the listing. One that finds no room in the array, or no
// memory for the copy of its name, is not kept, and the listing is then
// incomplete: an entry is kept only with its name.
bool FileBrowser::_keepEntry(const char *name, bool isDirectory, uint32_t size)
{
    if (_fileCount >= _fileCapacity)
    {
        _isListingIncomplete = true;
        return false;
    }

    FileEntry &entry = _files[_fileCount];
    entry.name = name;
    entry.isDirectory = isDirectory;
    entry.size = size;

    if (entry.name.length() == 0)
    {
        _isListingIncomplete = true;
        return false;
    }

    _fileCount++;
    return true;
}

// Give _files room for the entries of the current directory. The entries of
// the folder shown before go first, with their names and the rows the menu
// holds for them, so that they do not count against this one. The rows stay
// on the screen until the new ones are drawn.
void FileBrowser::_allocateEntries(uint16_t entryCount)
{
    delete[] _files;
    _files = nullptr;
    _fileCapacity = 0;
    _freeMenuItems();

    // As many entries as uint8_t indices allow and the heap has room for,
    // found by asking for all of it in one block
    uint8_t capacity = (entryCount > 255) ? 255 : (uint8_t)entryCount;
    while (capacity > 0 && !heapHasRoom(capacity * (sizeof(FileEntry) + LISTING_ENTRY_HEAP_BYTES)))
    {
        capacity--;
    }

    // Without the array, no entry finds room
    _files = (capacity > 0) ? new (std::nothrow) FileEntry[capacity] : nullptr;
    _fileCapacity = (_files != nullptr) ? capacity : 0;
}

// Sort the entries: the entry for the folder above first, then directories,
// then files, both alphabetically (simple bubble sort)
void FileBrowser::_sortEntries()
{
    for (uint8_t i = 0; i < _fileCount - 1; i++)
    {
        for (uint8_t j = 0; j < _fileCount - i - 1; j++)
        {
            bool swap = false;

            // ".." always comes first
            if (isUpName(_files[j + 1].name))
            {
                swap = true;
            }
            else if (isUpName(_files[j].name))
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
}

// Load files and directories into _files array. The listing is cut short,
// and marked as incomplete, at what the heap has room for; the entries that
// were read stay usable.
//
// The folder is opened through SDCard, which mounts the card afresh when a
// remembered mount does not answer, and opens nothing for a path that could
// not be copied. Its probe reads one byte, which can come from the block the
// SD library still holds: on FAT16 the top folder opens and is peeked at
// without the card, and then lists nothing. So a listing that comes back
// empty on a mount that was not just made is read once more on a fresh one.
// Every File the SD library returns is closed, also one that did not open:
// the library allocated a block for it.
bool FileBrowser::_loadDirectoryContents(bool freshMount)
{
    // Clear existing files
    _fileCount = 0;
    _isListingIncomplete = false;
    _isListingFiltered = false;
    _entryTotal = 0;

    File dir = SDCard.open(_currentDirectory.c_str());
    if (!dir || !dir.isDirectory())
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
    if (!freshMount && entryCount == (_hasEntryAbove() ? 1u : 0u))
    {
        dir.close();
        dir = SDCard.remount() ? SD.open(_currentDirectory.c_str()) : File();
        if (!dir)
        {
            dir.close();
            return false;
        }
        entryCount = _scanDirectory(dir, false);
    }

    setProgressValue(PROGRESS_COUNTED);

    dir.close();

    _allocateEntries(entryCount);

    // Reset directory position for second pass. A File that did not open
    // must not be read: the SD library does not check it.
    dir = SD.open(_currentDirectory.c_str());
    if (!dir)
    {
        dir.close();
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

    _sortEntries();

    setProgressValue(0); // Nothing is in progress any more
    return true;
}

// Go to the specified directory and list it
bool FileBrowser::_navigateToDirectory(const String &dir)
{
    // Without a root there is nowhere the browser is allowed to be, and a
    // path without text, nullptr or a String that found no memory, names
    // no folder
    if (_rootDirectory.length() == 0 || dir.c_str() == nullptr)
    {
        return false;
    }

    String newPath;

    // The entries are replaced on the way, and dir may be the name of one
    const bool goesUp = isUpName(dir);

    const bool isAbsolute = dir.c_str()[0] == '/';
    if (goesUp)
    {
        newPath = _getParentDirectory(_currentDirectory);
    }
    else if (isAbsolute)
    {
        newPath = dir;
    }
    else
    {
        // Relative path, built on the current directory
        newPath = _currentDirectory;
    }

    // Each of these paths has text. A copy that found no memory has none,
    // and an addition that found none leaves the folder it was to extend:
    // either would be taken for a path the browser cannot use, a folder of
    // that name at the top of the card or the same folder again.
    if (newPath.length() == 0 || (!goesUp && !isAbsolute && !_appendToPath(newPath, dir)))
    {
        notifyF(uiText(UI_TEXT_NO_MEMORY));
        return false;
    }

    // A path too long to represent names no folder the browser can be in;
    // it does not stand for the top of the card
    if (!goesUp && !_normalizePath(newPath, newPath))
    {
        return _refuseDirectory(newPath, uiText(UI_TEXT_NO_FOLDER));
    }

    // Check root restriction. Compared component-wise: a plain prefix test
    // accepts "/logsecret" for a root of "/logs".
    if (_hasRootRestriction && !pathIsWithin(newPath.c_str(), _rootDirectory.c_str()))
    {
        return _refuseDirectory(newPath, uiText(UI_TEXT_OUTSIDE_ROOT));
    }

    // Verify directory exists, through SDCard: a card that was not mounted,
    // because there was none when the browser opened, gets its chance here,
    // and so does one that was pulled and put back since its mount; a path
    // that could not be copied opens nothing. The notification says which of
    // the two stands in the way, the card or the folder. What the SD library
    // allocated is freed also for a File that did not open.
    File testDir = SDCard.open(newPath.c_str());
    const bool isFolder = testDir && testDir.isDirectory();
    testDir.close();
    if (!isFolder)
    {
        return _refuseDirectory(newPath, uiText(SDCard.isMounted() ? UI_TEXT_NO_FOLDER : UI_TEXT_NO_CARD));
    }

    // The folder becomes the current one only if it can be listed, so that a
    // failure leaves the browser at a folder reloadDirectory() can read. The
    // strings change places without being copied.
    String previousDirectory = static_cast<String &&>(_currentDirectory);
    _currentDirectory = static_cast<String &&>(newPath);

    // Back in the folder above, the row of the folder that was left is the
    // selected one. Its name is what follows the last slash of its path.
    const char *left = (goesUp && previousDirectory.length() > 0) ? pathBaseName(previousDirectory.c_str()) : nullptr;
    if (!_showDirectory(false, &previousDirectory, left))
    {
        return false;
    }

    // The input that led here acted on the folder that was left: held on,
    // its repeat would act on an entry of this one, such as the entry for
    // the folder above, and go back and forth with every repeat
    M1Shield.dropHeldInput();

    return true;
}

// Refuse to enter a folder: a debug line with its path as it was built or
// asked for, then the notification with the reason. Returns false, for the
// caller to return.
bool FileBrowser::_refuseDirectory(const String &path, const __FlashStringHelper *reason)
{
    const char *text = path.c_str(); // Null when the copy of the path failed
    ILogger::logDebugF(getLogger(), F("FileBrowser[%s]: _navigateToDirectory(): '%s' is not entered"), _logName(), (text != nullptr) ? text : "");
    notifyF(reason);
    return false;
}

// Extend the path of a folder to that of an entry in it; false when the
// path could not grow for want of memory, or the name has no text
bool FileBrowser::_appendToPath(String &path, const String &name)
{
    if ((path.length() == 0 || path.c_str()[path.length() - 1] != '/') && !path.concat('/'))
        return false;
    return path.concat(name);
}

// Normalize a directory path into out, in capitals as the card lists its
// names: a path a sketch gives in small letters then compares with the root
// and with the folders the browser builds from the listing. A path too long
// to represent is refused, out untouched, rather than handed back half
// collapsed for the containment check to accept. path and out may be the
// same string.
bool FileBrowser::_normalizePath(const String &path, String &out)
{
    char buffer[MAX_PATH_LENGTH];

    if (!normalizePath(path.c_str(), buffer, sizeof(buffer)))
    {
        return false;
    }

    pathToUpperCase(buffer);
    out = buffer;
    return true;
}

// Get parent directory path: the top of the card for a path without a slash
// after its first character, the top itself among them
String FileBrowser::_getParentDirectory(const String &path)
{
    int lastSlash = path.lastIndexOf('/');
    if (lastSlash <= 0)
        return topPath();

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
// extensions, the title, the button labels, the logger and the back screen
// of the browser that was left.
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
    int dotIndex = filename.lastIndexOf('.');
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
bool FileBrowser::_updateMenuItems(const char *select)
{
    const bool isEmpty = !_isListingIncomplete && (_fileCount == 0 || (_fileCount == 1 && isUpName(_files[0].name)));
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

    // The menu copies the texts, so the one from flash need not outlive this.
    // A folder whose files the filter left out is not empty, and says so.
    char emptyText[UI_TEXT_SIZE];
    if (isEmpty)
    {
        strcpy_P(emptyText, (const char *)uiText(_isListingFiltered ? UI_TEXT_NO_MATCH : UI_TEXT_FOLDER_EMPTY));
        menuItems[_fileCount] = emptyText;
    }

    // The row of the entry of that name is selected as the rows are set, so
    // that they are drawn once; without one the first entry is
    uint8_t selected = 0;
    for (uint8_t i = 0; select != nullptr && i < _fileCount; i++)
    {
        if (strcasecmp(_files[i].name.c_str(), select) == 0)
        {
            selected = i;
            break;
        }
    }

    // MENU goes up where a folder is above, and the footer says so: named
    // here, the menu syncs its footer with the hints the footer shows
    _setMenuButtonHint(_hasEntryAbove() ? UI_HINT_UP : UI_HINT_COUNT);
    _setMenuItems(menuItems, rowCount, selected);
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

    // The menu synced its footer with the hints of the rows. An empty top
    // folder adds SELECT to them, which the footer follows here.
    _syncFooterHints(_getFooterHints());
    return true;
}

// Lower-case a text extension and take one leading dot off it
//
// _isTextFile() compares what follows the last dot of a name, which an 8.3
// name has 3 characters of at most: a longer extension never matches, and
// one given with its dot would not either.
void FileBrowser::_normalizeTextExtension(String &extension, const __FlashStringHelper *function) const
{
    extension.toLowerCase();
    const char *text = extension.c_str();
    if (text != nullptr && text[0] == '.')
    {
        extension.remove(0, 1);
    }
    if (extension.length() > 3)
    {
        ILogger::logWarnF(getLogger(), F("FileBrowser[%s]: %S(): '%s' has more than 3 characters; no 8.3 name ends in it"), _logName(), function, extension.c_str());
    }
}

// Add file extension to open with TextFileViewer. True when the list has
// it afterwards, also when it had it already.
bool FileBrowser::addTextExtension(String extension)
{
    _normalizeTextExtension(extension, F("addTextExtension"));

    // Check if already exists
    for (uint8_t i = 0; i < _textExtensionCount; i++)
    {
        if (_textExtensions[i] == extension)
            return true;
    }

    // A uint8_t count saturates at 255, where +1 truncates to 0 and skips the
    // grow entirely, leaving the write below past the end of the array. A
    // copy that failed, of the argument or into the list, has no text.
    const bool full = (_textExtensionCount == 255);
    if (full || !_ensureTextExtensionCapacity((uint8_t)(_textExtensionCount + 1)) ||
        (_textExtensions[_textExtensionCount] = extension).c_str() == nullptr)
    {
        // A refused call and a failed allocation are errors; the second is
        // logged only with the stack for the line
        if (full || (ILogger::isSet(getLogger()) && canLogAllocFailure(getLogger())))
        {
            const char *text = extension.c_str();
            ILogger::logErrF(getLogger(), F("FileBrowser[%s]: addTextExtension(): '%s' cannot be stored; not added"), _logName(), (text != nullptr) ? text : "");
        }
        return false;
    }
    _textExtensionCount++;
    return true;
}

// Add file extension to open with TextFileViewer, from a C string
bool FileBrowser::addTextExtension(const char *extension)
{
    return addTextExtension(String(extension));
}

// Add file extension to open with TextFileViewer, from FlashString (F() macro)
bool FileBrowser::addTextExtensionF(const __FlashStringHelper *extension)
{
    return addTextExtension(String(extension));
}

// Empty the list of text extensions. No file is a text file then, and every
// file opens with BinaryFileViewer, until extensions are added again.
void FileBrowser::clearTextExtensions()
{
    _textExtensionCount = 0;
}

// Put the built-in list of text extensions back, in place of whatever the
// list holds. Without the memory for it the list stays as it is, and the
// result is false.
bool FileBrowser::resetTextExtensions()
{
    if (!_ensureTextExtensionCapacity(2))
    {
        return false;
    }
    _textExtensions[0] = F("log");
    _textExtensions[1] = F("txt");
    _textExtensionCount = 2;
    return true;
}

// Replace the list of text extensions; a count of 0 empties it. False for a
// null array, which changes nothing, and when fewer than count could be
// stored.
bool FileBrowser::setTextExtensions(const String *extensions, uint8_t count)
{
    if (!extensions)
        return false;

    // A failed grow leaves the old, smaller array in place. Store what fits
    // rather than assigning the requested count and writing past the end,
    // and leave out an entry whose copy failed.
    _ensureTextExtensionCapacity(count);
    const uint8_t fits = (count > _textExtensionCapacity) ? _textExtensionCapacity : count;

    uint8_t stored = 0;
    for (uint8_t i = 0; i < fits; i++)
    {
        _textExtensions[stored] = extensions[i];
        if (_textExtensions[stored].c_str() != nullptr)
        {
            _normalizeTextExtension(_textExtensions[stored], F("setTextExtensions"));
            stored++;
        }
    }
    _textExtensionCount = stored;

    // What was not stored found no memory, an error logged only with the
    // stack for the line
    if (stored < count && ILogger::isSet(getLogger()) && canLogAllocFailure(getLogger()))
    {
        ILogger::logErrF(getLogger(), F("FileBrowser[%s]: setTextExtensions(): %u of %u extensions cannot be stored"), _logName(), (unsigned)(count - stored), (unsigned)count);
    }
    return stored == count;
}

// Go to a folder and list it; false, with the browser left in the folder it
// was in, when it cannot be entered or listed
bool FileBrowser::navigateToDirectory(String directory)
{
    return _navigateToDirectory(directory);
}

// Navigate to directory, from a C string
bool FileBrowser::navigateToDirectory(const char *directory)
{
    return _navigateToDirectory(String(directory));
}

// Navigate to directory, from FlashString (F() macro)
bool FileBrowser::navigateToDirectoryF(const __FlashStringHelper *directory)
{
    return _navigateToDirectory(String(directory));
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
//
// Without an entry that was selected, the browser has listed nothing since
// it opened, or since a failure. Where nothing was listed yet, the file it
// was given to select, which a root that names a file sets only once the
// card has said so, is selected now. The first listing that succeeds uses
// it up, whatever made that listing, so that it is never selected in
// another folder later.
bool FileBrowser::reloadDirectory()
{
    char selected[SHORT_NAME_SIZE] = "";
    const uint8_t index = _getSelectedMenuItemIndex();
    if (index < _fileCount && _files[index].name.length() < sizeof(selected))
    {
        strcpy(selected, _files[index].name.c_str());
    }

    // The entry that was selected is selected again, or else the file the
    // browser was given, where nothing was listed before
    return _showDirectory(true, nullptr, (selected[0] != '\0') ? selected : nullptr, true);
}

// Handle an input as a menu does. While the browser shows why it lists
// nothing, the select button reads the card again, unless the reason is one
// that reading cannot change. So it does on an empty top folder.
Screen *FileBrowser::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    if (isActive() && _canReadAgain() && (action & (BUTTON_SELECT | BUTTON_JOYSTICK)))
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
        _drawEmptyTopHints(false);
        return;
    }

    _drawContentMessage(uiText(UI_TEXT_LOADING));
}

// Draw the hints of an empty top folder on a small display, where no footer
// shows them: compact, on the line under the row that says the folder is
// empty or that no file matches, in the column of its text, where the
// content area has room for the line. A folder below the top has the entry
// for the folder above, so only a top folder lists no entry at all. The line
// is drawn with the rows, and by _drawFooter() over a cleared line when the
// hints change while the rows stay, as for a back screen set meanwhile.
void FileBrowser::_drawEmptyTopHints(bool clear)
{
    if (!isSmallDisplay() || _getFooterHeight() != 0 || _isLoading || _hasErrorState() || _fileCount != 0)
        return;

    const uint16_t top = _getContentTop();
    _drawHintLine(_getFooterHints(), (uint16_t)(_getContentLeft() + UI_CHAR_WIDTH), (uint16_t)(top + ROW_SMALL_HEIGHT + 1),
                  saturatingSubtract(_getContentWidth(), UI_CHAR_WIDTH), (uint16_t)(top + _getContentHeight()), false, clear);
}

// The hints for the state the browser is in: none while the card is read,
// the menu button where it leads back and SELECT while SELECT reads the card
// again, and otherwise those of the listing
UIHintSet FileBrowser::_getFooterHints() const
{
    return fileBrowserHints(_isLoading, _canReadAgain(), hasBackScreen(), _getMenuHints(), _hasEntryAbove());
}

// Draw the footer with the hints for the state the browser is in. On a
// target without a footer the line under an empty top folder shows them, and
// follows when they change, as the line under an error does.
void FileBrowser::_drawFooter()
{
    const UIHintSet hints = _getFooterHints();
    const bool isChanged = (hints != _footerHints);
    _drawFooterHints(hints);
    if (isChanged)
    {
        _drawEmptyTopHints(true);
    }
}

// The row that says a folder is empty is a message, not a file
bool FileBrowser::_isMenuItemEnabled(uint8_t index) const
{
    return index < _fileCount;
}

// Handle file/directory selection
Screen *FileBrowser::_getSelectedMenuItemScreen(int index)
{
    // MENU without a back screen goes to the folder above, as the entry for
    // it does, and stops where the listing has no such entry: at the top of
    // the card and at the root of a browser that is confined to it
    if (index == ITEM_INDEX_BACK)
    {
        if (_hasEntryAbove())
        {
            _navigateToDirectory(upName());
        }
        return nullptr;
    }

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
        // Open file with appropriate viewer. A copy of the current directory
        // that failed would open a file of that name at the top of the card,
        // and a path that could not grow by the name the folder itself.
        String fullPath = _currentDirectory;
        if (fullPath.length() == 0 || !_appendToPath(fullPath, selected.name))
        {
            notifyF(uiText(UI_TEXT_NO_MEMORY));
            return nullptr;
        }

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
            _logAllocFailure(F("FileBrowser[%s]: _getSelectedMenuItemScreen(): cannot allocate the viewer or its way back"));
            delete state;
            notifyF(uiText(UI_TEXT_NO_MEMORY));
            return nullptr;
        }

        // The viewer logs where this browser does; what its constructor
        // logged went to the logger of M1Shield
        ILogger *logger = getLogger();
        if (ILogger::isSet(logger))
        {
            viewer->setLogger(*logger);
        }

        // Nothing is taken out of this browser before the viewer exists
        if (state != nullptr)
        {
            _moveToViewState(*state, selected.name);
        }
        else
        {
            _logAllocFailure(F("FileBrowser[%s]: _getSelectedMenuItemScreen(): cannot allocate the way back; MENU leads to a browser of the whole card"));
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

    // The text is held in the browser: the menu draws it after this returns
    if (entry.isDirectory)
    {
        strcpy_P(_sizeText, isUpName(entry.name) ? PSTR("UP") : PSTR("DIR"));
    }
    else
    {
        formatFileSize(entry.size, _sizeText);
    }
    return _sizeText;
}

// Parse a file path into directory and filename components: a path without
// a slash is a file in the top folder
void FileBrowser::_parseFilePath(const String &filePath, String &directory, String &filename)
{
    directory = _getParentDirectory(filePath);
    filename = pathBaseName(filePath.c_str());
}

#endif // __has_include(<SD.h>) && __has_include(<Adafruit_GFX.h>)
