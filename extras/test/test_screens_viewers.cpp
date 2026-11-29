/*
 * test_screens_viewers.cpp - Native tests for the two file viewers on the card of the test
 *
 * Part of test_screens. TextFileViewer and BinaryFileViewer read the card of
 * stub/FakeShield.h, which a test can pull, swap or make fail its reads. The
 * checks pin what the code does today, one expectation each.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "test_screens.h"
#include "BinaryFileViewer.h"
#include "TextFileViewer.h"

// Make a text viewer of a file the current screen and forget what that drew
static TextFileViewer *openText(const char *path)
{
    TextFileViewer *viewer = new TextFileViewer(path);
    M1Shield.setScreen(viewer);
    takeCalls();
    return viewer;
}

// Whether a text holds another one
static bool holds(const std::string &text, const char *part)
{
    return text.find(part) != std::string::npos;
}

// A text viewer that follows its file once a second while auto-paging
static void testTextFollow()
{
    printf("a text viewer that follows its file\n");

    startShield("A", 320, 240);
    loadCard();
    const std::string story = fakeCard().find("/GAMES/ZORK.TXT")->bytes;

    TextFileViewer *viewer = openText("/GAMES/ZORK.TXT");
    viewer->setAutoPagingEnabled(true);
    idle(1500);
    fakeCard().inserted = false;
    idle(1000);
    checkText(shown(viewer), "ZORK.TXT|No SD card", "auto-paging that finds the card pulled shows that in place of the page");
    unsigned begins = fakeCard().begins;
    idle(5000);
    checkText(std::to_string(fakeCard().begins - begins), "0", "and asks for no card while none is mounted: it is not mounted again every second");
    fakeCard().inserted = true;
    press(FAKE_PIN_DOWN);
    CHECK(holds(shown(viewer), "Line 21 of the story"), "DOWN reads the card again and turns the page once it is back");

    loadCard();
    viewer = openText("/GAMES/ZORK.TXT");
    viewer->setAutoPagingEnabled(true);
    idle(1500);
    fakeCard().remove("/GAMES/ZORK.TXT");
    idle(1000);
    checkText(shown(viewer), "ZORK.TXT|Cannot open file", "auto-paging that finds the file gone shows that in place of the page");
    begins = fakeCard().begins;
    idle(5000);
    checkText(std::to_string(fakeCard().begins - begins), "0", "and does not mount the card again for it every second");
    fakeCard().addFile("/GAMES/ZORK.TXT", story);
    idle(1000);
    CHECK(holds(shown(viewer), "Line 60 of a story"), "once the file is back, the next check shows its last page");

    loadCard();
    viewer = openText("/GAMES/ZORK.TXT");
    viewer->setAutoPagingEnabled(true);
    idle(1500);
    fakeCard().find("/GAMES/ZORK.TXT")->bytes += "Line 61, new\n";
    fakeCard().failReads = true;
    idle(1000);
    checkText(shown(viewer), "ZORK.TXT|Cannot read file", "a count of the grown file that fails shows that it cannot be read");
    takeCalls();
    idle(3000);
    CHECK(takeCalls().empty(), "the counts that fail after it draw nothing more");
    fakeCard().failReads = false;
    idle(1000);
    CHECK(holds(shown(viewer), "Line 61, new"), "the next count that succeeds shows the last page with the new line");
}

// A text viewer opened before the card is in the slot
static void testTextRetry()
{
    printf("a text viewer that could not count its file\n");

    startShield("A", 320, 240);
    loadCard();

    fakeCard().inserted = false;
    TextFileViewer *viewer = openText("/GAMES/ZORK.TXT");
    checkText(shown(viewer), "ZORK.TXT|No SD card", "a viewer opened without a card says so in place of the page");
    checkText(hints(viewer), "[^v] Page|[S] Auto", "its footer names UP and DOWN, which read the card again");
    fakeCard().inserted = true;
    press(FAKE_PIN_SELECT);
    checkText(shown(viewer), "ZORK.TXT|No SD card", "SELECT switches auto-paging and does not read the card");
    press(FAKE_PIN_SELECT);
    press(FAKE_PIN_DOWN);
    CHECK(holds(shown(viewer), "Line 1 of the story"), "DOWN counts the file once the card is in, and shows its first page");

    fakeCard().inserted = false;
    viewer = openText("/GAMES/ZORK.TXT");
    fakeCard().inserted = true;
    press(FAKE_PIN_UP);
    CHECK(holds(shown(viewer), "Page 1/3"), "so does UP");

    fakeCard().addFile("/EMPTY.TXT", "");
    viewer = openText("/EMPTY.TXT");
    checkText(shown(viewer), "EMPTY.TXT|File is empty", "a file without lines says that it is empty");
    fakeCard().find("/EMPTY.TXT")->bytes = "Now it has a line\n";
    press(FAKE_PIN_DOWN);
    CHECK(holds(shown(viewer), "Now it has a line"), "and DOWN counts it again");
    loadCard();
}

// A text viewer and a line that ends in the column a panel shows in part
static void testTextColumns()
{
    printf("a text viewer and the last column\n");

    startShield("A", 320, 240);
    loadCard();

    // 318 pixels of content: 52 columns show whole behind the margin of 5,
    // and a 53rd shows its first pixel
    const std::string line = std::string(52, 'a') + "Z";
    fakeCard().addFile("/EDGE.TXT", line + "\nshort\n");
    TextFileViewer *viewer = openText("/EDGE.TXT");
    checkText(shown(viewer), "EDGE.TXT|" + line + "|>|short|Page 1/1", "a line whose last character falls in the column the panel shows in part has the mark over the last whole column");
    checkText(hints(viewer), "[<>] Scroll|[S] Auto", "and the footer offers to scroll");
    press(FAKE_PIN_RIGHT);
    CHECK(holds(shown(viewer), "aaaaZ|<|"), "RIGHT brings its last character into view");
    loadCard();
}

// Lines of a number of lines with one line end, "Line 1<end>Line 2<end>..."
static std::string numberedLines(unsigned count, const char *end)
{
    std::string text;
    for (unsigned line = 1; line <= count; line++)
    {
        text += "Line " + std::to_string(line) + end;
    }
    return text;
}

// The rows of a text viewer's page and its status line, without the title
static std::string pageOf(TextFileViewer *viewer)
{
    const std::string text = shown(viewer);
    return text.substr(text.find('|') + 1);
}

// How a text viewer ends its lines, and shows tabs and control bytes
static void testTextLineEnds()
{
    printf("a text viewer and the bytes of its lines\n");

    startShield("A", 320, 240);
    loadCard();

    fakeCard().addFile("/CR.TXT", "First\rSecond\rThird\r");
    checkText(pageOf(openText("/CR.TXT")), "First|Second|Third|Page 1/1", "a carriage return that no line feed follows ends a line, as in the text files of a TRS-80");
    fakeCard().addFile("/MIX.TXT", "One\r\nTwo\rThree\nFour");
    checkText(pageOf(openText("/MIX.TXT")), "One|Two|Three|Four|Page 1/1", "CR LF, a lone CR and a lone LF each end one line");
    fakeCard().addFile("/CRS.TXT", numberedLines(60, "\r"));
    TextFileViewer *viewer = openText("/CRS.TXT");
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_DOWN);
    checkText(pageOf(viewer).substr(0, 8), "Line 41|", "a file of lone CRs is counted in pages, and the third page starts with line 41");
    fakeCard().addFile("/CRLF.TXT", numberedLines(60, "\r\n"));
    viewer = openText("/CRLF.TXT");
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_DOWN);
    checkText(pageOf(viewer).substr(0, 8), "Line 41|", "so is a file of CR LF, without an empty row at the start of a page");

    fakeCard().addFile("/TAB.TXT", "a\tb\tc\n\tx\nabcd\te\n");
    checkText(pageOf(openText("/TAB.TXT")), "a   b   c|    x|abcd    e|Page 1/1", "a tab moves the text on to the next tab stop, every 4 columns");
    fakeCard().addFile("/CTRL.TXT", std::string("A\x01" "B\x1b" "C\x7f" "D\n", 8));
    checkText(pageOf(openText("/CTRL.TXT")), "A.B.C.D|Page 1/1", "another control byte, and DEL, show as a dot");

    fakeCard().addFile("/LONG.TXT", std::string(512, 'x') + "\r\nnext\n");
    viewer = openText("/LONG.TXT");
    for (int step = 0; step < 100; step++)
    {
        press(FAKE_PIN_RIGHT);
    }
    const std::string row = pageOf(viewer);
    checkText(row.substr(row.find('|') - 4, 5), "xxxx|", "a line of 512 characters that ends in CR LF is whole: its last columns are no dots");
    loadCard();
}

// The rows of a hex viewer
static void testHexRows()
{
    printf("the rows of a hex viewer\n");

    startShield("A", 320, 240);
    loadCard();

    BinaryFileViewer *viewer = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    M1Shield.setScreen(viewer);
    const std::string page = shown(viewer);
    CHECK(holds(page, "|00000008: |08 09 0A 0B 0C 0D 0E 0F | ........|"), "a row shows its address, its bytes in upper-case hex and their characters, a dot for a control byte");
    CHECK(holds(page, "|00000078: |78 79 7A 7B 7C 7D 7E 7F | xyz{|}~.|"), "the characters run from 0x20 to 0x7E, and DEL is a dot");
    press(FAKE_PIN_DOWN);
    CHECK(holds(shown(viewer), "|Page 2/4  00000098-0000012F of 00000258"), "the status line writes its hex in upper case as well");
}

// RIGHT in a hex viewer: to the last page, or the page read again
static void testHexRight()
{
    printf("a hex viewer and RIGHT\n");

    startShield("A", 320, 240);
    loadCard();

    fakeCard().inserted = false;
    BinaryFileViewer *viewer = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    M1Shield.setScreen(viewer);
    CHECK(holds(shown(viewer), "|No SD card"), "a hex viewer opened without a card says so in place of the page");
    fakeCard().inserted = true;
    press(FAKE_PIN_RIGHT);
    CHECK(holds(shown(viewer), "|Page 1/4  "), "RIGHT reads the card again once it is in, as UP, DOWN and LEFT do, and shows the first page");

    viewer = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    M1Shield.setScreen(viewer);
    press(FAKE_PIN_RIGHT);
    CHECK(holds(shown(viewer), "|Page 4/4  "), "RIGHT goes to the last page");

    takeCalls();
    const size_t opened = fakeCard().handles.size();
    press(FAKE_PIN_RIGHT);
    CHECK(takeCalls().empty() && fakeCard().handles.size() == opened, "on the last page RIGHT reads nothing and draws nothing");

    fakeCard().inserted = false;
    press(FAKE_PIN_LEFT);
    CHECK(holds(shown(viewer), "|No SD card"), "a turn that fails shows the error and stays on the last page");
    fakeCard().inserted = true;
    press(FAKE_PIN_RIGHT);
    CHECK(holds(shown(viewer), "|Page 4/4  "), "where RIGHT reads that page again");
    loadCard();
}

void testScreenViewers()
{
    testTextFollow();
    testTextRetry();
    testTextColumns();
    testTextLineEnds();
    testHexRows();
    testHexRight();
}
