/*
 * HexDumpViewer.h - BinaryFileViewer that reports its place in the file and jumps through it
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef HEX_DUMP_VIEWER_H
#define HEX_DUMP_VIEWER_H

#include <BinaryFileViewer.h>

// Adds to the viewer: the file name as title, a jump on the select button,
// and the place in the file on the progress bar and on Serial
class HexDumpViewer : public BinaryFileViewer
{
private:
    uint8_t _labels; // Which set of footer labels is shown: one of the states _setLabels() tells apart

    void _reportPosition();           // Set the progress bar to the place in the file and print that place on Serial, and fit the footer to what was read
    void _setLabels();                // Name in the footer the buttons that do something in the state the viewer is in
    void _applyLabels(uint8_t state); // Set the footer labels of one of the states _setLabels() tells apart, and remember it

public:
    explicit HexDumpViewer(const __FlashStringHelper *filename); // Constructor with the name of the file on the card from FlashString (F() macro), which becomes the title

    bool open() override;                                                             // Let the viewer read the first page, then report what it found
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override; // Jump on the select button, leave the rest to the viewer
};

#endif /* HEX_DUMP_VIEWER_H */
