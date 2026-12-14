/*
 * BinaryFileViewer.h - ContentScreen for viewing binary files in hex dump format
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef BINARY_FILE_VIEWER_H
#define BINARY_FILE_VIEWER_H

#include <Arduino.h>
#include <SD.h> // Brings the SD library into the build of a sketch that includes this header, which BinaryFileViewer.cpp needs
#include "ContentScreen.h"
#include "utils.h"

// Screen that shows a file of the SD card as a hex dump, a page at a time
class BinaryFileViewer : public ContentScreen
{
private:
    String _filename;        // File to display
    uint32_t _currentOffset; // Current file offset
    uint32_t _fileSize;      // Total file size
    bool _fileOpen;          // Whether the file could be opened the last time a page was read

    // Display buffer for current page
    uint8_t *_pageBuffer;    // Buffer for current page data
    uint16_t _bufferSize;    // Size of page buffer: the bytes of one page
    HexViewLayout _layout;   // Rows and columns of a page on the primary target, set with the buffer
    uint16_t _bytesInBuffer; // Actual bytes loaded in buffer
    uint8_t _textSize;       // Text size of the rows of the dump

    // File operations
    UIText _loadCurrentPage();         // Load the current page into the buffer: UI_TEXT_COUNT, or what stands in the way, a card that nothing mounted among it
    bool _showCurrentPage();           // Load the current page and redraw it, or show the error
    bool _showPageAt(uint32_t offset); // Make the page at an offset the current one and show it; a page that cannot be loaded leaves the viewer at the offset it was at
    void _freeCurrentPage();           // Free page buffer memory
    bool _canReadAgain() const;        // Whether SELECT reads the file again: with an error shown, or for a file that was read and has no bytes
    UIHintSet _getViewerHints() const; // Hints for the file and the offset as they are now: back, page and ends where there is more than the page shown, and retry where SELECT reads the file again

    // Display methods
    void _displayBinaryContent(); // Display the hex dump and, where the layout has a row for it, the status line; _drawContent() calls it with a page loaded

protected:
    void _drawContent() override; // Draw the hex dump content, or a note in its place while the file is read or for a file without bytes
    void _drawFooter() override;  // Draw the footer with the hints for the file and the offset as they are now

public:
    explicit BinaryFileViewer(const char *filename);                // Constructor with filename, titled with the name of the file
    explicit BinaryFileViewer(String filename);                     // Constructor with filename from Arduino String object
    explicit BinaryFileViewer(const __FlashStringHelper *filename); // Constructor with filename from FlashString (F() macro)
    explicit BinaryFileViewer(decltype(nullptr));                   // Constructor for nullptr, which the C-string and the flash forms would both take: no file, as a null filename
    ~BinaryFileViewer() override;                                   // Destructor

    // Screen interface
    bool open() override;                                                             // Initialize file and screen
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override; // Handle navigation input

    // Display settings
    void setTextSize(uint8_t size); // Set the text size of the dump, 0 taken as 1 and at most 31, and lay the page out again for it
    uint8_t getTextSize() const;    // Get the text size of the dump

    // File information
    uint32_t getCurrentOffset() const; // Get current file offset
    uint32_t getFileSize() const;      // Get total file size
    const char *getFilename() const;   // Get the path of the file, as it was given; "" where its copy found no memory
    bool isFileOpen() const;           // Check if the file could be opened the last time a page was read
    uint32_t getCurrentPage() const;   // Get current page number (1-based)
    uint32_t getCurrentPageIndex() const; // Get current page index (0-based), the number goToPage() takes
    uint32_t getTotalPages() const;    // Get total number of pages

    // Navigation
    bool nextPage();                  // Go to next page; false when there is none or it cannot be loaded
    bool previousPage();              // Go to previous page; false at the start of the file or when it cannot be loaded
    bool goToPage(uint32_t page);     // Go to specific page (0-based); false when the file has no such page or it cannot be loaded
    bool goToOffset(uint32_t offset); // Go to specific file offset, which becomes the first byte of the page; false past the end of the file or when the page cannot be loaded
    bool goToLastPage();              // Go to last page; false when the file has no page or it cannot be loaded
    bool refreshFile();               // Read the file again, its size and the layout with it, and show the page at the current offset, or the last page of a file that has become shorter; false when it cannot be read
};

#endif /* BINARY_FILE_VIEWER_H */
