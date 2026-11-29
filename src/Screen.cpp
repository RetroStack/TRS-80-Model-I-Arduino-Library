/*
 * Screen.cpp - Abstract base class for all UI screens
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "Screen.h"
#include "M1Shield.h"
#include "utils.h"

// Constructor - initialize screen as inactive
Screen::Screen()
{
    _active = false;
    _title = nullptr;

    // The logger of M1Shield, if it has one by now, so that what the
    // constructors of the derived classes log is not lost. setLogger()
    // replaces it.
    _logger = M1Shield.getLogger();
}

// Destructor - cleanup title memory
Screen::~Screen()
{
    clearTitle();
}

// Check if screen is currently active
bool Screen::isActive() const
{
    return _active;
}

// Set logger for debugging output
void Screen::setLogger(ILogger &logger)
{
    _logger = &logger;
}

// Get logger instance
ILogger *Screen::getLogger() const
{
    return _logger;
}

// Activate screen and perform initial setup
bool Screen::open()
{
    if (_active)
    {
        return true; // Already active
    }

    _active = true;
    _redrawAll(); // Trigger initial rendering on every enabled target

    return true;
}

// Draw the screen to every enabled render target and push each one
//
// Called inside a render pass, it draws on the target of that pass and
// pushes nothing: the frame is whole only when the pass that is running has
// drawn the rest of it, and that pass pushes it then.
void Screen::_redrawAll()
{
    const bool ownPass = !M1Shield.getRenderManager().inRenderPass();

    M1Shield.renderAll([this, ownPass]
                       {
                           _drawScreen();
                           if (ownPass)
                           {
                               M1Shield.display();
                           }
                       });
}

// Deactivate screen and perform cleanup
void Screen::close()
{
    if (!_active)
    {
        return; // Already closed
    }

    _active = false;
}

// Force complete redraw of screen content
void Screen::refresh()
{
    if (_active)
    {
        _redrawAll();
    }
}

// Check if current display is small (either dimension <= 128 pixels)
bool Screen::isSmallDisplay() const
{
    // The rule lives on RenderTarget. M1Shield answers with the size of the
    // active target, or with the size of its display when there is none.
    return RenderTarget::isSmallSize(M1Shield.getScreenWidth(), M1Shield.getScreenHeight());
}

// Set screen title/name
void Screen::setTitle(const char *title)
{
    if (title == _title)
    {
        return; // The title as it is, or none where there is none
    }

    // The new title is copied before the current one is freed: it may point
    // into it, as getTitle() + 2 does
    char *copy = nullptr;
    if (title != nullptr && title[0] != '\0')
    {
        size_t titleLen = strlen(title);
        copy = (char *)malloc(titleLen + 1); // +1 for null terminator
        if (copy != nullptr)
        {
            strcpy(copy, title); // Safe because we allocated exact size needed
        }
        else
        {
            _logAllocFailure(F("Screen[%s]: setTitle(): cannot allocate the title; the screen has none"));
        }
    }

    clearTitle();
    _title = copy;
}

// Set screen title from Arduino String object
void Screen::setTitle(String title)
{
    setTitle(title.c_str());
}

// Set screen title from FlashString (F() macro)
void Screen::setTitleF(const __FlashStringHelper *title)
{
    if (title == nullptr)
    {
        clearTitle();
        return;
    }

    FlashBuffer copy(title);
    if (!copy.valid())
    {
        _logAllocFailure(F("Screen[%s]: setTitleF(): cannot allocate the title; the screen has none"));
        clearTitle();
        return;
    }

    setTitle(copy.c_str());
}

// Clear the current title
void Screen::clearTitle()
{
    if (_title != nullptr)
    {
        free(_title);
        _title = nullptr;
    }
}

// Get current screen title
const char *Screen::getTitle() const
{
    return _title; // May be nullptr if no title set
}

// Name of this screen in a log line: its title, or "Unknown" without one
const char *Screen::_logName() const
{
    return (_title != nullptr) ? _title : "Unknown";
}

// Log an error for an allocation that failed
//
// The format has a place for the name of the screen, %s. Without a logger
// the name is not looked up and nothing is formatted.
void Screen::_logAllocFailure(const __FlashStringHelper *format) const
{
    if (_logger)
    {
        _logger->errF(format, _logName());
    }
}

// Log an error for an allocation that failed, of one item of several
//
// The format has a place for the name of the screen, %s, and for the index
// of the item behind it, %d.
void Screen::_logAllocFailure(const __FlashStringHelper *format, int index) const
{
    if (_logger)
    {
        _logger->errF(format, _logName(), index);
    }
}
