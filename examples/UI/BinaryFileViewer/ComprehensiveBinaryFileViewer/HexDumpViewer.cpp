/*
 * HexDumpViewer.cpp - BinaryFileViewer that reports its place in the file and jumps through it
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "HexDumpViewer.h"

// Constructor
HexDumpViewer::HexDumpViewer(const __FlashStringHelper *filename) : BinaryFileViewer(filename)
{
    // The name of the file in place of the title "Binary File Viewer"
    setTitleF(filename);

    // The footer names the buttons this screen answers to: those of the
    // viewer, spelled as its own hints are, and the jump this class adds. A
    // small panel, such as the 128x64 OLEDs, has no footer; the buttons work
    // all the same.
    const __FlashStringHelper *buttons[] = {F("[M] Back"), F("[^v] Page"), F("[<>] Ends"), F("[S] Jump")};
    setButtonItemsF(buttons, 4);
}

// Let the viewer read the first page, then report what it found
bool HexDumpViewer::open()
{
    // The viewer lays the page out for the panel here and reads the first
    // page. Without a card or the file it opens all the same and shows the
    // reason in place of the dump.
    if (!BinaryFileViewer::open())
    {
        return false;
    }

    _reportPosition();
    return true;
}

// Jump on the select button, leave the rest to the viewer
Screen *HexDumpViewer::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    if (action & (BUTTON_SELECT | BUTTON_JOYSTICK))
    {
        if (_hasErrorState())
        {
            // Read the page again that could not be read. goToOffset() puts
            // any byte of the file first on the page. It needs the size of
            // the file, so it does nothing for a file that never opened.
            goToOffset(getCurrentOffset());
        }
        else
        {
            // A quarter of the file ahead, and from the last quarter back to
            // the first page. getCurrentPageIndex() counts from 0, as
            // goToPage() does.
            const uint32_t pages = getTotalPages();
            const uint32_t target = getCurrentPageIndex() + (pages + 3) / 4;
            goToPage((target < pages) ? target : 0);
        }
    }
    else
    {
        // UP and DOWN turn the page, LEFT and RIGHT show the first and the
        // last page, and MENU returns the back screen the file menu has set
        Screen *backScreen = BinaryFileViewer::actionTaken(action, offsetX, offsetY);
        if (backScreen != nullptr)
        {
            return backScreen;
        }
    }

    _reportPosition();
    return nullptr;
}

// Set the progress bar to the place in the file and print that place on Serial
void HexDumpViewer::_reportPosition()
{
    Serial.print(getTitle());

    if (_hasErrorState())
    {
        // The panel shows the reason. isFileOpen() tells a file that could
        // not be opened from one whose page could not be loaded.
        Serial.println(isFileOpen() ? F(": page not loaded") : F(": not opened"));
        setProgressValue(0);
        return;
    }

    const uint32_t pages = getTotalPages();
    const uint32_t page = getCurrentPage();

    Serial.print(F(": page "));
    Serial.print(page);
    Serial.print(F(" of "));
    Serial.print(pages);
    Serial.print(F(", from offset 0x"));
    Serial.print(getCurrentOffset(), HEX);
    Serial.print(F(", file size "));
    Serial.println(getFileSize());

    // The bar at the bottom fills up to the last page
    setProgressValue((pages > 0) ? (int)(page * 100 / pages) : 0);
}
