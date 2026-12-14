/*
 * TextFileViewer.h - ContentScreen for viewing text files from SD card
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef TEXT_FILE_VIEWER_H
#define TEXT_FILE_VIEWER_H

#include <Arduino.h>
#include <SD.h>
#include "ContentScreen.h"
#include "utils.h"

// Screen that shows a text file of the SD card a page at a time and can follow a file that grows
class TextFileViewer : public ContentScreen
{
private:
    String _filename;            // File to display
    bool _autoPaging;            // Auto-paging for log files
    unsigned long _lastCheck;    // When the last auto-paging check ended
    uint32_t _lastFileSize;      // Size of the file when it was last counted to its end
    UIText _problem;             // What kept the file from being counted or a page from being loaded, the last time one of the two failed
    UIText _followProblem;       // Reason auto-paging shows in place of the page; UI_TEXT_COUNT while it shows none

    // Current page content only (memory efficient)
    char *_pageBuffer;            // Current page only: per line, a row of _pageColumns characters and a terminator, and a byte that says where the line goes on
    uint16_t _pageColumns;        // Characters kept of each line: what one row of the display shows
    uint16_t _scrollColumns;      // Columns a scroll counts as showing: those of the primary display, which the hints of every display go by
    uint32_t _pageOffset;         // Position in the file of the first line of the current page
    uint16_t _linesOnCurrentPage; // Number of lines actually loaded on current page
    uint16_t _maxLinesPerPage;    // Maximum lines that can fit on one page

    // File and navigation state
    TextPageIndex _index;       // Lines counted and where pages start, so that a page is found without reading the file from its start
    uint32_t _totalFileLines;   // Total number of lines in file (from last count)
    uint32_t _currentPage;      // Current page number (0-based)
    uint32_t _totalPages;       // Total number of pages
    uint16_t _horizontalOffset; // Horizontal scroll offset
    uint16_t _maxLineLength;    // Length of longest line on current page

    // Display settings
    uint16_t _textColor;       // Text color
    uint16_t _backgroundColor; // Background color
    uint8_t _textSize;         // Text size
    uint16_t _lineHeight;      // Height per line in pixels
    uint16_t _charWidth;       // Width per character in pixels

    // File operations - load only what's needed
    bool _loadCurrentPage(bool samePage = false); // Load only the current page from file; samePage starts at _pageOffset. False, with the reason in _problem, when it cannot be loaded
    void _freeCurrentPage();                      // Free current page memory
    File _openFile();                             // Open the file for reading; one that does not open leaves the reason in _problem
    bool _countFileLines(bool showProgress);      // Count the lines of the file from where the last count ended, or from its start when it is another file; on the progress bar if asked to. False, with the reason in _problem, when it cannot be read
    uint32_t _calculateTotalPages() const;        // Calculate total pages based on lines per page
    uint16_t _textHeight(uint16_t contentHeight) const; // Height of a content area of that height above the status row, which is as high as a line of the text: what a page is counted with, and drawn with where a line fits above that row
    void _calculateLayout();                      // Calculate lines per page and layout
    bool _checkFileUpdate();                      // Whether auto-paging has to count the file again: it has another size, or a reason auto-paging found is shown; shows the reason a file that does not open has, once
    void _showFollowProblem(UIText problem);      // Show a reason auto-paging found in place of the page, unless it is shown already
    void _showProblem(UIText problem);            // Show why the file cannot be shown in place of the page, and log its path at debug

    // Showing what was loaded
    bool _reloadFile(bool follow);                                          // Count the file again, then show the page it was on or, to follow, the last
    void _readAgain();                                                      // Read the card again for the error shown: the page, or the whole file when it has no page
    bool _showCurrentPage(bool fileWasRead = false); // Load the current page and redraw it, or show the error
    bool _showPage(bool loaded, bool fileWasRead = false);                  // Redraw the current page as it was loaded, or show the error when it was not; returns loaded
    bool _turnToPage(uint32_t page);                                        // Make a page the current one and show it; a page that cannot be loaded leaves the viewer on the page it was on
    bool _scrollTo(uint16_t offset);                                        // Show the page from another column; false if the page cannot be loaded, which leaves the view at the column it was at
    void _drawMark(char mark, int16_t x, int16_t y, uint8_t size, uint16_t color) const; // Draw a mark of one character at a place on the display, in a raw RGB565 color
    UIHintSet _getViewerHints() const;                                      // Hints for the file and the page as they are now: back, page or retry, scroll and auto-paging

protected:
    void _drawContent() override; // Draw file content, or a note in its place while there is no page: the card is being read, or the file no longer has the page
    void _drawFooter() override;  // Draw the footer with the hints for the file and the page as they are now

public:
    explicit TextFileViewer(const char *filename);                // Constructor with filename, titled with the name of the file
    explicit TextFileViewer(String filename);                     // Constructor with filename from Arduino String object
    explicit TextFileViewer(const __FlashStringHelper *filename); // Constructor with filename from FlashString (F() macro)
    explicit TextFileViewer(decltype(nullptr));                   // Constructor for nullptr, which the C-string and the flash forms would both take: no file, as a null filename
    ~TextFileViewer() override;                                   // Destructor

    // Screen interface
    bool open() override;                                                             // Initialize and load file
    void close() override;                                                            // Cleanup resources
    void loop() override;                                                             // Handle auto-paging and updates
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override; // Handle navigation input

    // Configuration. Colors are raw RGB565 and converted for each display when it is drawn
    void setAutoPagingEnabled(bool enabled); // Enable/disable auto-paging
    void setAutoPaging(bool enabled);        // Same as setAutoPagingEnabled()
    void setTextColor(uint16_t color);       // Set text color
    void setBackgroundColor(uint16_t color); // Set background color of the content area
    void setTextSize(uint8_t size);          // Set text size; 0 is taken as 1
    uint16_t getTextColor() const;           // Get text color
    uint16_t getBackgroundColor() const;     // Get background color of the content area
    uint8_t getTextSize() const;             // Get text size

    // Navigation
    bool nextPage();              // Go to next page; false when there is none or it cannot be loaded
    bool previousPage();          // Go to previous page; false on the first page or when it cannot be loaded
    bool goToPage(uint32_t page); // Go to specific page (0-based); false when the file has no such page or it cannot be loaded
    bool goToLastPage();          // Go to last page; false when the file has no page or it cannot be loaded
    bool scrollLeft();            // Scroll left horizontally; false at the first column or if the page cannot be loaded
    bool scrollRight();           // Scroll right horizontally; false when no line of the page reaches beyond the view or if the page cannot be loaded
    bool resetHorizontalScroll(); // Reset horizontal scroll to beginning; false if the page cannot be loaded, which leaves the view at the column it was at

    // Status
    uint32_t getCurrentPage() const;  // Get current page number (1-based for display)
    uint32_t getCurrentPageIndex() const; // Get current page index (0-based), the number goToPage() takes
    uint32_t getTotalPages() const;   // Get total number of pages
    uint32_t getTotalLines() const;   // Get the lines of the file at the last count that reached its end; 0 before open() and after close()
    uint32_t getFileSize() const;     // Get the size of the file in bytes at the last count that reached its end; 0 before the first
    const char *getFilename() const;  // Get the path of the file, as it was given; "" where its copy found no memory
    bool isAutoPagingEnabled() const; // Check if auto-paging is enabled
    bool isFileLoaded() const;        // Check if the file was counted and has a line

    // File operations
    bool refreshFile(); // Count the file again from its start and show the page it was on, or the last page of a file that has become shorter; false when the file or the page cannot be read
};

#endif /* TEXT_FILE_VIEWER_H */
