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

void testScreenViewers()
{
    testTextFollow();
    testTextRetry();
    testTextColumns();
}
