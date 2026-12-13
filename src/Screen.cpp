/*
 * Screen.cpp - Abstract base class for all UI screens
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

// Built only into a sketch that brings the Adafruit GFX Library in, by
// including M1Shield.h, a screen header other than Screen.h or a display
// provider. The test comes before every include: avr-gcc 7.3 skips an
// #include of a header that an earlier __has_include did not find (GCC bug
// 80753), and arduino-cli would then not add the library to the build.
// CONTRIBUTING.md has the rule.
#if __has_include(<Adafruit_GFX.h>)

#include "Screen.h"
#include "M1Shield.h"
#include "utils.h"

// Said by the String forms of the screens that a String without text would
// empty or drop without a word: setTitle(), _setErrorState(), notify(),
// alert() and confirm(), once per call. On the board such a String is one
// that found no memory, or one built from nullptr, which cannot be told
// apart. It takes the class, the name of the screen and the function. The
// String forms of ContentScreen.cpp say it as well, so it is kept in flash
// once. setButtonItems(), setMenuItems() and the String constructor of
// LoggerScreen say the same words through _logAllocFailure(), whose one call
// takes less code there than this format's. drawText() and
// drawSecondaryText() say nothing, as a draw comes back with every frame;
// the String constructors of the file viewers show that the file cannot be
// opened, and the String forms of a logger write a line with an empty
// message.
extern const char SCREEN_NO_STRING_TEXT[] PROGMEM;
const char SCREEN_NO_STRING_TEXT[] PROGMEM = "%S[%s]: %S(): a String argument has no text, as when it found no memory";

// Constructor - initialize screen as inactive
// The logger is that of M1Shield, if it has one by now, so that what the
// constructors of the derived classes log is not lost. setLogger() replaces
// it.
Screen::Screen() : _active(false),
                   _logger(M1Shield.getLogger()),
                   _title(nullptr)
{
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
    _setTitle(title, false);
}

// Set screen title from Arduino String object
//
// A String without text clears the title, as nullptr does, and is logged
// while the stack has room for the line: a String has none where the heap
// was short.
void Screen::setTitle(String title)
{
    if (title.c_str() == nullptr && ILogger::isSet(_logger) && canLogAllocFailure(_logger))
    {
        _logger->errF((const __FlashStringHelper *)SCREEN_NO_STRING_TEXT, F("Screen"), _logName(), F("setTitle"));
    }

    setTitle(title.c_str());
}

// Set screen title from FlashString (F() macro)
void Screen::setTitleF(const __FlashStringHelper *title)
{
    _setTitle((const char *)title, true);
}

// Set the title from a text in RAM or, with inFlash, in flash
//
// The new title is copied, from flash straight into its block, before the
// current one is freed: it may point into it, as getTitle() + 2 does. Without
// the memory for the copy the title stays as it was. No text and an empty
// one clear it.
void Screen::_setTitle(const char *title, bool inFlash)
{
    if (!inFlash && title == _title)
    {
        return; // The title as it is, or none where there is none
    }

    char *copy;
    if (!copyText(title, inFlash, false, copy))
    {
        _logAllocFailure(inFlash ? F("Screen[%s]: setTitleF(): cannot allocate the title; the title stays as it was")
                                 : F("Screen[%s]: setTitle(): cannot allocate the title; the title stays as it was"));
        return;
    }

    clearTitle();
    _title = copy;
}

// Clear the current title
void Screen::clearTitle()
{
    free(_title);
    _title = nullptr;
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
// the name is not looked up and nothing is formatted, and without the stack
// for the line it is counted instead (canLogAllocFailure()).
void Screen::_logAllocFailure(const __FlashStringHelper *format) const
{
    if (ILogger::isSet(_logger) && canLogAllocFailure(_logger))
    {
        _logger->errF(format, _logName());
    }
}

// Log an error for an allocation that failed, with a number
//
// The format has a place for the name of the screen, %s, and for a number
// behind it, %d: the index of the item of several that found no memory, or
// how many items did not.
void Screen::_logAllocFailure(const __FlashStringHelper *format, int index) const
{
    if (ILogger::isSet(_logger) && canLogAllocFailure(_logger))
    {
        _logger->errF(format, _logName(), index);
    }
}

#endif // __has_include(<Adafruit_GFX.h>)
