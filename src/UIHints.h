/*
 * UIHints.h - The control hints of the UI screens, in one vocabulary
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef UI_HINTS_H
#define UI_HINTS_H

#include <Arduino.h>

// A hint names a control and what it does on the screen that shows it, as
// "[key] Verb". The keys are [M] for the menu button, [S] for the select
// button, [^v] for up and down, [<>] for left and right, [<] for left, [>]
// for right and [Any] for any button. A screen shows a hint only in a state
// in which its control does something; a hint for two keys, where either of
// them does.
enum UIHint : uint8_t
{
    UI_HINT_BACK,   // The menu button leads back to the screen before this one
    UI_HINT_UP,     // The menu button goes to the folder above
    UI_HINT_MOVE,   // Up and down move the selection
    UI_HINT_PAGE,   // Up and down turn the page
    UI_HINT_REREAD, // Up and down read again a file that has no page
    UI_HINT_SCROLL, // Left and right scroll the text sideways
    UI_HINT_ENDS,   // Left goes to the first page and right to the last one
    UI_HINT_SELECT, // The select button activates the selected item
    UI_HINT_OPEN,   // The select button opens the selected file or folder
    UI_HINT_RETRY,  // The select button reads the card or the file again
    UI_HINT_AUTO,   // The select button switches auto-paging on and off
    UI_HINT_PAUSE,  // Left holds the timeout of a console page that waits to be turned
    UI_HINT_NEXT,   // Right turns a console page that waits
    UI_HINT_ANY,    // Any button turns a console page that waits
    UI_HINT_COUNT   // Number of hints
};

// The text of every hint, in flash: one after the other in the order of
// UIHint, each with its terminator
const char UI_HINT_TEXTS[] PROGMEM =
    "[M] Back\0"
    "[M] Up\0"
    "[^v] Move\0"
    "[^v] Page\0"
    "[^v] Retry\0"
    "[<>] Scroll\0"
    "[<>] Ends\0"
    "[S] Select\0"
    "[S] Open\0"
    "[S] Retry\0"
    "[S] Auto\0"
    "[<] Pause\0"
    "[>] Next\0"
    "[Any] Next";

// A set of hints, one bit for each. They are shown in the order of UIHint.
typedef uint16_t UIHintSet;

constexpr UIHintSet uiHintBit(UIHint hint) { return (UIHintSet)(1u << hint); } // The set that holds one hint

// A panel narrower than this shows a hint in its compact form, without the
// space behind the key: "[M]Back". From this width on, every row of hints the
// library shows fits a footer in full, and in the compact form from 240 pixels on.
constexpr uint16_t UI_HINT_FULL_WIDTH = 264;

constexpr uint8_t UI_HINT_ROW_COUNT = 4; // Most hints a footer shows
constexpr uint8_t UI_HINT_ROW_SIZE = 40; // Characters of the fullest row of hints the library shows, a terminator behind each

#endif /* UI_HINTS_H */
