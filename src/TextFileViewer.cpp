/*
 * TextFileViewer.cpp - ContentScreen for viewing text files from SD card
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

// Built only into a sketch that brings both the SD library and the Adafruit
// GFX Library in, as including this screen's header does. The test comes
// before every include: avr-gcc 7.3 skips an #include of a header that an
// earlier __has_include did not find (GCC bug 80753), and arduino-cli would
// then not add the library to the build. CONTRIBUTING.md has the rule.
#if __has_include(<SD.h>) && __has_include(<Adafruit_GFX.h>)

#include "TextFileViewer.h"
#include <SD.h>
#include "M1Shield.h"
#include "SDCard.h"
#include "utils.h"
#include <Adafruit_GFX.h>

// Longest line this viewer will keep. A file with no line end in it -- any
// binary renamed .txt -- is otherwise one line as long as the file. A longer
// line is cut here, and its last columns show dots in place of its text.
constexpr uint16_t MAX_LINE_LENGTH = 512;
constexpr uint8_t LINE_CUT_DOTS = 3;

// Columns from one tab stop to the next, as on the console
constexpr uint8_t TAB_COLUMNS = 4;

// Most memory one page may take. A page is held as rows of one fixed width:
// of each line the characters that one row of the display shows, a terminator
// and a byte of ROW_ flags. What a line has to the left or right of them is
// read again when the view scrolls there. A page therefore costs
// lines x (columns + 2) bytes whatever the file holds: at text size 1, 1100
// on a 320x240 panel, 2430 on a 480x320 one and 2750 on that one upright. The
// cap is half the SRAM of the ATmega2560, and only refuses a geometry that
// none of its panels has.
constexpr uint16_t MAX_PAGE_BYTES = 4096;

// What a row says about the rest of its line
constexpr uint8_t ROW_TEXT_LEFT = 1;  // The line has text to the left of the row
constexpr uint8_t ROW_TEXT_RIGHT = 2; // The line has text behind the last character the row holds

constexpr uint8_t TEXT_MARGIN = 5;       // Pixels between the left edge of the content area and the text
constexpr uint8_t COUNT_BLOCK_SIZE = 64; // Bytes the file is read in while its lines are counted

constexpr uint8_t SCROLL_COLUMNS = 5;      // Columns scrollLeft() and scrollRight() move the view by
constexpr uint16_t FOLLOW_CHECK_MS = 1000; // Milliseconds from the end of one check of a followed file to the next

// Reading more of the file than this, to count it or on the way to a page,
// shows on the progress bar; less is read before the bar could be looked at
constexpr uint16_t PROGRESS_BYTES = 16384;

// Read one line, up to and including its line end: a line feed, a carriage
// return, which is how the text files of a TRS-80 end their lines, or the two
// as CR LF. Of its columns, those from column `first` on go to `row`: at most
// `columns` of them, and then a terminator. A tab fills the columns up to the
// next tab stop with spaces, and another control byte, DEL among them, takes
// a column as a dot; bytes of 0 are left out. A null `row` reads past the
// line and keeps nothing. `length` receives the columns of the whole line,
// MAX_LINE_LENGTH at most. Returns false when the card fails a read.
static bool readLine(File &file, uint16_t first, char *row, uint16_t columns, uint16_t &length)
{
    uint16_t kept = 0; // Characters in row so far
    bool cut = false;

    length = 0;

    // A read that fails returns -1 and does not move on, so available() stays
    // positive: only the result of read() can end this loop then.
    while (file.available())
    {
        int c = file.read();
        if (c < 0)
        {
            return false;
        }
        if (c == '\n')
        {
            break;
        }
        if (c == '\r')
        {
            // A line feed right behind it belongs to the same line end. The
            // line end is recognised before the length is: a line of
            // MAX_LINE_LENGTH columns that ends in CR LF is whole.
            if (file.peek() == '\n')
            {
                file.read();
            }
            break;
        }
        if (c == '\0')
        {
            continue; // Would end the row where it is drawn
        }

        const uint16_t width = (c == '\t') ? (uint16_t)(TAB_COLUMNS - length % TAB_COLUMNS) : 1u;
        const char shown = (c == '\t') ? ' ' : (c < 0x20 || c == 0x7F) ? '.' : (char)c;
        for (uint16_t column = 0; column < width; column++)
        {
            if (length >= MAX_LINE_LENGTH)
            {
                cut = true; // Read on to the line end
                break;
            }
            if (row != nullptr && length >= first && kept < columns)
            {
                row[kept++] = shown;
            }
            length++;
        }
    }

    if (cut)
    {
        // Only columns that are in the row; without a row, kept is 0
        for (uint16_t column = MAX_LINE_LENGTH - LINE_CUT_DOTS; column < MAX_LINE_LENGTH; column++)
        {
            if (column >= first && (uint16_t)(column - first) < kept)
            {
                row[column - first] = '.';
            }
        }
    }

    if (row != nullptr)
    {
        row[kept] = '\0';
    }

    return true;
}

// The title of a viewer whose path names no file
static const char DEFAULT_TITLE[] PROGMEM = "Text File Viewer";

// Constructor with filename, titled with the name of the file
TextFileViewer::TextFileViewer(const char *filename) : ContentScreen(),
                                                       _filename(filename),
                                                       _autoPaging(false),
                                                       _lastCheck(0),
                                                       _lastFileSize(0),
                                                       _problem(UI_TEXT_NO_FILE),
                                                       _followProblem(UI_TEXT_COUNT),
                                                       _pageBuffer(nullptr),               // Current page data only
                                                       _pageColumns(1),
                                                       _scrollColumns(1),
                                                       _pageOffset(0),
                                                       _linesOnCurrentPage(0),
                                                       _maxLinesPerPage(0),
                                                       _totalFileLines(0),                 // File state; the page index is reset in the body
                                                       _currentPage(0),
                                                       _totalPages(0),
                                                       _horizontalOffset(0),
                                                       _maxLineLength(0),
                                                       _textColor(UI_COLOR_TEXT_FG),       // Default display settings
                                                       _backgroundColor(UI_COLOR_TEXT_BG),
                                                       _textSize(1),
                                                       _lineHeight(UI_CHAR_HEIGHT),
                                                       _charWidth(UI_CHAR_WIDTH)
{
    textPageIndexReset(_index, 0);
    _setTitleFromPath(_filename.c_str(), (const __FlashStringHelper *)DEFAULT_TITLE);
}

// Constructor with filename from Arduino String object
TextFileViewer::TextFileViewer(String filename) : TextFileViewer(filename.c_str())
{
}

// Constructor with filename from FlashString
TextFileViewer::TextFileViewer(const __FlashStringHelper *filename) : TextFileViewer((const char *)nullptr)
{
    _filename = filename; // Copied from flash into the String that keeps it
    _setTitleFromPath(_filename.c_str(), (const __FlashStringHelper *)DEFAULT_TITLE);
}

// Constructor for a filename of nullptr, which the forms that take a C string
// and a FlashString would both take: no file, as a null filename
TextFileViewer::TextFileViewer(decltype(nullptr)) : TextFileViewer((const char *)nullptr)
{
}

// Destructor
TextFileViewer::~TextFileViewer()
{
    _freeCurrentPage();
}

// Configuration methods

// Enable or disable auto-paging; the status line follows
void TextFileViewer::setAutoPagingEnabled(bool enabled)
{
    bool changed = (enabled != _autoPaging);

    _autoPaging = enabled;
    if (_autoPaging)
    {
        _lastCheck = millis();
    }

    if (changed)
    {
        _refreshContent(); // The status line names the mode
    }
}

// Enable or disable auto-paging, as setAutoPagingEnabled() does
void TextFileViewer::setAutoPaging(bool enabled)
{
    setAutoPagingEnabled(enabled);
}

// Set text color; the page is drawn again when it is another one
void TextFileViewer::setTextColor(uint16_t color)
{
    if (color != _textColor)
    {
        _textColor = color;
        _refreshContent();
    }
}

// Set background color of the content area; the page is drawn again when it is another one
void TextFileViewer::setBackgroundColor(uint16_t color)
{
    if (color != _backgroundColor)
    {
        _backgroundColor = color;
        _refreshContent();
    }
}

// Set text size and lay the file out again for it; 0 is taken as 1
void TextFileViewer::setTextSize(uint8_t size)
{
    // A size of 0 is taken as 1, as ConsoleScreen takes it: it would divide
    // by zero in _calculateLayout()
    if (size == 0)
    {
        size = 1;
    }

    _textSize = size;
    _lineHeight = uiCharHeight(size); // Adjust line height based on text size
    _charWidth = uiCharWidth(size);   // Adjust character width based on text size
    _calculateLayout();               // Recalculate layout with new text size

    // The page count depends on _maxLinesPerPage, which just changed: the
    // pages are counted again, and the current page stays among them
    _totalPages = _calculateTotalPages();
    _currentPage = pageClamp(_currentPage, _totalPages);

    _showCurrentPage(); // Reload current page with new layout
}

// Get text color
uint16_t TextFileViewer::getTextColor() const
{
    return _textColor;
}

// Get background color of the content area
uint16_t TextFileViewer::getBackgroundColor() const
{
    return _backgroundColor;
}

// Get text size
uint8_t TextFileViewer::getTextSize() const
{
    return _textSize;
}

// Navigation methods

// Go to next page; false when there is none or it cannot be loaded
bool TextFileViewer::nextPage()
{
    // _totalPages is unsigned and "_totalPages - 1" wraps when it is zero, so
    // the last page is told by a sum, which also holds for a file with no
    // page: an empty file has no next page
    if (_currentPage + 1 >= _totalPages)
        return false;

    return _turnToPage(_currentPage + 1);
}

// Go to previous page; false on the first page or when it cannot be loaded
bool TextFileViewer::previousPage()
{
    if (_currentPage == 0)
        return false;

    return _turnToPage(_currentPage - 1);
}

// Go to specific page (0-based); false when the file has no such page or it cannot be loaded
bool TextFileViewer::goToPage(uint32_t page)
{
    if (page >= _totalPages)
        return false;

    return _turnToPage(page);
}

// Go to last page; false when the file has no page or it cannot be loaded
bool TextFileViewer::goToLastPage()
{
    if (_totalPages == 0)
        return false;

    return _turnToPage(_totalPages - 1);
}

// Scroll left by SCROLL_COLUMNS, unless the view is at the first column;
// false when it is or the page cannot be loaded
bool TextFileViewer::scrollLeft()
{
    if (_horizontalOffset > 0)
    {
        return _scrollTo(_horizontalOffset - SCROLL_COLUMNS);
    }
    return false;
}

// Scroll right by SCROLL_COLUMNS, while the longest line of the page has
// columns beyond the view; false when it has none or the page cannot be
// loaded
bool TextFileViewer::scrollRight()
{
    // While the longest line of the page has columns to the right of the view
    if (_horizontalOffset < saturatingSubtract(_maxLineLength, _scrollColumns))
    {
        return _scrollTo(_horizontalOffset + SCROLL_COLUMNS);
    }
    return false;
}

// Reset horizontal scroll to the first column
bool TextFileViewer::resetHorizontalScroll()
{
    return _horizontalOffset == 0 || _scrollTo(0);
}

// Draw a mark of one character at a place on the display, in a raw RGB565
// color
void TextFileViewer::_drawMark(char mark, int16_t x, int16_t y, uint8_t size, uint16_t color) const
{
    Adafruit_GFX &gfx = M1Shield.getGFX();
    gfx.setTextColor(M1Shield.convertColor(color));
    gfx.setTextSize(size);
    gfx.setCursor(x, y);
    gfx.write(mark);
}

// Show the page from another column
//
// The page holds only the columns that were showing, so it is read again. A
// page that cannot be loaded leaves the view at the column it was at, with
// the error in its place: the next scroll then starts from there. The view
// is back at that column before the error is drawn, so that the footer has
// the hints of the column the view is at.
bool TextFileViewer::_scrollTo(uint16_t offset)
{
    const uint16_t previousOffset = _horizontalOffset;

    _horizontalOffset = offset;
    const bool loaded = _loadCurrentPage(true);
    if (!loaded)
    {
        _horizontalOffset = previousOffset;
    }
    _showPage(loaded);
    return loaded;
}

// Status methods

// Get current page number (1-based for display)
uint32_t TextFileViewer::getCurrentPage() const
{
    return _currentPage + 1; // Return 1-based page number for display
}

// Get current page index (0-based)
uint32_t TextFileViewer::getCurrentPageIndex() const
{
    return _currentPage;
}

// Get total number of pages
uint32_t TextFileViewer::getTotalPages() const
{
    return _totalPages;
}

// Get the lines of the file at the last count that reached its end
uint32_t TextFileViewer::getTotalLines() const
{
    return _totalFileLines;
}

// Get the size of the file at the last count that reached its end
uint32_t TextFileViewer::getFileSize() const
{
    return _lastFileSize;
}

// Get the path of the file; a copy that found no memory has no text
const char *TextFileViewer::getFilename() const
{
    const char *path = _filename.c_str();
    return (path != nullptr) ? path : "";
}

// Check if auto-paging is enabled
bool TextFileViewer::isAutoPagingEnabled() const
{
    return _autoPaging;
}

// Check if file data is available: the file is counted and has lines
bool TextFileViewer::isFileLoaded() const
{
    return _totalFileLines > 0 && _totalPages > 0;
}

// File operations

// Count the file again from its start and show the current page again
bool TextFileViewer::refreshFile()
{
    return _reloadFile(false);
}

// ContentScreen overrides

// Open the screen, count the lines of the file and show its first page, or what keeps it from being shown
bool TextFileViewer::open()
{
    // A viewer opened again starts at the first page and the first column,
    // also in the frame that ContentScreen::open() draws before the file is
    // loaded, and where the file cannot be counted
    _currentPage = 0;
    _horizontalOffset = 0;

    if (!ContentScreen::open())
        return false;

    _calculateLayout();

    // A file that cannot be read does not fail the open: the viewer is open
    // and says so. Whatever was known of the file but the page is from
    // before it was closed.
    _followProblem = UI_TEXT_COUNT;
    textPageIndexReset(_index, _maxLinesPerPage);
    if (!_countFileLines(true))
    {
        _showProblem(_problem);
        return true;
    }

    _totalPages = _calculateTotalPages();

    if (!_loadCurrentPage())
    {
        _showProblem(_problem);
        return true;
    }

    // A file without lines has no page: that is said in place of one
    if (_totalFileLines == 0)
    {
        _showProblem(UI_TEXT_FILE_EMPTY);
        return true;
    }

    _clearErrorState();

    // ContentScreen::open() draws the screen before the file is counted and
    // loaded, and that frame says that the card is being read. Of it only
    // the content and the footer change now that there is a page, as in
    // BinaryFileViewer::_showCurrentPage()
    _refreshContent();
    _syncFooterHints(_getViewerHints());

    return true;
}

// Free the page, forget the count of the file and the page it was on, and close the screen
void TextFileViewer::close()
{
    _freeCurrentPage();
    _totalFileLines = 0;
    _totalPages = 0;
    _currentPage = 0;

    ContentScreen::close();
}

// Handle notifications and, with auto-paging, look once a second whether the file has changed
//
// The checks are made while a mount is remembered. Without one, mounting the
// card is what a check would do, which takes the SD library two seconds when
// the slot is empty: the reason is shown instead, and UP and DOWN, which read
// the card, bring the page back. The next check is due a second after one has
// ended, so that a slow one does not make the next one due at once.
void TextFileViewer::loop()
{
    ContentScreen::loop();

    if (_autoPaging && SDCard.isMounted() && millis() - _lastCheck >= FOLLOW_CHECK_MS)
    {
        if (_checkFileUpdate())
        {
            // File was updated, go to last page
            _reloadFile(true);
        }
        _lastCheck = millis();
    }
}

// Draw the page and its status line, or a note in place of a page
void TextFileViewer::_drawContent()
{
    // Without a page there is a note in its place, where an error would
    // stand. The lines are counted after the first frame, which says that
    // the card is being read; a file that has no lines once they are counted
    // is an error state and is not drawn here. A page without a line is one
    // the file no longer has.
    if (!isFileLoaded() || _linesOnCurrentPage == 0)
    {
        _drawContentMessage(uiText(isFileLoaded() ? UI_TEXT_PAGE_EMPTY : UI_TEXT_LOADING));
        return;
    }

    // The background also wipes what the area showed before, so a redraw
    // does not need the screen cleared first.
    _fillContentArea(_backgroundColor);

    // The text, and the status line and the marks, in colors that show on
    // the background of this display
    const uint16_t textColor = _visibleTextColor(_textColor, _backgroundColor);
    const uint16_t statusColor = _visibleTextColor(UI_COLOR_STATUS_FG, _backgroundColor);

    // Last row belongs to the status line, as high as a line of the text.
    // Where a line does not fit above such a row, the status line, which is
    // drawn at size 1, takes a row of its own height under the line; where
    // not even that fits, the line has the whole area and there is no status.
    const uint16_t contentHeight = _getContentHeight();
    uint16_t textHeight = _textHeight(contentHeight);
    bool hasStatus = true;
    if (textHeight < _lineHeight)
    {
        if (contentHeight >= _lineHeight + UI_CHAR_HEIGHT)
        {
            textHeight = contentHeight - UI_CHAR_HEIGHT;
        }
        else
        {
            textHeight = contentHeight;
            hasStatus = false;
        }
    }

    // Columns of this display that show whole: a line longer than they are
    // goes on to the right of the view
    const bool isSmall = isSmallDisplay();
    const uint16_t contentWidth = _getContentWidth();
    const uint16_t wholeColumns = textWholeColumns(contentWidth, TEXT_MARGIN, _textSize);
    bool more = false; // Whether a line of the page goes on to the right of this display

    // Draw lines for current page
    uint16_t yPos = 0;
    for (uint16_t i = 0; i < _linesOnCurrentPage; i++)
    {
        if (yPos + _lineHeight <= textHeight)
        {
            // Each row already starts at the horizontal scroll offset
            const char *row = _pageBuffer + (size_t)i * (_pageColumns + 2u);
            const uint8_t flags = (uint8_t)row[_pageColumns + 1u];
            drawText(TEXT_MARGIN, yPos, row, textColor, _textSize);

            // Text to the left of the view: a mark in the margin, which has
            // room for it on every display. The first column of the glyph is
            // empty, so it starts a pixel before the area and ends a pixel
            // before the text.
            if (flags & ROW_TEXT_LEFT)
            {
                _drawMark('<', (int16_t)(_getContentLeft() - 1), _getContentTop() + yPos, 1, statusColor);
            }

            // Text to the right of it: a mark over the last whole column, which
            // the next scroll brings into view. A small display has no column
            // to give and says so once, in its status line.
            if ((flags & ROW_TEXT_RIGHT) || strlen(row) > wholeColumns)
            {
                more = true;
                if (!isSmall && wholeColumns > 0)
                {
                    const uint16_t x = TEXT_MARGIN + (uint16_t)(wholeColumns - 1u) * _charWidth;
                    M1Shield.getGFX().fillRect(_getContentLeft() + x, _getContentTop() + yPos, _charWidth, _lineHeight,
                                               M1Shield.convertColor(_backgroundColor));
                    _drawMark('>', _getContentLeft() + x, _getContentTop() + yPos, _textSize, statusColor);
                }
            }

            yPos += _lineHeight;
        }
    }

    // Status line, in the row reserved for it at the bottom of the content:
    // as much of it as this display has columns for, built on the stack
    if (hasStatus)
    {
        char status[VIEWER_STATUS_SIZE];
        formatTextViewerStatus(status, viewerStatusSize(contentWidth, TEXT_MARGIN, sizeof(status)), getCurrentPage(), getTotalPages(),
                               _horizontalOffset, _autoPaging, more, isSmall);
        drawText(TEXT_MARGIN, textHeight, status, statusColor, 1);
    }
}

// The hints for the file and the page as they are now
//
// Up and down have a page to turn to in a file of several pages and, with an
// error shown in place of a page, that page to read again, or the file to
// count again when it has no page, which they are named for then. Left and
// right scroll where a line of the page is longer than the view, or the view
// has been scrolled. The view is the one scrollRight() counts with, whichever
// display is being drawn: the hints say what the buttons do, and are the same
// on every display. While the file is counted as the screen opens no button
// is read, so the frame that says so names none, as the browser's does.
UIHintSet TextFileViewer::_getViewerHints() const
{
    if (!isFileLoaded() && !_hasErrorState())
    {
        return 0;
    }

    return textViewerHints(hasBackScreen(), _totalPages > 1 || _hasErrorState(),
                           _horizontalOffset > 0 || _maxLineLength > _scrollColumns,
                           !isFileLoaded() && _hasErrorState());
}

// Draw the footer with the hints for the file and the page as they are now
void TextFileViewer::_drawFooter()
{
    _drawFooterHints(_getViewerHints());
}

// Handle navigation input: up and down turn the page, left and right scroll, SELECT switches auto-paging
Screen *TextFileViewer::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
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

    // Handle navigation actions. A failed turn leaves the viewer on its
    // page with the error in place of the text. UP on the first page and
    // DOWN on the last have no page to turn to: there they show the page the
    // viewer is on again or, for a file that has no page because it could
    // not be counted or had no lines, count the file again. Either button
    // brings the text back once the card answers. SELECT stays the switch of
    // auto-paging.
    if (action & UP_ANY)
    {
        if (!previousPage() && _currentPage == 0 && _hasErrorState())
        {
            _readAgain();
        }
    }
    else if (action & DOWN_ANY)
    {
        if (!nextPage() && _currentPage + 1 >= _totalPages && _hasErrorState())
        {
            _readAgain();
        }
    }
    else if (action & LEFT_ANY)
    {
        scrollLeft();
    }
    else if (action & RIGHT_ANY)
    {
        scrollRight();
    }
    else if (action & (BUTTON_SELECT | BUTTON_JOYSTICK))
    {
        // Toggle auto-paging; the press of the stick stands for SELECT.
        // Switched on here, it goes to the end of the file, where the file
        // grows, with what the file gained since it was counted. A file
        // that never loaded is left to UP and DOWN, which read it again.
        setAutoPagingEnabled(!_autoPaging);
        if (_autoPaging && isFileLoaded())
        {
            _reloadFile(true);
        }
        notifyF(uiText(_autoPaging ? UI_TEXT_AUTO_ON : UI_TEXT_AUTO_OFF));
    }

    // Stay on this screen
    return nullptr;
}

// Private helper methods

// Load the current page from the file; samePage starts at _pageOffset. False, with the reason in _problem, when it cannot be loaded
bool TextFileViewer::_loadCurrentPage(bool samePage)
{
    // Where the page starts is known for as long as the page itself is held
    bool startKnown = samePage && _pageBuffer != nullptr;

    // Free existing page data
    _freeCurrentPage();

    // Nothing to read: the file is empty, or it shrank and no longer has this page
    uint16_t linesToRead = pageItemCount(_currentPage, _maxLinesPerPage, _totalFileLines);
    if (linesToRead == 0)
    {
        return true; // Empty page is valid
    }

    uint32_t pageBytes = (uint32_t)linesToRead * ((uint32_t)_pageColumns + 2u);
    if (pageBytes > MAX_PAGE_BYTES)
    {
        _problem = UI_TEXT_NO_MEMORY;
        return false;
    }

    File file = _openFile();
    if (!file)
    {
        return false;
    }

    // Allocate memory for current page only, where the heap keeps its
    // headroom beside it
    _pageBuffer = heapHasRoom((size_t)pageBytes) ? (char *)malloc((size_t)pageBytes) : nullptr;
    if (_pageBuffer == nullptr)
    {
        file.close();
        _problem = UI_TEXT_NO_MEMORY;
        return false;
    }

    bool readOk = true;
    uint16_t lineLength = 0;

    // Skip to start line: from the nearest page whose start is known, which
    // is the start of the file when the index holds nothing nearer. The page
    // starts that are passed on the way are noted.
    if (!startKnown || !file.seek(_pageOffset))
    {
        uint32_t offset = 0;
        uint32_t line = pageFirstIndex(textPageIndexFind(_index, _currentPage, offset), _maxLinesPerPage);
        if (!file.seek(offset))
        {
            offset = 0; // The file is shorter than it was when its pages were noted
            line = 0;
            readOk = file.seek(0);
        }

        const uint32_t firstLine = line;
        const uint32_t startLine = pageFirstIndex(_currentPage, _maxLinesPerPage);
        bool barShown = false;
        uint8_t lastShown = 0;
        while (readOk && line < startLine && file.available())
        {
            readOk = readLine(file, 0, nullptr, 0, lineLength);
            line++;

            // A line that is followed by another one ended in a line feed
            if (readOk && file.available() && line % _maxLinesPerPage == 0)
            {
                textPageIndexNote(_index, line / _maxLinesPerPage, file.position());
            }

            if ((uint32_t)(file.position() - offset) > PROGRESS_BYTES)
            {
                const uint8_t percent = percentOf(line - firstLine, startLine - firstLine);
                if (!barShown || percent != lastShown)
                {
                    barShown = true;
                    lastShown = percent;
                    setProgressValue(percent);
                }
            }
        }
        if (barShown)
        {
            setProgressValue(0); // The page is found
        }
        _pageOffset = file.position();
    }

    // Read lines for current page
    while (readOk && _linesOnCurrentPage < linesToRead && file.available())
    {
        char *row = _pageBuffer + (size_t)_linesOnCurrentPage * (_pageColumns + 2u);
        readOk = readLine(file, _horizontalOffset, row, _pageColumns, lineLength);
        if (readOk)
        {
            row[_pageColumns + 1u] = (char)(((_horizontalOffset > 0 && lineLength > 0) ? ROW_TEXT_LEFT : 0) |
                                            ((lineLength > (uint32_t)_horizontalOffset + _pageColumns) ? ROW_TEXT_RIGHT : 0));

            // Track maximum line length for horizontal scrolling
            if (lineLength > _maxLineLength)
            {
                _maxLineLength = lineLength;
            }

            _linesOnCurrentPage++;
        }
    }

    file.close();

    if (!readOk)
    {
        _freeCurrentPage(); // A page that was only partly read is not shown
        _problem = UI_TEXT_NO_READ;
        return false;
    }

    return true;
}

// Free current page memory
void TextFileViewer::_freeCurrentPage()
{
    if (_pageBuffer)
    {
        free(_pageBuffer);
        _pageBuffer = nullptr;
    }
    _linesOnCurrentPage = 0;
    _maxLineLength = 0;
}

// Open the file for reading; the card is mounted on first use. A file that
// does not open, without a card or of no such file, leaves the reason in
// _problem. With nothing mounted the card is asked what it is in place of a
// mount, as a FileBrowser does: that mounts a good card, also one put in
// after a card that could not be mounted, costs an empty slot its time-out
// once and names a card that does not work or holds no FAT volume.
File TextFileViewer::_openFile()
{
    const bool isNamed = _filename.length() > 0;
    UIText problem = UI_TEXT_COUNT;
    if (isNamed && !SDCard.isMounted())
    {
        problem = cardStatusText(SDCard.getStatus());
    }

    // Behind a card that stands in the way no path is given: that opens
    // nothing and leaves the card alone, and the one File is returned
    File file = SDCard.open((problem == UI_TEXT_COUNT) ? _filename.c_str() : nullptr, FILE_READ);
    if (!file)
    {
        _problem = (problem != UI_TEXT_COUNT) ? problem : fileOpenText(isNamed, SDCard.isMounted());
    }
    return file;
}

// Count the lines of the file and note where its pages start; false, with the reason in _problem, when it cannot be read
bool TextFileViewer::_countFileLines(bool showProgress)
{
    File file = _openFile();
    if (!file)
    {
        return false;
    }

    // Count lines without loading content, and note where pages start. A
    // file that is as long as it was when it was counted, or longer, is
    // counted on from its last line start: what a log has gained is read, and
    // not the log. Any other file is read whole, which is seconds on a large
    // one and shows on the progress bar then.
    const uint32_t totalBytes = file.size();
    if (!textPageIndexContinues(_index, totalBytes))
    {
        textPageIndexReset(_index, _maxLinesPerPage);
    }

    uint32_t position = _index.lineStart;
    bool readOk = file.seek(position);
    uint8_t block[COUNT_BLOCK_SIZE];
    uint8_t lastShown = 0;

    showProgress = showProgress && (uint32_t)(totalBytes - position) > PROGRESS_BYTES;
    if (showProgress)
    {
        setProgressValue(0);
    }

    while (readOk && position < totalBytes)
    {
        const uint32_t left = totalBytes - position;
        const int count = file.read(block, (uint16_t)((left < COUNT_BLOCK_SIZE) ? left : COUNT_BLOCK_SIZE));
        if (count <= 0)
        {
            readOk = false; // The card failed, or the file ends before its size
            break;
        }

        textPageIndexCount(_index, position, block, (uint16_t)count);
        position += (uint16_t)count;

        if (showProgress)
        {
            uint8_t percent = percentOf(position, totalBytes);
            if (percent != lastShown)
            {
                lastShown = percent;
                setProgressValue(percent);
            }
        }
    }

    // The bar has reached the end of the file, or nothing is in progress any
    // more; it does not stay full
    if (showProgress)
    {
        setProgressValue(0);
    }

    file.close();
    if (!readOk)
    {
        _problem = UI_TEXT_NO_READ;
        return false;
    }

    // Only a count that reached the end replaces the last one. Auto-paging
    // compares the size with the one counted, so a count that failed is made
    // again at its next check.
    _totalFileLines = textPageIndexLines(_index);
    _lastFileSize = totalBytes;
    return true;
}

// Calculate total pages from the lines of the file and the lines of a page
uint32_t TextFileViewer::_calculateTotalPages() const
{
    return pageCount(_totalFileLines, _maxLinesPerPage);
}

// Height of a content area of contentHeight above its last row, which belongs
// to the status line and is as high as a line of the text; 0 where the area
// is no higher than one line. A page is counted with it, and drawn with it
// wherever a line fits above that row.
uint16_t TextFileViewer::_textHeight(uint16_t contentHeight) const
{
    return saturatingSubtract(contentHeight, _lineHeight);
}

// Calculate the lines of a page and the columns of a row
void TextFileViewer::_calculateLayout()
{
    // The status line is drawn as the last row of the content area, which
    // leaves a page one row fewer than the area has
    _maxLinesPerPage = _textHeight(_getContentHeight()) / _lineHeight;

    // Ensure at least one line per page
    if (_maxLinesPerPage == 0)
    {
        _maxLinesPerPage = 1;
    }

    // Pages of another length start elsewhere
    textPageIndexSetLayout(_index, _maxLinesPerPage);

    // Columns a scroll counts as showing: those of the primary target, which
    // is the one asked outside a render pass, that show whole. A character in
    // the column the target shows in part is one more scroll away.
    _scrollColumns = textWholeColumns(_getContentWidth(), TEXT_MARGIN, _textSize);

    // Columns of a row, counted as scrollRight() counts them, on the widest
    // enabled target: each draws the same rows and clips what it cannot show.
    // Nothing is drawn in this pass, so there is nothing to push.
    _pageColumns = 1;
    M1Shield.renderAll([this]
                       {
                           uint16_t columns = _getContentWidth() / _charWidth;
                           if (columns > _pageColumns)
                           {
                               _pageColumns = columns;
                           }
                       });
}

// Whether auto-paging has to count the file again: its size is another than
// when it was last counted to its end, or a reason auto-paging found is shown
// in place of the page.
//
// It is called while a mount is remembered, and opens the file as it is.
// SDCard.open() reads a byte to prove the card, and mounts it again for a file
// that is missing or empty, which a check would then do every second. A file
// that has bytes is proved here by reading one: a file in the top folder of a
// FAT16 card is found, with its size, in the block of that folder the SD
// library holds, also once the card is gone, while its first byte lies in
// another block and has to come from the card. An empty file proves nothing.
// A file that does not open, or has no byte to read, is opened once through
// SDCard, which tells a card that is gone from a file that is not there, and
// that reason is shown; while it is shown, the file is only opened as it is.
bool TextFileViewer::_checkFileUpdate()
{
    if (_filename.length() == 0)
    {
        return false;
    }

    File file = SD.open(_filename.c_str());
    if (!file || (file.size() != 0 && file.peek() < 0))
    {
        file.close(); // What the SD library allocated is freed, for a File that did not open and for one that did
        // While a reason this found is shown, the file is opened only as it
        // is. A page that could not be read or held says nothing of a card
        // or a file that is gone since, which is asked for.
        if (_followProblem != UI_TEXT_COUNT && _followProblem != UI_TEXT_NO_READ && _followProblem != UI_TEXT_NO_MEMORY && _hasErrorState())
        {
            return false;
        }

        file = SDCard.open(_filename.c_str(), FILE_READ);
        if (!file)
        {
            file.close();
            _showFollowProblem(fileOpenText(true, SDCard.isMounted()));
            return false;
        }
    }

    const unsigned long currentSize = file.size();
    file.close();

    return currentSize != _lastFileSize || _followProblem != UI_TEXT_COUNT;
}

// Show a reason auto-paging found in place of the page. The checks are made
// once a second, and one that finds the reason that is shown already draws
// and logs nothing.
void TextFileViewer::_showFollowProblem(UIText problem)
{
    if (problem == _followProblem && _hasErrorState())
    {
        return;
    }

    _followProblem = problem;
    _showProblem(problem);
}

// Show why the file cannot be shown in place of the page. The warning of the
// error state has the reason, and the title only the name of the file: this
// line has its path. Without memory it is logged only while the stack has
// room for it.
void TextFileViewer::_showProblem(UIText problem)
{
    if (ILogger::isSet(getLogger()) && (problem != UI_TEXT_NO_MEMORY || hasAllocFailureLogStack()))
    {
        const char *path = _filename.c_str(); // Null for a viewer given no path, or whose copy of it failed
        getLogger()->debugF(F("TextFileViewer[%s]: _showProblem(): '%s' is not shown"), _logName(), (path != nullptr) ? path : "");
    }
    _setErrorState(uiText(problem));
}

// Count the file again, then show the page it was on or, to follow, the last
bool TextFileViewer::_reloadFile(bool follow)
{
    // Count lines first, then reload current page. A reload that follows
    // the file is the one auto-paging makes, as often as once a second while
    // the file grows: that one leaves the progress bar alone and counts what
    // the file has gained. A refresh that was asked for reads the file again.
    if (!follow)
    {
        textPageIndexReset(_index, _maxLinesPerPage);
    }
    if (!_countFileLines(!follow))
    {
        if (follow)
        {
            _showFollowProblem(_problem);
        }
        else
        {
            _followProblem = UI_TEXT_COUNT;
            _showProblem(_problem);
        }
        return false;
    }

    _totalPages = _calculateTotalPages();

    // Ensure current page is still valid. One past the end is the last page.
    _currentPage = pageClamp(follow ? _totalPages : _currentPage, _totalPages);
    if (follow)
    {
        _horizontalOffset = 0; // Reset horizontal scroll
    }

    // A page that cannot be loaded while the file is followed is said once,
    // as a count that fails is: the checks after it load it again, without a
    // line or a redraw, until it loads
    const bool loaded = _loadCurrentPage();
    if (!loaded && follow)
    {
        _showFollowProblem(_problem);
        return false;
    }
    return _showPage(loaded, true);
}

// Read the card again for the error shown in place of the page: the page,
// or the whole file when it has no page to read
void TextFileViewer::_readAgain()
{
    if (isFileLoaded())
    {
        _showCurrentPage();
    }
    else
    {
        _reloadFile(false);
    }
}

// Load the current page and redraw it, or show the error
bool TextFileViewer::_showCurrentPage(bool fileWasRead)
{
    return _showPage(_loadCurrentPage(), fileWasRead);
}

// Redraw the current page as it was loaded, or show the error when it was not
//
// The page and the column are the ones the viewer is at when this is called:
// the footer is drawn with the hints for them, also with the error. A file
// that was read and has no lines has no page, which is said in place of one.
bool TextFileViewer::_showPage(bool loaded, bool fileWasRead)
{
    _followProblem = UI_TEXT_COUNT; // What is shown now is no reason auto-paging found

    if (!loaded)
    {
        _showProblem(_problem);
        return false;
    }

    if (fileWasRead && _totalFileLines == 0)
    {
        _showProblem(UI_TEXT_FILE_EMPTY);
    }
    else if (_hasErrorState())
    {
        // The error stays until the card has answered again. A page without
        // lines loads without asking it.
        if (fileWasRead || _pageBuffer != nullptr)
        {
            ILogger::logInfoF(getLogger(), F("TextFileViewer[%s]: _showPage(): '%s' is shown again"), _logName(), _filename.c_str());
            _clearErrorState(); // Redraws the whole screen
        }
    }
    else
    {
        _refreshContent(); // The header does not change with the page
    }

    // The footer follows when the page no longer takes the hints it shows
    _syncFooterHints(_getViewerHints());

    return true;
}

// Make a page the current one and show it from its first column
//
// A page that cannot be loaded leaves the viewer on the page it was on, with
// the error in its place. The next turn then starts from there, where one
// that had kept the new page would pass over it. The viewer is back on that
// page and at its column before the error is drawn, so that the footer has
// the hints of where the viewer is.
bool TextFileViewer::_turnToPage(uint32_t page)
{
    const uint32_t previousPage = _currentPage;
    const uint16_t previousOffset = _horizontalOffset;

    _currentPage = page;
    _horizontalOffset = 0; // Reset horizontal scroll
    const bool loaded = _loadCurrentPage();
    if (!loaded)
    {
        _currentPage = previousPage;
        _horizontalOffset = previousOffset;
    }
    return _showPage(loaded);
}

#endif // __has_include(<SD.h>) && __has_include(<Adafruit_GFX.h>)
