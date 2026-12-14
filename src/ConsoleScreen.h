/*
 * ConsoleScreen.h - Console screen that writes text line by line and turns a full page
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef CONSOLE_SCREEN_H
#define CONSOLE_SCREEN_H

#include <Arduino.h>
#include "ContentScreen.h"
#include "utils.h"

// Auto-paging behavior when console reaches bottom of screen
enum ConsolePagingMode
{
    PAGING_AUTO_CLEAR,   // Keep a full page until more text arrives, then clear it and continue without waiting
    PAGING_WAIT_TIMEOUT, // Wait for the timeout before clearing; RIGHT clears at once and LEFT holds the timeout
    PAGING_WAIT_BUTTON,  // Wait for any button press before clearing
    PAGING_WAIT_BOTH     // Wait for the timeout or a button, whichever comes first; LEFT holds the timeout instead; the default
};

// Console screen for terminal-like text output: it writes line by line and turns a full page
class ConsoleScreen : public ContentScreen, public Print
{
private:
    // Text positioning and rendering state
    ConsoleCursor _cursor; // Where the next character goes on the page, and whether the page is full
    uint16_t _lineHeight;  // Height of each text line (pixels)
    uint16_t _charWidth;   // Width of each character (pixels)
    bool _turnInWrite;     // True while write() turns a page: cls() clears it without a push, and the text after it is pushed with it (near the top of the object, where AVR reaches it in one instruction)
    uint8_t _textSize;     // Text size asked for (1, 2, 3, etc.)
    uint8_t _drawTextSize; // Text size drawn with: the one asked for, or 1 where the primary display is small

    // Color settings
    uint16_t _textColor;      // Current text foreground color
    uint16_t _textBgColor;    // Text background color set with setTextColor(foreground, background)
    bool _hasTextBgColor;     // Whether text is drawn on that color; without it, on the console background
    uint16_t _consoleBgColor; // Console area background color

    // Tab settings
    uint8_t _tabSize; // Number of characters per tab stop

    // The page: the part of the primary target's content area that text is laid out in
    uint16_t _pageWidth;  // Width of the page
    uint16_t _pageHeight; // Height of the page

    // One-time execution tracking
    unsigned long _screenOpenTime; // Timestamp when screen was opened
    bool _hasExecutedOnce;         // Whether _executeOnce() has been called

    // Auto-forward functionality
    bool _autoForwardEnabled;               // Whether auto-forward is enabled
    unsigned long _autoForwardDelayMs;      // Delay in milliseconds before auto-forward triggers
    unsigned long _executeOnceCompleteTime; // Time the pending auto-forward counts its delay from; 0 while none is pending
    bool _autoForwardTriggered;             // True only while the auto-forward's call to actionTaken() runs
    uint8_t _countdownBar;                  // Progress value this console gave the bar to count the auto-forward delay down; 0 while it shows none

    // Auto-paging management
    ConsolePagingMode _pagingMode;      // Current paging behavior mode
    uint16_t _pagingTimeoutMs;          // Timeout in milliseconds for auto-paging
    bool _isWaitingForPaging;           // True when console is full and waiting
    unsigned long _pagingWaitStartTime; // When the paging wait period started
    bool _pagingPaused;                 // True when paging timeout is paused by LEFT button
    bool _pagingBlocking;               // True while write() holds its caller until a waiting page is turned
    uint8_t _pagingSeconds;             // Seconds of its timeout the paging prompt shows as left; 0 while it shows no count
    bool _leaving;                      // True once Menu ended a page wait in PAGING_WAIT_TIMEOUT: write() shows nothing more and loop() leads back

    void _updateLayout(); // Settle the text size and the page that text is laid out in

    size_t _layoutText(const uint8_t *text, size_t size, bool draw); // Move the cursor through text until the text ends or a character finds the page full, drawing on the active target if asked; returns the characters taken
    size_t _printFlash(const __FlashStringHelper *text, bool lineEnd); // Write a text held in flash, and CR LF after it if asked, copied into RAM 32 bytes at a time with one write() for each; returns the characters written

    void _resetPage(); // Start a fresh page: cursor at the top left and no page waiting

    void _handlePaging(bool needsRoom);                     // Deal with a full page as the paging mode asks, given whether a character is waiting for room on it
    bool _servicePaging(bool left, bool right, bool other); // Let a waiting page take its next step; false when it stays as it is
    bool _servicePagingButtons(uint16_t pressed);           // _servicePaging() for inputs given by their bits of ActionTaken: any leftward one, any rightward one, and the other buttons
    bool _pagingUsesTimeout() const { return _pagingMode == PAGING_WAIT_TIMEOUT || _pagingMode == PAGING_WAIT_BOTH; } // Whether the paging mode turns a waiting page when its timeout runs out
    bool _pagingUsesButtons() const { return _pagingMode == PAGING_WAIT_BUTTON || _pagingMode == PAGING_WAIT_BOTH; }  // Whether the paging mode turns a waiting page with any button
    bool _pollPaging();                                     // Poll the buttons and let a waiting page take its next step; false when it stays as it is
    bool _updatePagingSeconds();                            // Bring the count the paging prompt shows up to date; true when it changed
    void _showPagingMessage();                              // Display paging prompt message on every enabled target
    void _drawPagingMessage();                              // Draw the paging prompt into the active target
    void _waitForPagingIfNeeded();                          // Block execution until paging wait is resolved

    void _setCountdownBar(uint8_t value); // Count the auto-forward delay down in the progress bar, unless the sketch is using the bar; 0 empties it

protected:
    // Optional one-time execution method called by loop() once 100 ms have passed since the console opened
    virtual void _executeOnce() {}

    void _drawContent() override;                                        // Draw the console content area
    void _drawFooter() override;                                         // Draw the footer, or the paging prompt in its place while a page waits to be turned
    void _restoreOverlayContent(uint16_t top, uint16_t height) override; // Blank the rows of the console an overlay band covered and keep the text around them; a waiting page gets its prompt back

    uint16_t _getTextColor() const;         // Same as getTextColor()
    uint16_t _getTextBackground() const;    // Text background color output is drawn on: the one set for text, else that of the console
    bool _hasTextBackground() const;        // Whether text has a background color of its own, set with setTextColor(foreground, background)
    uint16_t _getConsoleBackground() const; // Same as getBackgroundColor()
    void _setPagingBlocking(bool blocking); // Whether write() holds its caller while a page waits to be turned (the default), or turns that page and writes on
    bool _isPagingBlocking() const;         // Whether write() holds its caller while a page waits to be turned, as _setPagingBlocking() last set it
    bool _isAtLineStart() const;            // Whether the cursor stands at the start of a line, so that text written next starts in its first column
    uint16_t _getPageLines();               // Lines of text a page holds, laid out as text written now would be; one at least

public:
    ConsoleScreen();          // Constructor - initialize console with default settings
    ~ConsoleScreen() override; // Destructor

    bool open() override; // Override Screen::open() to initialize timing for one-time execution

    // Print Interface Implementation (required for Arduino Print class)
    size_t write(uint8_t c) override;                          // Write a single character to the console (Print interface)
    size_t write(const uint8_t *buffer, size_t size) override; // Write buffer of characters to console (Print interface optimization)

    // Keep write(const char *) and write(const char *, size_t) of Print beside the two above, which hide them.
    // The four forms for a number are the ones Serial has: with them write(0) is a byte, not a missing text.
    using Print::write;
    size_t write(unsigned long n) { return write((uint8_t)n); } // Write the low byte of an unsigned long as one character
    size_t write(long n) { return write((uint8_t)n); }          // Write the low byte of a long as one character
    size_t write(unsigned int n) { return write((uint8_t)n); }  // Write the low byte of an unsigned int as one character
    size_t write(int n) { return write((uint8_t)n); }           // Write the low byte of an int, or a character, as one character

    // Keep print() and println() of Print beside the two forms for a text held in flash, which hide them
    using Print::print;
    using Print::println;
    size_t print(const __FlashStringHelper *text);   // Print a text held in flash (F() macro) in parts of up to 32 characters, each one write(), where Print writes one character at a time
    size_t println(const __FlashStringHelper *text); // Print a text held in flash (F() macro) and a line end the same way, the line end in the last part where it fits

    // Screen Interface Implementation
    void loop() override;                                                             // Main loop processing for console screen updates
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override; // Handle user input actions

    // Console Control Methods
    void cls();     // Clear screen and reset cursor to top-left; a page that waits to be turned is turned
    void clearScreen(); // Same as cls()

    // Console Configuration Methods. Colors are raw RGB565 and converted for each display when it is drawn
    void setTextColor(uint16_t foreground);                      // Set text color for subsequent output, drawn on the console background
    void setTextColor(uint16_t foreground, uint16_t background); // Set text color and a background color of its own for subsequent output
    void setBackgroundColor(uint16_t color);                     // Set console background color
    void setConsoleBackground(uint16_t color);                   // Same as setBackgroundColor()
    void setTextSize(uint8_t size);                              // Set text size for subsequent output (size 1 where the primary display is small)
    void setTabSize(uint8_t size);                               // Set tab size in characters
    uint16_t getTextColor() const;                               // Get the text color set for output
    uint16_t getTextBackgroundColor() const;                     // Get the color text is drawn on: the background given to setTextColor(foreground, background), else the console background
    bool hasTextBackgroundColor() const;                         // Check if text has a background color of its own, set with setTextColor(foreground, background)
    uint16_t getBackgroundColor() const;                         // Get the console background color
    uint8_t getTextSize() const;                                 // Get the text size asked for
    uint8_t getTabSize() const;                                  // Get the tab size in characters

    // Console Paging Configuration Methods
    void setPagingMode(ConsolePagingMode mode);                      // Set console paging behavior mode
    void setPagingTimeout(uint16_t timeoutMs);                       // Set paging timeout duration
    ConsolePagingMode getPagingMode() const;                         // Get current paging mode
    uint16_t getPagingTimeout() const;                               // Get current paging timeout
    bool isWaitingForPaging() const;                                 // Check if console is currently waiting for paging action
    bool isPagingWaiting() const { return isWaitingForPaging(); }    // Same as isWaitingForPaging(); kept for sketches written for 1.3.2
    void setAutoForward(bool enabled, unsigned long delayMs = 5000); // Enable or disable auto-forward functionality
    bool isAutoForwardEnabled() const;                               // Check if auto-forward is currently enabled
    unsigned long getAutoForwardDelay() const;                       // Get current auto-forward delay
    void continuePaging();                                           // Manually trigger page continuation
};

#endif /* CONSOLE_SCREEN_H */
