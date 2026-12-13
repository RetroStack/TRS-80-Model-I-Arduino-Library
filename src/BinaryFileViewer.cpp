/*
 * BinaryFileViewer.cpp - ContentScreen for viewing binary files in hex dump format
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

// Built only into a sketch that brings both the SD library and the Adafruit
// GFX Library in, as including this screen's header does. The test comes
// before every include: avr-gcc 7.3 skips an #include of a header that an
// earlier __has_include did not find (GCC bug 80753), and arduino-cli would
// then not add the library to the build. CONTRIBUTING.md has the rule.
#if __has_include(<SD.h>) && __has_include(<Adafruit_GFX.h>)

#include "BinaryFileViewer.h"
#include "SDCard.h"

// The title of a viewer whose path names no file
static const char DEFAULT_TITLE[] PROGMEM = "Binary File Viewer";

// Largest text size: hexViewLayout() takes the cell of the dump in bytes of
// up to 255 pixels, and the cell is 6 pixels wide and 8 high at size 1
constexpr uint8_t MAX_TEXT_SIZE = 255 / UI_CHAR_HEIGHT;

// Constructor with filename, titled with the name of the file
BinaryFileViewer::BinaryFileViewer(const char *filename) : ContentScreen(),
                                                           _filename(filename),
                                                           _currentOffset(0),
                                                           _fileSize(0),
                                                           _fileOpen(false),
                                                           _pageBuffer(nullptr),
                                                           _bufferSize(0),
                                                           _layout(),
                                                           _bytesInBuffer(0),
                                                           _textSize(1)
{
    _setTitleFromPath(_filename.c_str(), (const __FlashStringHelper *)DEFAULT_TITLE);
}

// Constructor with filename from Arduino String object
BinaryFileViewer::BinaryFileViewer(String filename) : BinaryFileViewer(filename.c_str())
{
}

// Constructor with filename from FlashString
BinaryFileViewer::BinaryFileViewer(const __FlashStringHelper *filename) : BinaryFileViewer((const char *)nullptr)
{
    _filename = filename; // Copied from flash into the String that keeps it
    _setTitleFromPath(_filename.c_str(), (const __FlashStringHelper *)DEFAULT_TITLE);
}

// Constructor for a filename of nullptr, which the forms that take a C string
// and a FlashString would both take: no file, as a null filename
BinaryFileViewer::BinaryFileViewer(decltype(nullptr)) : BinaryFileViewer((const char *)nullptr)
{
}

// Destructor
BinaryFileViewer::~BinaryFileViewer()
{
    _freePageBuffer();
}

// File operations

// Load the page at the current offset into the buffer, which is set up for
// the file when there is none; UI_TEXT_COUNT when it is loaded, else what
// stands in the way: the card, the file that did not open, no memory for a
// page of it, or a read that failed
UIText BinaryFileViewer::_loadCurrentPage()
{
    // Nothing of an earlier page counts as read if this one fails
    _bytesInBuffer = 0;
    _fileOpen = false;

    // With nothing mounted the card is asked what it is in place of a mount,
    // as a FileBrowser does: that mounts a good card, also one put in after
    // a card that could not be mounted, costs an empty slot its time-out once
    // and names a card that does not work or holds no FAT volume.
    const bool isNamed = _filename.length() > 0;
    if (isNamed && !SDCard.isMounted())
    {
        const UIText problem = cardStatusText(SDCard.getStatus());
        if (problem != UI_TEXT_COUNT)
        {
            return problem;
        }
    }

    // Open file for reading; the card is mounted on first use. The file is
    // opened for every page, so a card that was pulled or swapped since the
    // last one is noticed here and not read through a handle to what it held.
    File file = SDCard.open(_filename.c_str(), FILE_READ);
    if (!file)
    {
        return fileOpenText(isNamed, SDCard.isMounted());
    }
    _fileOpen = true;

    // A file that has become shorter than the offset since its first page,
    // or ends exactly at it, has nothing to read there, which is no read
    // error: it is laid out again for its new size, as for a first page, and
    // its last page is shown, or the note that it is empty. The layout
    // depends on the size, so the size alone does not do.
    if (_pageBuffer != nullptr && file.size() <= _currentOffset)
    {
        _freePageBuffer();
    }

    // The first page since open(): lay the page out and allocate its buffer.
    // Pages are loaded by open() and the navigation methods, never while
    // drawing, so this is outside a render pass and the content area measured
    // is that of the primary target. Target 0 decides the layout that every
    // target then draws; one that is smaller shows the part that fits.
    if (_pageBuffer == nullptr)
    {
        _fileSize = file.size();
        _layout = hexViewLayout(_getContentWidth(), _getContentHeight(), (uint8_t)uiCharWidth(_textSize), (uint8_t)uiCharHeight(_textSize), _fileSize);
        _bufferSize = (uint16_t)(_layout.rowsPerPage * _layout.bytesPerRow);
        _pageBuffer = heapHasRoom(_bufferSize) ? (uint8_t *)malloc(_bufferSize) : nullptr;
        if (!_pageBuffer)
        {
            // Reset the size too - the navigation methods page by it
            _bufferSize = 0;
            file.close();
            return UI_TEXT_NO_MEMORY;
        }

        // An offset the file no longer reaches, because it has become
        // shorter since it was read, gives way to the last page
        if (_currentOffset >= _fileSize)
        {
            _currentOffset = (_fileSize == 0) ? 0 : pageFirstIndex(pageCount(_fileSize, _bufferSize) - 1u, _bufferSize);
        }
    }

    // File::read() returns -1 when the card fails. Only a count of bytes that
    // were read goes into _bytesInBuffer, which is all that is ever drawn.
    int bytesRead = -1;
    if (file.seek(_currentOffset))
    {
        bytesRead = file.read(_pageBuffer, _bufferSize);
    }
    file.close();

    if (bytesRead < 0)
    {
        return UI_TEXT_NO_READ;
    }

    _bytesInBuffer = (uint16_t)bytesRead;
    return UI_TEXT_COUNT;
}

// Load the current page and redraw it, or show the error
bool BinaryFileViewer::_showCurrentPage()
{
    // The reason stays on the screen in place of the page: the card, the
    // file that did not open, no memory for a page of it, or a read that
    // failed
    const UIText problem = _loadCurrentPage();
    if (problem != UI_TEXT_COUNT)
    {
        // The warning of the error state has the reason, and the title only
        // the name of the file: this line has its path. Without memory, only
        // while the stack has room for the line.
        if (ILogger::isSet(getLogger()) && (problem != UI_TEXT_NO_MEMORY || hasAllocFailureLogStack()))
        {
            const char *path = _filename.c_str(); // Null for a viewer given no path, or whose copy of it failed
            getLogger()->debugF(F("BinaryFileViewer[%s]: _showCurrentPage(): '%s' is not shown"), _logName(), (path != nullptr) ? path : "");
        }
        _setErrorState(uiText(problem));
        return false;
    }

    if (_hasErrorState())
    {
        ILogger::logInfoF(getLogger(), F("BinaryFileViewer[%s]: _showCurrentPage(): '%s' is shown again"), _logName(), _filename.c_str());
        _clearErrorState(); // Redraws the whole screen
    }
    else
    {
        _refreshContent(); // The header does not change with the page

        // The footer follows when the page no longer takes the hints it shows
        _syncFooterHints(_getViewerHints());
    }

    return true;
}

// Make the page at an offset the current one and show it
//
// A page that cannot be loaded leaves the viewer at the offset it was at,
// with the error in its place. The next turn then starts from there, where
// one that had kept the new offset would pass over a page.
bool BinaryFileViewer::_showPageAt(uint32_t offset)
{
    const uint32_t previousOffset = _currentOffset;

    _currentOffset = offset;
    if (_showCurrentPage())
    {
        return true;
    }

    _currentOffset = previousOffset;
    return false;
}

// Free page buffer memory
void BinaryFileViewer::_freePageBuffer()
{
    if (_pageBuffer)
    {
        free(_pageBuffer);
        _pageBuffer = nullptr;
    }
    _bufferSize = 0;
    _bytesInBuffer = 0;
}

// Whether SELECT reads the file again: with an error shown, and for a file
// that was read and has no bytes
bool BinaryFileViewer::_canRetry() const
{
    return _hasErrorState() || (_pageBuffer != nullptr && _fileSize == 0);
}

// The hints for the file and the offset as they are now
//
// The direction buttons have something to do where there is a page other
// than the one shown, and with an error shown, which they read again. While
// the page is read as the screen opens no button is read, so the frame that
// says so names none, as the browser's does.
UIHintSet BinaryFileViewer::_getViewerHints() const
{
    if (_pageBuffer == nullptr && !_hasErrorState())
    {
        return 0;
    }

    return binaryViewerHints(hasBackScreen(), getTotalPages() > 1 || _currentOffset > 0 || _hasErrorState(), _canRetry());
}

// Draw the footer with the hints for the file and the offset as they are now.
// On a target without a footer the line under the note of an empty file shows
// them, and follows when they change, as the line under an error does.
void BinaryFileViewer::_drawFooter()
{
    const UIHintSet shownHints = _footerHints;
    _drawFooterHints(_getViewerHints());
    if (_footerHints != shownHints && _pageBuffer != nullptr && _fileSize == 0)
    {
        _drawMessageHints(_footerHints, true);
    }
}

// Display methods

// Draw the hex dump content, or a note in its place while the file is read
// or for a file without bytes
void BinaryFileViewer::_drawContent()
{
    // Before a page is read, which is when open() draws the first frame, the
    // card is being read; a file without bytes has no page. Either is said in
    // place of the page, where an error would stand, as the text viewer does.
    // On a target without a footer the hints stand under the note, as under
    // an error: SELECT reads an empty file again, and while the card is read
    // there are none.
    if (_pageBuffer == nullptr || _fileSize == 0)
    {
        _drawContentMessage(uiText((_pageBuffer == nullptr) ? UI_TEXT_LOADING : UI_TEXT_FILE_EMPTY));
        _drawMessageHints(_getViewerHints(), false);
        return;
    }

    // The background also wipes the page shown before, so a redraw does not
    // need the screen cleared first.
    _fillContentArea(UI_COLOR_TEXT_BG);

    _displayBinaryContent();
}

// Display the hex dump and, where the layout has a row for it, the status line
//
// _drawContent() calls it only with a page loaded.
void BinaryFileViewer::_displayBinaryContent()
{
    // The layout the page was loaded for, so that every target draws the
    // bytes a page turn advances by.
    uint16_t bytesPerLine = _layout.bytesPerRow;
    uint16_t lineHeight = uiCharHeight(_textSize);
    const uint16_t charWidth = uiCharWidth(_textSize);
    // drawText() adds the content origin itself
    uint16_t startX = _layout.margin;
    uint16_t startY = _layout.margin;
    const uint16_t contentHeight = _getContentHeight();

    // Display hex dump
    for (uint16_t line = 0; line < _layout.rowsPerPage; line++)
    {
        uint32_t lineOffset = _currentOffset + (line * bytesPerLine);
        uint16_t lineStartInBuffer = line * bytesPerLine;
        uint16_t currentY = startY + (line * lineHeight);

        // Stop at the end of the data. Every row of the page fits the primary
        // target; a target that is lower stops at the last row it shows whole.
        if (lineStartInBuffer >= _bytesInBuffer || currentY + lineHeight > contentHeight)
            break;

        // The three parts of the row, put together on the stack: the
        // address, the bytes in hex and, where the layout has room for them,
        // their characters. Each is drawn in its color behind the one before.
        char row[HEX_ROW_SIZE];
        const uint16_t inRow = saturatingSubtract(_bytesInBuffer, lineStartInBuffer);
        const HexRowLengths lengths = formatHexRow(row, lineOffset, _layout.addressDigits, _pageBuffer + lineStartInBuffer,
                                                   (uint8_t)((inRow < bytesPerLine) ? inRow : bytesPerLine), (uint8_t)bytesPerLine, _layout.showAscii);
        const char *bytesText = row + lengths.address + 1;
        const char *charsText = bytesText + lengths.bytes + 1;

        uint16_t currentX = startX;
        drawText(currentX, currentY, row, UI_COLOR_HEX_ADDRESS_FG, _textSize);
        currentX += lengths.address * charWidth;
        drawText(currentX, currentY, bytesText, UI_COLOR_HEX_BYTES_FG, _textSize);
        currentX += lengths.bytes * charWidth;
        if (lengths.chars > 0)
        {
            drawText(currentX, currentY, charsText, UI_COLOR_TEXT_FG, _textSize);
        }
    }

    // Status line, in the row the layout keeps for it behind the rows of a
    // page, on a display that is high enough to show that row: as much of it
    // as the display has columns for, built on the stack, at text size 1
    // whatever the size of the rows
    uint16_t statusY = startY + (_layout.rowsPerPage * lineHeight);
    if (_layout.statusRow && statusY + lineHeight <= contentHeight)
    {
        char status[VIEWER_STATUS_SIZE];
        formatHexViewerStatus(status, viewerStatusSize(_getContentWidth(), startX, sizeof(status)), getCurrentPage(), getTotalPages(),
                              _currentOffset, _bytesInBuffer, _fileSize, _layout.addressDigits, isSmallDisplay());
        drawText(startX, statusY, status, UI_COLOR_STATUS_FG, 1);
    }
}

// Public methods

// Set the text size of the dump; an open viewer lays the page out again for it
void BinaryFileViewer::setTextSize(uint8_t size)
{
    // A size of 0 is taken as 1, as TextFileViewer takes it, and one above
    // MAX_TEXT_SIZE as that: its cell would not fit the bytes of hexViewLayout()
    _textSize = (size == 0) ? 1 : ((size > MAX_TEXT_SIZE) ? MAX_TEXT_SIZE : size);

    // The layout is made with the buffer of the first page: an open viewer
    // reads the file again for it, and one that is not open lays the page out
    // as it opens
    if (isActive())
    {
        refreshFile();
    }
}

// Get the text size of the dump
uint8_t BinaryFileViewer::getTextSize() const
{
    return _textSize;
}

// Get current file offset
uint32_t BinaryFileViewer::getCurrentOffset() const
{
    return _currentOffset;
}

// Get total file size
uint32_t BinaryFileViewer::getFileSize() const
{
    return _fileSize;
}

// Get the path of the file; a copy that found no memory has no text
const char *BinaryFileViewer::getFilename() const
{
    const char *path = _filename.c_str();
    return (path != nullptr) ? path : "";
}

// Check if the file could be opened the last time a page was read
bool BinaryFileViewer::isFileOpen() const
{
    return _fileOpen;
}

// Get current page number (1-based)
uint32_t BinaryFileViewer::getCurrentPage() const
{
    return getCurrentPageIndex() + 1;
}

// Get current page index (0-based)
uint32_t BinaryFileViewer::getCurrentPageIndex() const
{
    return pageOfIndex(_currentOffset, _bufferSize);
}

// Get total number of pages
uint32_t BinaryFileViewer::getTotalPages() const
{
    return pageCount(_fileSize, _bufferSize);
}

// Navigation methods

// Go to next page; false when there is none or it cannot be loaded
bool BinaryFileViewer::nextPage()
{
    if (pageHasNext(_currentOffset, _bufferSize, _fileSize))
    {
        return _showPageAt(_currentOffset + _bufferSize);
    }
    return false;
}

// Go to previous page; false at the start of the file or when it cannot be loaded
bool BinaryFileViewer::previousPage()
{
    if (_currentOffset == 0)
        return false;

    uint32_t pageSize = _bufferSize;
    return _showPageAt((_currentOffset >= pageSize) ? (_currentOffset - pageSize) : 0);
}

// Go to specific page (0-based); false when the file has no such page or it cannot be loaded
bool BinaryFileViewer::goToPage(uint32_t page)
{
    // A page below the count starts inside the file, so its start needs no
    // bound of its own
    if (page >= getTotalPages())
        return false;

    return _showPageAt(pageFirstIndex(page, _bufferSize));
}

// Go to specific file offset, which becomes the first byte of the page; false past the end of the file or when the page cannot be loaded
bool BinaryFileViewer::goToOffset(uint32_t offset)
{
    if (offset >= _fileSize)
        return false;

    return _showPageAt(offset);
}

// Read the file again: its size and the layout as on the first page, then
// the page at the current offset, or the last page when the file no longer
// reaches that offset; false when it cannot be read
bool BinaryFileViewer::refreshFile()
{
    _freePageBuffer();
    return _showCurrentPage();
}

// Go to last page; false when the file has no page or it cannot be loaded
bool BinaryFileViewer::goToLastPage()
{
    uint32_t totalPages = getTotalPages();
    if (totalPages > 0)
    {
        return goToPage(totalPages - 1);
    }
    return false;
}

// Screen interface

// Open the screen and show the first page of the file, or what keeps it from being shown
bool BinaryFileViewer::open()
{
    // Call parent implementation first
    if (!ContentScreen::open())
    {
        return false;
    }

    // The page is laid out again for the file and the panel as they are now
    _freePageBuffer();
    _showCurrentPage();

    return true;
}

// Handle navigation input: up and down turn the page, left goes to the first page and right to the last, SELECT reads the file again
Screen *BinaryFileViewer::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    // A diagonal of the stick counts for the axis it is further out on
    action = (ActionTaken)actionAlongStrongerAxis(action, offsetX, offsetY);

    // Nothing is taken while the viewer is not active, and the menu button
    // leads back
    Screen *result;
    if (!_beginAction(action, result))
    {
        return result;
    }

    // A failed turn leaves the viewer at its offset with the error in place
    // of the page. A button that has no page to turn to from there shows the
    // page the viewer is on again, so that every button brings the page back
    // once the card answers.
    if (action & UP_ANY)
    {
        if (!previousPage() && _currentOffset == 0 && _hasErrorState())
        {
            _showCurrentPage();
        }
        return nullptr;
    }

    if (action & DOWN_ANY)
    {
        if (!nextPage() && !pageHasNext(_currentOffset, _bufferSize, _fileSize) && _hasErrorState())
        {
            _showCurrentPage();
        }
        return nullptr;
    }

    if (action & LEFT_ANY)
    {
        // Go to first page
        if (_currentOffset > 0)
        {
            _showPageAt(0);
        }
        else if (_hasErrorState())
        {
            _showCurrentPage();
        }
        return nullptr;
    }

    if (action & RIGHT_ANY)
    {
        // Go to the last page. A file that never opened has no last page
        // yet, and on the last page there is none to go to: there an error
        // is read again, as LEFT does at the first page, and otherwise
        // nothing is read or drawn.
        const uint32_t pages = getTotalPages();
        if (pages > 0 && _currentOffset != pageFirstIndex(pages - 1, _bufferSize))
        {
            goToLastPage();
        }
        else if (_hasErrorState())
        {
            _showCurrentPage();
        }
        return nullptr;
    }

    // SELECT, or the press of the stick that stands for it, reads the file
    // again, its size with it, where an error is shown or the file had no
    // bytes; otherwise it does nothing
    if ((action & (BUTTON_SELECT | BUTTON_JOYSTICK)) && _canRetry())
    {
        refreshFile();
    }

    return nullptr;
}

#endif // __has_include(<SD.h>) && __has_include(<Adafruit_GFX.h>)
