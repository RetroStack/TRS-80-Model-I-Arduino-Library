/*
 * test_screens_viewers.cpp - Native tests for the two file viewers on the card of the test
 *
 * Part of test_screens. TextFileViewer and BinaryFileViewer read the card of
 * stub/FakeShield.h, which a test can pull, swap or make fail its reads; the
 * lines the file screens log of such a failure, FileBrowser's among them,
 * are checked here as well. The checks pin what the code does today, one
 * expectation each.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "test_screens.h"
#include "content_area.h"
#include "BinaryFileViewer.h"
#include "FileBrowser.h"
#include "SDCard.h"
#include "TextFileViewer.h"
#include <type_traits>
#include <utility>

// Make a text viewer of a file the current screen and forget what that drew
static TextFileViewer *openText(const char *path)
{
    TextFileViewer *viewer = new TextFileViewer(path);
    M1Shield.setScreen(viewer);
    takeCalls();
    return viewer;
}

// The columns at which the texts drawn into the footer of a panel 240 pixels
// high start, as "9,66", since the calls were last taken; every call is
// forgotten
static std::string footerStarts()
{
    std::string starts;
    int x = 0, y = -1;
    for (const std::string &call : gfxCalls())
    {
        const size_t cursor = call.find(" setCursor ");
        if (cursor != std::string::npos)
        {
            sscanf(call.c_str() + cursor + 11, "%d %d", &x, &y);
        }
        else if (call.find(" print \"") != std::string::npos && y >= FOOTER_TOP)
        {
            starts += (starts.empty() ? "" : ",") + std::to_string(x);
        }
    }
    gfxCalls().clear();
    return starts;
}

// The texts drawn in the first frame since the calls were last taken, those
// before the first push to a display, on a row from one to before another;
// every call is forgotten
static std::string firstFrameTextsOf(int16_t fromY, int16_t toY)
{
    std::string text;
    int x = 0, y = -1;
    for (const std::string &call : gfxCalls())
    {
        const size_t cursor = call.find(" setCursor ");
        const size_t quote = call.find(" print \"");
        if (call.size() >= 8 && call.compare(call.size() - 8, 8, " display") == 0)
        {
            break;
        }
        if (cursor != std::string::npos)
        {
            sscanf(call.c_str() + cursor + 11, "%d %d", &x, &y);
        }
        else if (quote != std::string::npos && y >= fromY && y < toY)
        {
            text += (text.empty() ? "" : "|") + printedText(call, quote);
        }
    }
    gfxCalls().clear();
    return text;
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

    // A file in the top folder of a FAT16 card is found, with its size, in
    // the block of that folder the SD library holds, also once the card is
    // pulled: a check reads a byte of it
    loadCard();
    std::string log;
    for (unsigned line = 1; line <= 30; line++)
    {
        log += "Event " + std::to_string(line) + "\n";
    }
    fakeCard().addFile("/DEBUG.LOG", log);
    viewer = openText("/DEBUG.LOG");
    viewer->setAutoPagingEnabled(true);
    idle(1500);
    fakeCard().inserted = false;
    idle(1000);
    checkText(shown(viewer), "DEBUG.LOG|No SD card", "auto-paging that finds the card pulled under a file of the top folder of a FAT16 card shows that in place of the page");
    takeCalls();
    idle(5000);
    CHECK(takeCalls().empty(), "and draws nothing more while the card is out");
    fakeCard().inserted = true;
    fakeCard().find("/DEBUG.LOG")->bytes += "Event 31, new\n";
    press(FAKE_PIN_DOWN);
    idle(1000);
    CHECK(holds(shown(viewer), "Event 31, new"), "with the card back, the check after DOWN shows the last page with the new line");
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
    checkText(hints(viewer), "[^v] Retry|[S] Auto", "its footer names UP and DOWN as what they do there: they read the card again");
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

    viewer = openText("/GAMES/ZORK.TXT");
    M1Shield.activateJoystick();
    press(FAKE_PIN_JOYSTICK_BUTTON);
    M1Shield.deactivateJoystick();
    CHECK(viewer->isAutoPagingEnabled(), "the press of the stick switches auto-paging, as SELECT does");
    viewer->setAutoPagingEnabled(false);

    fakeCard().addFile("/EMPTY.TXT", "");
    viewer = openText("/EMPTY.TXT");
    checkText(shown(viewer), "EMPTY.TXT|File is empty", "a file without lines says that it is empty");
    checkText(hints(viewer), "[^v] Retry|[S] Auto", "and its footer names UP and DOWN, which count it again");
    fakeCard().find("/EMPTY.TXT")->bytes = "Now it has a line\n";
    press(FAKE_PIN_DOWN);
    CHECK(holds(shown(viewer), "Now it has a line"), "and DOWN counts it again");

    viewer = openText("/GAMES/ZORK.TXT");
    fakeCard().failReads = true;
    press(FAKE_PIN_DOWN);
    fakeCard().failReads = false;
    checkText(shown(viewer), "ZORK.TXT|Cannot read file", "a page that cannot be read says so in place of the text");
    checkText(hints(viewer), "[^v] Page|[S] Auto", "and the footer keeps [^v] Page: the file has pages, which UP and DOWN turn to and read again");

    // Closed on its last page and opened again without a card, the viewer
    // starts at the first page, as an open that counted the file does
    viewer = openText("/GAMES/ZORK.TXT");
    CHECK(viewer->goToPage(2) && holds(shown(viewer), "Page 3/3"), "goToPage(2) turns to the last of the three pages");
    viewer->close();
    CHECK(viewer->getCurrentPage() == 1 && viewer->getTotalPages() == 0, "a closed viewer has no pages and stands on the first, not on page 3 of 0");
    fakeCard().inserted = false;
    viewer->open();
    CHECK(viewer->getCurrentPageIndex() == 0 && holds(shown(viewer), "No SD card"), "opened again without a card, it says so and stands on the first page");
    fakeCard().inserted = true;
    press(FAKE_PIN_DOWN);
    CHECK(holds(shown(viewer), "Page 1/3") && holds(shown(viewer), "Line 1 of the story"), "DOWN with the card back shows the first page, not the one it was closed on");

    viewer->goToPage(2);
    viewer->close();
    fakeCard().inserted = false;
    viewer->open();
    fakeCard().inserted = true;
    press(FAKE_PIN_UP);
    CHECK(holds(shown(viewer), "Page 1/3"), "and the first UP reads the card again and shows the first page, where it stepped down unread pages before");
    loadCard();
}

// SELECT that switches auto-paging on goes to the end of the file
static void testTextAutoEnd()
{
    printf("a text viewer that starts auto-paging\n");

    startShield("A", 320, 240);
    loadCard();

    TextFileViewer *viewer = new TextFileViewer("/GAMES/ZORK.TXT");
    takeCalls();
    M1Shield.setScreen(viewer);
    const std::string opening = takeCalls();
    checkText(std::to_string(countOf(opening, " fillScreen ")), "1", "the viewer fills the screen once as it opens: the frame that says it is loading, then only the content and the footer");
    viewer->setAutoPagingEnabled(true);
    CHECK(holds(shown(viewer), "|Page 1/3  Auto"), "setAutoPagingEnabled() switches auto-paging on and stays on the page shown, as documented");
    viewer->setAutoPagingEnabled(false);
    press(FAKE_PIN_SELECT);
    checkText(hints(viewer), "Auto-paging on", "SELECT that switches it on says so in a notification of the UITexts wording");
    CHECK(viewer->isAutoPagingEnabled() && holds(shown(viewer), "|Page 3/3  Auto"), "SELECT that switches it on goes to the last page, where the file grows");
    fakeCard().find("/GAMES/ZORK.TXT")->bytes += "Line 61, new\n";
    press(FAKE_PIN_SELECT);
    press(FAKE_PIN_SELECT);
    CHECK(holds(shown(viewer), "Line 61, new"), "switched off and on again, it shows what the file gained");
    press(FAKE_PIN_SELECT);
    checkText(hints(viewer), "Auto-paging off", "and switched off, says that");
    checkText(std::string(viewer->isAutoPagingEnabled() ? "on " : "off ") + shown(viewer).substr(shown(viewer).rfind('|') + 1), "off Page 4/4", "SELECT that switches it off stays on the page, now the last of four");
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

    viewer->setTextSize(2);
    viewer->setTextSize(0);
    checkText(std::to_string(viewer->getTextSize()), "1", "a text size of 0 is taken as 1, as a console takes it");
    loadCard();
}

// Whether a viewer V reports its path, its lines and its size
template <typename V>
static auto reportsPath(int) -> decltype(std::declval<const V &>().getFilename(), true) { return std::is_same<decltype(std::declval<const V &>().getFilename()), const char *>::value; }
template <typename V>
static bool reportsPath(...) { return false; }
template <typename V>
static auto reportsLines(int) -> decltype(std::declval<const V &>().getTotalLines(), true) { return std::is_same<decltype(std::declval<const V &>().getTotalLines()), uint32_t>::value; }
template <typename V>
static bool reportsLines(...) { return false; }
template <typename V>
static auto reportsSize(int) -> decltype(std::declval<const V &>().getFileSize(), true) { return std::is_same<decltype(std::declval<const V &>().getFileSize()), uint32_t>::value; }
template <typename V>
static bool reportsSize(...) { return false; }

// The path, the lines and the size the two viewers report
static void testViewerReports()
{
    printf("the path, the lines and the size the viewers report\n");

    CHECK(reportsPath<TextFileViewer>(0) && reportsLines<TextFileViewer>(0) && reportsSize<TextFileViewer>(0), "a text viewer reports its path, its lines and its size");
    CHECK(reportsPath<BinaryFileViewer>(0) && reportsSize<BinaryFileViewer>(0), "a hex viewer its path and its size");

    startShield("A", 320, 240);
    loadCard();
    TextFileViewer *text = new TextFileViewer("/GAMES/ZORK.TXT");
    CHECK(text->getTotalLines() == 0 && text->getFileSize() == 0, "a text viewer that is not open has counted no lines and no bytes");
    M1Shield.setScreen(text);
    CHECK(text->getTotalLines() == 60 && text->getFileSize() == fakeCard().find("/GAMES/ZORK.TXT")->bytes.size(), "open, it has the lines and the bytes of the file it counted");
    checkText(text->getFilename(), "/GAMES/ZORK.TXT", "and the path it was given");

    BinaryFileViewer *hex = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    M1Shield.setScreen(hex);
    checkText(hex->getFilename(), "/GAMES/ARCADE/INVADERS.CMD", "a hex viewer has the path it was given");
    CHECK(hex->getFileSize() == 600, "and the size of its file");

    text = new TextFileViewer((const char *)nullptr);
    hex = new BinaryFileViewer((const char *)nullptr);
    checkText(std::string(text->getFilename()) + "|" + hex->getFilename(), "|", "a viewer whose path has no text, as one that found no memory, reports an empty path, not a null pointer");
    delete text;
    delete hex;
    loadCard();
}

// What resetHorizontalScroll() says of the view it brings back to the first column
static void testTextScrollReset()
{
    printf("a text viewer brought back to its first column\n");

    CHECK((std::is_same<decltype(std::declval<TextFileViewer &>().resetHorizontalScroll()), bool>::value), "resetHorizontalScroll() says whether the view is at the first column");

    startShield("A", 320, 240);
    loadCard();
    TextFileViewer *viewer = openText("/GAMES/ZORK.TXT");
    fakeCard().inserted = false;
    CHECK(viewer->resetHorizontalScroll(), "at the first column it returns true without reading the card");
    fakeCard().inserted = true;
    viewer->scrollRight();
    fakeCard().inserted = false;
    CHECK(!viewer->resetHorizontalScroll(), "off it, with the card pulled, it returns false");
    fakeCard().inserted = true;
    CHECK(viewer->resetHorizontalScroll() && !holds(shown(viewer), "Col "), "with the card back it returns true and the view is at the first column");
    viewer->scrollRight();
    fakeCard().inserted = false;
    viewer->resetHorizontalScroll();
    fakeCard().inserted = true;
    CHECK(viewer->scrollLeft() && !holds(shown(viewer), "Col "), "the one that failed left the view at its column: one step left brings it to the first column");
    loadCard();
}

// A text viewer on a page whose line 10 is wider than the panel
static void testViewerScroll()
{
    printf("a text viewer that scrolls sideways\n");

    startShield("A", 320, 240);
    loadCard();

    TextFileViewer *viewer = new TextFileViewer("/GAMES/ZORK.TXT");
    M1Shield.setScreen(viewer);
    takeCalls();

    CHECK(!viewer->scrollLeft(), "scrollLeft() at the first column does not move the view and returns false");
    CHECK(viewer->scrollRight(), "scrollRight() moves the view and returns true while a line of the page reaches beyond it");
    CHECK(viewer->scrollLeft(), "scrollLeft() off the first column moves the view back and returns true");
    CHECK(!viewer->scrollLeft(), "and returns false once that has brought it to the first column");

    unsigned steps = 0;
    while (steps < 100 && viewer->scrollRight())
    {
        steps++;
    }
    CHECK(steps > 1 && steps < 100, "scrollRight() returns false once the longest line of the page ends within the view");

    fakeCard().inserted = false;
    CHECK(!viewer->scrollLeft(), "scrollLeft() returns false when the page cannot be read from the card");
    fakeCard().inserted = true;
    CHECK(viewer->scrollLeft(), "and true once the card is back");
}

// The step of a sideways scroll, and the time from one check of a followed
// file to the next
static void testTextSteps()
{
    printf("a text viewer that scrolls by five columns and follows its file once a second\n");

    startShield("A", 320, 240);
    loadCard();

    // 318 pixels of content: 52 columns show whole behind the margin of 5
    fakeCard().addFile("/FITS.TXT", std::string(52, 'a') + "\n");
    TextFileViewer *viewer = openText("/FITS.TXT");
    CHECK(!viewer->scrollRight(), "a page whose longest line ends in the last whole column does not scroll right");

    fakeCard().addFile("/WIDE.TXT", std::string(62, 'a') + "\n");
    viewer = openText("/WIDE.TXT");
    CHECK(viewer->scrollRight() && holds(shown(viewer), "|Page 1/1  Col 6"), "a line 10 columns longer than the view scrolls right by five columns");
    CHECK(viewer->scrollRight() && holds(shown(viewer), "|Page 1/1  Col 11"), "and by five more, which bring its end into view");
    CHECK(!viewer->scrollRight() && holds(shown(viewer), "|Page 1/1  Col 11"), "and then no further");
    CHECK(viewer->scrollLeft() && holds(shown(viewer), "|Page 1/1  Col 6"), "scrollLeft() goes back by five columns");

    // Closed and opened again, it starts at the first column: the frame
    // open() draws before the file is loaded, and the page, both from column 0
    viewer->close();
    takeCalls();
    viewer->open();
    const std::string reopened = takeTexts();
    CHECK(!holds(reopened, "Col ") && !holds(shown(viewer), "Col ") && !viewer->scrollLeft(), "closed and opened again, a viewer scrolled to the right starts at the first column, from the first frame of the open on");

    viewer = openText("/GAMES/ZORK.TXT");
    viewer->setAutoPagingEnabled(true);
    fakeCard().find("/GAMES/ZORK.TXT")->bytes += "Line 61, new\n";
    idle(950);
    CHECK(!holds(shown(viewer), "Line 61, new"), "a followed file that grew is not checked before a second has passed since auto-paging was switched on");
    idle(50);
    CHECK(holds(shown(viewer), "Line 61, new"), "and is checked once it has: the last page shows the new line");
    fakeCard().find("/GAMES/ZORK.TXT")->bytes += "Line 62, newer\n";
    idle(950);
    CHECK(!holds(shown(viewer), "Line 62, newer"), "the next check is not due before a second has passed since that one ended");
    idle(50);
    CHECK(holds(shown(viewer), "Line 62, newer"), "and is made once it has");
    loadCard();
}

// A text size whose line does not fit above a status row of its own height
static void testTextLargeSize()
{
    printf("a text viewer whose line does not fit above the status row\n");

    // 52 pixels of content: a line of size 4 is 32 high and leaves 20, less
    // than a row of 32 for the status line and more than its 8
    startShield("A", 128, 64, true);
    loadCard();
    TextFileViewer *viewer = openText("/GAMES/ZORK.TXT");
    viewer->setTextSize(4);
    takeCalls();
    viewer->refresh();
    std::string calls = takeCalls();
    CHECK(holds(calls, "A print \"Line \""), "at size 4 on 128x64 the page shows its line");
    CHECK(holds(calls, "A setCursor 6 54\nA print \"1/60 >\""), "and under it the status line, in a row of 8 pixels at the bottom of the content");
    checkText(std::to_string(viewer->getTotalPages()), "60", "a page holds one line, as before");

    // A line of size 6 is 48 high: with a row of 8 under it the area would
    // need 56, so the line has the whole area and there is no status line
    viewer->setTextSize(6);
    takeCalls();
    viewer->refresh();
    calls = takeCalls();
    CHECK(holds(calls, "A print \"Lin\"") && !holds(calls, "1/60"), "at size 6 the line takes the whole area, without a status line");

    // 114 pixels of content: a line of size 8 is 64 high and leaves 50
    startShield("A", 320, 170);
    loadCard();
    viewer = openText("/GAMES/ZORK.TXT");
    viewer->setTextSize(8);
    CHECK(holds(shown(viewer), "|Line 1|>|Page 1/60|"), "at size 8 on 320x170 the page shows its line, and the status line under it");
}

// A text viewer on a 1-bit panel, with colors that light the same pixels as
// its background
static void testTextMonoColors()
{
    printf("a text viewer on a 1-bit panel and colors that come out alike\n");

    startShield("A", 128, 64, true);
    loadCard();
    TextFileViewer *viewer = openText("/GAMES/ZORK.TXT");
    takeCalls();
    viewer->refresh();
    std::string calls = takeCalls();
    CHECK(holds(calls, "A fillRect 1 10 126 52 0000\n") && holds(calls, "A setTextColor 0001\nA setTextSize 1\nA setCursor 6 10\nA print \"Line 1 of the story\""),
          "with the default colors the text lights its pixels on a dark background");

    viewer->setBackgroundColor(0x4208);
    takeCalls();
    viewer->refresh();
    calls = takeCalls();
    CHECK(holds(calls, "A fillRect 1 10 126 52 0001\n"), "a dark gray background lights every pixel of the content on a 1-bit panel");
    CHECK(holds(calls, "A setTextColor 0000\nA setTextSize 1\nA setCursor 6 10\nA print \"Line 1 of the story\""),
          "the white text, which would light them as well, leaves its pixels dark on it");
    CHECK(holds(calls, "A setTextColor 0000\nA setTextSize 1\nA setCursor 6 54\nA print \"1/12\""), "so does the gray status line");
    CHECK(!holds(calls.substr(calls.find("A fillRect 1 10 126 52 0001\n")), "A setTextColor 0001"), "and nothing in the content is drawn lit on the lit background");

    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_RIGHT);
    takeCalls();
    viewer->refresh();
    CHECK(holds(takeCalls(), "A setTextColor 0000\nA setTextSize 1\nA setCursor 0 10\nA print \"<\""), "the marks of text to the left are dark as well");

    viewer->setTextColor(0x0000);
    takeCalls();
    viewer->refresh();
    CHECK(holds(takeCalls(), "A setTextColor 0000\nA setTextSize 1\nA setCursor 6 10\nA print \"6 of the story\""), "black text, which reads on that background, is drawn as it is");
    viewer->setBackgroundColor(0x0000);
    takeCalls();
    viewer->refresh();
    calls = takeCalls();
    CHECK(holds(calls, "A setTextColor 0001\nA setTextSize 1\nA setCursor 6 10\nA print \"6 of the story\""), "on a black background it is drawn lit, where it would vanish");
    CHECK(holds(calls, "A setTextColor 0001\nA setTextSize 1\nA setCursor 6 54\nA print \"2/12"), "while the gray status line lights its pixels as always");

    startShield("A", 320, 240);
    loadCard();
    viewer = openText("/GAMES/ZORK.TXT");
    viewer->setBackgroundColor(0x4208);
    takeCalls();
    viewer->refresh();
    calls = takeCalls();
    CHECK(holds(calls, "A setTextColor FFFF\nA setTextSize 1\nA setCursor 6 36\nA print \"Line 1 of the story\"") && holds(calls, "A setTextColor 7BEF\n"),
          "a color panel draws the text and the status line in their colors on that background");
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

// A followed file whose last page cannot be loaded, as one that needs more
// than 4096 bytes on a panel of 800x480, is said once however often the file
// grows, and a card pulled while it is shown is still said
static void testTextFollowPageFails()
{
    printf("a followed text file whose last page cannot be loaded\n");

    startShield("A", 800, 480);
    loadCard();
    fakeCard().addFile("/GROW.TXT", numberedLines(10, "\n"));
    static KeptLines &log = *new KeptLines; // The screens keep a reference to it
    TextFileViewer *viewer = new TextFileViewer("/GROW.TXT");
    viewer->setLogger(log);
    M1Shield.setScreen(viewer);
    viewer->setAutoPagingEnabled(true);
    idle(1500);
    log.lines.clear();

    fakeCard().find("/GROW.TXT")->bytes += numberedLines(30, "\n");
    idle(1000);
    takeCalls();
    viewer->refresh();
    CHECK(holds(takeTexts(), "Out of memory"), "a followed file whose last page grows past 4096 bytes shows Out of memory");
    checkText(log.lines,
              "0 TextFileViewer[GROW.TXT]: _showProblem(): '/GROW.TXT' is not shown\n"
              "2 ContentScreen[GROW.TXT]: _setErrorState(): 'Out of memory' is shown in place of the content\n",
              "and logs it once");
    log.lines.clear();
    takeCalls();
    for (unsigned growth = 0; growth < 4; growth++)
    {
        fakeCard().find("/GROW.TXT")->bytes += "More\n";
        idle(1000);
    }
    CHECK(log.lines.empty(), "four more growths whose page still cannot be loaded log nothing");
    CHECK(takeCalls().empty(), "and draw nothing");

    fakeCard().inserted = false;
    idle(1000);
    takeCalls();
    viewer->refresh();
    CHECK(holds(takeTexts(), "No SD card"), "a card pulled while the page cannot be loaded is still said in place of it");

    log.mute();
    M1Shield.setScreen(new BlankScreen());
    loadCard();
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

// The first frame of a viewer, while it reads the card, names no button
static void testViewerLoadingHints()
{
    printf("the file viewers while they read the card as they open\n");

    startShield("A", 320, 240);
    loadCard();

    TextFileViewer *text = new TextFileViewer("/GAMES/ZORK.TXT");
    text->setBackScreen([](void *) -> Screen * { return nullptr; });
    takeCalls();
    M1Shield.setScreen(text);
    checkText(firstFrameTextsOf(FOOTER_TOP, 240), "", "the first frame of a text viewer, which says Loading..., names no button: none is read while the file is counted");
    checkText(hints(text), "[M] Back|[^v] Page|[<>] Scroll|[S] Auto", "once the page is shown the footer names the buttons");

    BinaryFileViewer *hex = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    hex->setBackScreen([](void *) -> Screen * { return nullptr; });
    takeCalls();
    M1Shield.setScreen(hex);
    checkText(firstFrameTextsOf(FOOTER_TOP, 240), "", "nor does that of a hex viewer, while the page is read");
    checkText(hints(hex), "[M] Back|[^v] Page|[<>] Ends", "and once the page is shown its footer names the buttons");

    fakeCard().inserted = false;
    text = new TextFileViewer("/GAMES/ZORK.TXT");
    M1Shield.setScreen(text);
    checkText(hints(text), "[^v] Retry|[S] Auto", "a text viewer that could not count its file names the buttons that read the card again");
    hex = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    M1Shield.setScreen(hex);
    checkText(hints(hex), "[^v] Page|[<>] Ends|[S] Retry", "and so does a hex viewer that could not read its page");
    loadCard();
}

// The rows of a hex viewer
static void testHexRows()
{
    printf("the rows of a hex viewer\n");

    startShield("A", 320, 240);
    loadCard();

    BinaryFileViewer *viewer = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    takeCalls();
    M1Shield.setScreen(viewer);
    const std::string opening = takeTexts();
    CHECK(holds(opening, "|Loading...|"), "the first frame says that the file is being read, as the text viewer's does");
    checkText(opening.substr(opening.rfind("|00000000: ")).substr(0, 11), "|00000000: ", "and the first page follows it");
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

// refreshFile() of a hex viewer: the file read again, its size and layout with it
static void testHexRefresh()
{
    printf("a hex viewer that reads its file again\n");

    startShield("A", 320, 240);
    loadCard();
    const std::string bytes = fakeCard().find("/GAMES/ARCADE/INVADERS.CMD")->bytes;

    fakeCard().inserted = false;
    BinaryFileViewer *viewer = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    M1Shield.setScreen(viewer);
    CHECK(!viewer->refreshFile() && holds(shown(viewer), "|No SD card"), "refreshFile() without a card returns false, and the reason stays");
    fakeCard().inserted = true;
    CHECK(viewer->refreshFile() && holds(shown(viewer), "|Page 1/4  00000000-00000097 of 00000258"), "once the card is in it reads the file that never opened, and shows its first page");

    viewer->goToPage(2);
    fakeCard().find("/GAMES/ARCADE/INVADERS.CMD")->bytes = bytes + std::string(300, 'x');
    CHECK(viewer->refreshFile() && holds(shown(viewer), "|Page 3/6  00000130-000001C7 of 00000384"), "a file that grew is read with its new size, at the offset the viewer was at");

    viewer->goToLastPage();
    fakeCard().find("/GAMES/ARCADE/INVADERS.CMD")->bytes = bytes.substr(0, 100);
    CHECK(viewer->refreshFile() && holds(shown(viewer), "|Page 1/1  00000000-00000063 of 00000064"), "a file that is now shorter than that offset shows its last page");
    CHECK(viewer->getCurrentOffset() == 0 && viewer->getTotalPages() == 1, "and the offset and the pages are those of the file as it is");

    fakeCard().find("/GAMES/ARCADE/INVADERS.CMD")->bytes = bytes;
    viewer->refreshFile();
    viewer->goToLastPage();
    fakeCard().find("/GAMES/ARCADE/INVADERS.CMD")->bytes = bytes.substr(0, 100);
    CHECK(viewer->previousPage() && holds(shown(viewer), "|Page 1/1  00000000-00000063 of 00000064"),
          "a page turn that reaches past the end of a file that has become shorter reads its new size and shows its last page");
    CHECK(!holds(shown(viewer), "Cannot read file") && viewer->getCurrentOffset() == 0 && viewer->getTotalPages() == 1, "it is no read error, and the offset and the pages are those of the file as it is");

    // A file cut to exactly the offset of the page turned to: the seek to its
    // end succeeds and reads nothing, which is past the end all the same
    fakeCard().find("/GAMES/ARCADE/INVADERS.CMD")->bytes = bytes;
    viewer->refreshFile();
    viewer->goToPage(1);
    fakeCard().find("/GAMES/ARCADE/INVADERS.CMD")->bytes = bytes.substr(0, 304);
    press(FAKE_PIN_DOWN);
    CHECK(holds(shown(viewer), "|Page 2/2  00000098-0000012F of 00000130") && viewer->getTotalPages() == 2,
          "a page turn to the offset a shorter file now ends at shows its last page, not an empty page 3 of 4");

    fakeCard().find("/GAMES/ARCADE/INVADERS.CMD")->bytes = bytes;
    viewer->refreshFile();
    fakeCard().find("/GAMES/ARCADE/INVADERS.CMD")->bytes = bytes.substr(0, 304);
    CHECK(viewer->goToPage(2) && holds(shown(viewer), "|Page 2/2  00000098-0000012F of 00000130"), "and so does goToPage() to that offset");

    fakeCard().find("/GAMES/ARCADE/INVADERS.CMD")->bytes = bytes;
    viewer->refreshFile();
    viewer->goToPage(1);
    fakeCard().find("/GAMES/ARCADE/INVADERS.CMD")->bytes = "";
    press(FAKE_PIN_LEFT);
    CHECK(holds(shown(viewer), "|File is empty") && viewer->getFileSize() == 0, "a turn to the first page of a file emptied meanwhile says that it is empty");
    checkText(hints(viewer), "[S] Retry", "and names SELECT, which reads it again");
    loadCard();
}

// SELECT in a hex viewer: the file read again while an error or an empty file
// is shown, as SELECT reads the card again in the browser
static void testHexSelectRetry()
{
    printf("a hex viewer and SELECT\n");

    startShield("A", 320, 240);
    loadCard();

    fakeCard().inserted = false;
    BinaryFileViewer *viewer = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    viewer->setBackScreen([](void *) -> Screen * { return nullptr; });
    M1Shield.setScreen(viewer);
    CHECK(holds(shown(viewer), "|No SD card"), "a hex viewer opened without a card says so in place of the page");
    checkText(hints(viewer), "[M] Back|[^v] Page|[<>] Ends|[S] Retry", "its footer names SELECT, which reads the file again, beside the directions, which do so as well");
    fakeCard().inserted = true;
    press(FAKE_PIN_SELECT);
    CHECK(holds(shown(viewer), "|Page 1/4  00000000-00000097 of 00000258"), "SELECT reads the file once the card is in, and shows its first page");
    checkText(hints(viewer), "[M] Back|[^v] Page|[<>] Ends", "with the page shown the footer no longer names SELECT");

    press(FAKE_PIN_DOWN);
    takeCalls();
    const size_t opened = fakeCard().handles.size();
    press(FAKE_PIN_SELECT);
    CHECK(takeCalls().empty() && fakeCard().handles.size() == opened, "with a page shown SELECT reads nothing and draws nothing");

    fakeCard().inserted = false;
    press(FAKE_PIN_DOWN);
    fakeCard().inserted = true;
    press(FAKE_PIN_SELECT);
    CHECK(holds(shown(viewer), "|Page 2/4  "), "after a turn that failed, SELECT reads the page the viewer stayed on");

    fakeCard().addFile("/EMPTY.BIN", "");
    viewer = new BinaryFileViewer("/EMPTY.BIN");
    M1Shield.setScreen(viewer);
    CHECK(holds(shown(viewer), "|File is empty"), "an empty file says that it is empty");
    checkText(hints(viewer), "[S] Retry", "and its footer names SELECT, the one button that reads it again");
    fakeCard().find("/EMPTY.BIN")->bytes = std::string(20, 'A');
    press(FAKE_PIN_SELECT);
    CHECK(holds(shown(viewer), "|00000000: |41 41 41 41 41 41 41 41 | AAAAAAAA|"), "SELECT reads the file that has grown since, and shows its bytes");
    checkText(hints(viewer), "", "a file of one page has no hint");

    fakeCard().inserted = false;
    viewer = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    M1Shield.setScreen(viewer);
    fakeCard().inserted = true;
    M1Shield.activateJoystick();
    press(FAKE_PIN_JOYSTICK_BUTTON);
    M1Shield.deactivateJoystick();
    CHECK(holds(shown(viewer), "|Page 1/4  "), "the press of the stick reads the file again, as SELECT does");

    // On a panel 240 pixels wide the four compact hints of the error state
    // would touch at their distances; each fits a quarter of the footer, so
    // they take equal slots of 60 pixels and stand apart
    startShield("A", 240, 240);
    fakeCard().inserted = false;
    viewer = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    viewer->setBackScreen([](void *) -> Screen * { return nullptr; });
    M1Shield.setScreen(viewer);
    checkText(hints(viewer), "[M]Back|[^v]Page|[<>]Ends|[S]Retry", "on 240 pixels the footer of the error state names the four hints in their compact form");
    takeCalls();
    viewer->refresh();
    checkText(footerStarts(), "9,66,126,186", "each in a slot of 60 pixels, 15 and 12 pixels apart, where at their distances the last three would touch");
    fakeCard().inserted = true;
    loadCard();
}

// The text size of a hex viewer: its pages laid out by hexViewLayout() for the
// cell of that size, its rows drawn at it and its status line at size 1
static void testHexTextSize()
{
    printf("a hex viewer at another text size\n");

    startShield("A", 480, 320);
    loadCard();
    const uint16_t width = contentWidthOf(480), height = contentHeightOf(480, 320);

    BinaryFileViewer *viewer = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    checkText(std::to_string(viewer->getTextSize()), "1", "a new hex viewer draws at text size 1");
    viewer->setTextSize(3);
    checkText(std::to_string(viewer->getTextSize()), "3", "one that is not open takes another size");
    M1Shield.setScreen(viewer);
    HexViewLayout layout = hexViewLayout(width, height, 18, 24, 600);
    checkText(std::to_string(viewer->getTotalPages()), std::to_string(pageCount(600, (uint16_t)(layout.rowsPerPage * layout.bytesPerRow))),
              "and lays its pages out for it as it opens: as hexViewLayout() does for a cell of 18x24");

    bool laidOut = true;
    for (uint8_t size = 1; size <= 3; size++)
    {
        viewer->setTextSize(size);
        layout = hexViewLayout(width, height, (uint8_t)uiCharWidth(size), (uint8_t)uiCharHeight(size), 600);
        const uint16_t pageBytes = (uint16_t)(layout.rowsPerPage * layout.bytesPerRow);
        if (viewer->getTotalPages() != pageCount(600, pageBytes) || !viewer->nextPage() || viewer->getCurrentOffset() != pageBytes)
        {
            laidOut = false;
        }
        viewer->goToPage(0);
    }
    CHECK(laidOut, "at sizes 1 to 3 an open viewer lays its pages out again: a page has the rows and bytes of hexViewLayout() for the cell of the size, and a turn advances by them");

    viewer->setTextSize(2);
    takeCalls();
    viewer->refresh();
    const std::string calls = takeCalls();
    CHECK(holds(calls, "A setTextSize 2\nA setCursor 3 38\nA print \"0000: \"") && holds(calls, "A setTextSize 2\nA setCursor 75 38\nA print \"00 01 02 03 04 05 06 07 \""),
          "at size 2 a row is drawn at size 2, the bytes 6 characters of 12 pixels behind the address");
    CHECK(holds(calls, "A setCursor 3 54\nA print \"0008: \""), "and the next row 16 pixels lower");
    CHECK(holds(calls, "A setTextSize 1\nA setCursor 3 262\nA print \"Page 1/6"), "the status line stays at size 1, in the row behind the 14 rows of a page");

    viewer->setTextSize(0);
    checkText(std::to_string(viewer->getTextSize()), "1", "a text size of 0 is taken as 1, as the text viewer takes it");
    takeCalls();
    viewer->refresh();
    CHECK(holds(takeTextsOf(0, 288), "|Page 1/2  00000000-000001CF of 00000258"), "and the page is that of size 1 again, above the footer at 288");
    viewer->setTextSize(200);
    checkText(std::to_string(viewer->getTextSize()), "31", "a size above 31 is taken as 31, the largest whose cell of 186x248 pixels hexViewLayout() can take");
    loadCard();
}

// The stick of a sketch that activated it, pushed to two readings and back to
// the center: the direction is sent as it enters it
static void pushStick(int x, int y)
{
    FakeBoard &board = fakeBoard();
    board.analogInput[FAKE_PIN_JOYSTICK_X] = x;
    board.analogInput[FAKE_PIN_JOYSTICK_Y] = y;
    M1Shield.loop();
    board.analogInput[FAKE_PIN_JOYSTICK_X] = 512;
    board.analogInput[FAKE_PIN_JOYSTICK_Y] = 512;
    idle(100);
}

// A stick that is pushed sideways and drifts up or down on the way
static void testStickDiagonal()
{
    printf("the viewers and a diagonal of the stick\n");

    startShield("A", 320, 240);
    loadCard();
    M1Shield.activateJoystick();

    std::string text;
    for (unsigned line = 1; line <= 30; line++)
    {
        text += "Line " + std::to_string(line) + " " + std::string(60, '-') + "\n";
    }
    fakeCard().addFile("/WIDE.TXT", text);
    TextFileViewer *viewer = openText("/WIDE.TXT");
    press(FAKE_PIN_DOWN);
    pushStick(1023, 300);
    CHECK(holds(shown(viewer), "|Page 2/2  Col 6"), "a text viewer scrolls for the stick pushed right that drifts up: it is further out to the right");
    pushStick(700, 0);
    CHECK(holds(shown(viewer), "|Page 1/2") && !holds(shown(viewer), "Col "), "and turns back a page, from its first column, for one pushed up that drifts right");

    BinaryFileViewer *hex = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    M1Shield.setScreen(hex);
    press(FAKE_PIN_DOWN);
    pushStick(1023, 300);
    CHECK(holds(shown(hex), "|Page 4/4  "), "a hex viewer goes to the last page for the stick pushed right that drifts up");
    pushStick(0, 700);
    CHECK(holds(shown(hex), "|Page 1/4  "), "and to the first page for one pushed left that drifts down");

    M1Shield.deactivateJoystick();
    loadCard();
}

// Times the card was asked for itself, below the file system, as
// SDCard.getStatus() does, and what it answers then: as the card in the
// slot, as a card that is in the slot and answers whatever SD.begin() makes
// of it, or as one that answers the first command and gives up later
static unsigned cardProbes = 0;
static uint8_t probeSlot(uint8_t chipSelectPin)
{
    cardProbes++;
    return fakeCardAnswer(chipSelectPin);
}
static uint8_t probeAnsweringCard(uint8_t chipSelectPin)
{
    (void)chipSelectPin;
    cardProbes++;
    return 0;
}
static uint8_t probeGivingUpCard(uint8_t chipSelectPin)
{
    (void)chipSelectPin;
    cardProbes++;
    return 0x08; // SD_CARD_ERROR_ACMD41 of the SD library: the card does not leave its idle state
}

// What the file screens log of a file or a folder they cannot show
static void testFileLogs()
{
    printf("the file screens and the lines they log\n");

    startShield("A", 320, 240);
    loadCard();
    static KeptLines &log = *new KeptLines; // The screens keep a reference to it
    sd2CardAnswer() = probeSlot;
    cardProbes = 0;

    fakeCard().inserted = false;
    TextFileViewer *text = new TextFileViewer("/GAMES/ZORK.TXT");
    text->setLogger(log);
    M1Shield.setScreen(text);
    checkText(shown(text), "ZORK.TXT|No SD card", "a text viewer without a card shows the text it always did");
    CHECK(holds(log.lines, "0 TextFileViewer[ZORK.TXT]: _showProblem(): '/GAMES/ZORK.TXT' is not shown\n"), "and logs the path of its file at debug");

    log.lines.clear();
    fakeCard().inserted = true;
    text = new TextFileViewer("/GAMES/ZORK.TXT");
    text->setLogger(log);
    M1Shield.setScreen(text);
    text->setAutoPagingEnabled(true);
    idle(1500);
    fakeCard().inserted = false;
    idle(5000);
    checkText(std::to_string(countOf(log.lines, "'/GAMES/ZORK.TXT' is not shown")), "1", "auto-paging that finds the card pulled logs the path once, not with every check");

    log.lines.clear();
    cardProbes = 0;
    BinaryFileViewer *hex = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    hex->setLogger(log);
    M1Shield.setScreen(hex);
    CHECK(holds(shown(hex), "|No SD card"), "a hex viewer without a card shows the text it always did");
    CHECK(holds(log.lines, "0 BinaryFileViewer[INVADERS.CMD]: _showCurrentPage(): '/GAMES/ARCADE/INVADERS.CMD' is not shown\n"), "and logs the path of its file at debug");
    checkText(std::to_string(cardProbes), "1", "with nothing mounted since the card was pulled, it asked the card once what it is, in place of a mount, and logs no line of its status: the message names it");

    log.lines.clear();
    text = new TextFileViewer((const char *)nullptr);
    text->setLogger(log);
    M1Shield.setScreen(text);
    CHECK(holds(log.lines, "0 TextFileViewer[Text File Viewer]: _showProblem(): '' is not shown\n"), "a text viewer given no path logs an empty path at debug, not a null pointer");
    log.lines.clear();
    hex = new BinaryFileViewer((const char *)nullptr);
    hex->setLogger(log);
    M1Shield.setScreen(hex);
    CHECK(holds(log.lines, "0 BinaryFileViewer[Binary File Viewer]: _showCurrentPage(): '' is not shown\n"), "so does a hex viewer");
    checkText(std::to_string(cardProbes), "1", "a viewer given no path has no file to open and does not ask the card");

    log.lines.clear();
    cardProbes = 0;
    FileBrowser *browser = new FileBrowser("/GAMES", "", true);
    browser->setLogger(log);
    M1Shield.setScreen(browser);
    CHECK(holds(log.lines, "'/GAMES' is not listed") && cardProbes == 1, "a browser without a card logs the folder, and asks the card what it is once on opening, in place of a mount");
    press(FAKE_PIN_SELECT);
    CHECK(!holds(log.lines, "SD card status") && cardProbes == 2, "SELECT that finds no card again asks the card once more, and logs no line of its status: the message names it");
    checkText(shown(browser), "File Browser|No SD card", "and the display says what it always did");

    log.setMinimumLevel(ILogger::LOGGER_LEVEL_INFO);
    press(FAKE_PIN_SELECT);
    log.setMinimumLevel(ILogger::LOGGER_LEVEL_DEBUG);
    log.mute();
    press(FAKE_PIN_SELECT);
    log.unmute();
    checkText(std::to_string(cardProbes), "4", "with a logger that drops debug lines, or is muted, the card is asked once a press as well");

    log.lines.clear();
    fakeCard().inserted = true;
    fakeCard().addFile("/EMPTY.TXT", "");
    text = new TextFileViewer("/EMPTY.TXT");
    text->setLogger(log);
    M1Shield.setScreen(text);
    CHECK(holds(log.lines, "0 TextFileViewer[EMPTY.TXT]: _showProblem(): '/EMPTY.TXT' is not shown\n") && holds(log.lines, "'File is empty' is shown in place of the content"),
          "an empty file logs its path at debug beside the warning, as every message in place of the text does");
    fakeCard().find("/EMPTY.TXT")->bytes = "Now it has a line\n";
    text->refreshFile();
    fakeCard().find("/EMPTY.TXT")->bytes = "";
    log.lines.clear();
    text->refreshFile();
    CHECK(holds(log.lines, "0 TextFileViewer[EMPTY.TXT]: _showProblem(): '/EMPTY.TXT' is not shown\n"), "so does a file that has become empty when refreshFile() reads it again");

    sd2CardAnswer() = nullptr;
    browser = new FileBrowser("/GAMES", "ZORK.TXT");
    browser->setLogger(log);
    M1Shield.setScreen(browser);
    log.lines.clear();
    fakeCard().failReads = true;
    press(FAKE_PIN_SELECT);
    fakeCard().failReads = false;
    CHECK(holds(log.lines, "0 TextFileViewer[ZORK.TXT]: _showProblem(): '/GAMES/ZORK.TXT' is not shown\n"), "a file the browser opens logs to the logger of the browser");

    static KeptLines &shieldLog = *new KeptLines; // M1Shield keeps a reference to it
    M1Shield.setLogger(shieldLog);
    fakeCard().inserted = false;
    M1Shield.isSDCardInserted();
    fakeCard().inserted = true;
    M1Shield.isSDCardInserted();
    shieldLog.mute();
    checkText(shieldLog.lines, "0 M1Shield: isSDCardInserted(): cannot mount the SD card\n0 M1Shield: isSDCardInserted(): the SD card is mounted\n",
              "M1Shield names the SD card in its mount lines, as the other classes do");

    log.mute();
    loadCard();
}

// The viewers with nothing mounted ask the card what it is, in place of a
// mount, as a file browser does: an empty slot costs its time-out once, a
// card that answers and has no FAT volume or that gives up is named, and a
// good card put in after one that could not be mounted is read without a
// reset
static void testViewerCardStates()
{
    printf("the file viewers ask the card what it is\n");

    startShield("A", 320, 240);
    loadCard();
    sd2CardAnswer() = probeSlot;

    fakeCard().inserted = false;
    SDCard.remount();
    cardProbes = 0;
    unsigned begins = fakeCard().begins;
    unsigned long started = millis();
    TextFileViewer *text = openText("/GAMES/ZORK.TXT");
    checkText(shown(text), "ZORK.TXT|No SD card", "a text viewer on an empty slot says that there is no card");
    checkText(std::to_string(cardProbes) + " " + std::to_string(fakeCard().begins - begins), "1 0", "it asked the card once, in place of a mount, and SD.begin() was not called");
    CHECK(millis() - started >= 2000 && millis() - started < 4000, "so the empty slot cost its time-out once");

    sd2CardAnswer() = probeAnsweringCard;
    press(FAKE_PIN_DOWN);
    checkText(shown(text), "ZORK.TXT|Card not FAT16/32", "a card that answers and that SD.begin() cannot mount has no FAT volume, as an exFAT card");
    sd2CardAnswer() = probeGivingUpCard;
    press(FAKE_PIN_UP);
    checkText(shown(text), "ZORK.TXT|SD card not working", "a card that gives up in its initialisation does not work");

    // A good card after a blank one: the SD library still holds a block of
    // the blank card, and every mount fails until the question empties it
    sd2CardAnswer() = probeSlot;
    fakeCard().inserted = true;
    fakeCard().staleBlock = true;
    press(FAKE_PIN_DOWN);
    CHECK(holds(shown(text), "Line 1 of the story") && !fakeCard().staleBlock, "DOWN reads a good card put in after a blank one, without a reset");

    cardProbes = 0;
    text = openText("/GAMES/ZORK.TXT");
    checkText(std::to_string(cardProbes), "0", "with a mount remembered the card is not asked");

    fakeCard().inserted = false;
    SDCard.remount();
    cardProbes = 0;
    begins = fakeCard().begins;
    BinaryFileViewer *hex = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    M1Shield.setScreen(hex);
    CHECK(holds(shown(hex), "|No SD card"), "a hex viewer on an empty slot says that there is no card");
    checkText(std::to_string(cardProbes) + " " + std::to_string(fakeCard().begins - begins), "1 0", "it asked the card once, in place of a mount, and SD.begin() was not called");
    CHECK(!hex->isFileOpen(), "and its file is not open");

    sd2CardAnswer() = probeAnsweringCard;
    press(FAKE_PIN_SELECT);
    CHECK(holds(shown(hex), "|Card not FAT16/32"), "SELECT names a card without a FAT volume");
    sd2CardAnswer() = probeGivingUpCard;
    press(FAKE_PIN_SELECT);
    CHECK(holds(shown(hex), "|SD card not working"), "and a card that does not work");

    sd2CardAnswer() = probeSlot;
    fakeCard().inserted = true;
    fakeCard().staleBlock = true;
    press(FAKE_PIN_SELECT);
    CHECK(holds(shown(hex), "|Page 1/4  ") && !fakeCard().staleBlock && hex->isFileOpen(), "SELECT reads a good card put in after a blank one, without a reset");
    loadCard();
}

// What a file browser logs of a path it refuses: a root or a path given to
// its constructor, which go to the logger of M1Shield, and a folder it does
// not enter, which goes to its own
static void testRefusedPathLogs()
{
    printf("the paths a file browser refuses, in the log\n");

    startShield("A", 320, 240);
    loadCard();
    static KeptLines &log = *new KeptLines; // M1Shield and the screens keep a reference to it
    M1Shield.setLogger(log);
    const std::string longPath = "/" + std::string(130, 'X');

    FileBrowser *browser = new FileBrowser("/A/../B", "", true);
    checkText(log.lines, "3 FileBrowser[File Browser]: FileBrowser(): '/A/../B' cannot be a root folder; nothing is listed\n",
              "a root a restricted browser refuses is an error line that names it, on the logger of M1Shield");
    delete browser;
    log.lines.clear();
    browser = new FileBrowser((const char *)nullptr, nullptr, true);
    checkText(log.lines, "3 FileBrowser[File Browser]: FileBrowser(): '' cannot be a root folder; nothing is listed\n", "a root without text is named as an empty one, not as a null pointer");
    delete browser;

    log.lines.clear();
    browser = new FileBrowser(longPath.c_str());
    checkText(log.lines, "2 FileBrowser[File Browser]: FileBrowser(): '" + longPath + "' is too long; the browser starts at /\n",
              "a path too long for an unrestricted browser is a warning that names it, and where the browser starts instead");
    delete browser;
    log.lines.clear();
    browser = new FileBrowser((const char *)nullptr);
    delete browser;
    browser = new FileBrowser("/GAMES/../DOCS");
    delete browser;
    checkText(log.lines, "", "a path without text, which stands for the top of the card, and one whose .. is resolved log nothing");

    browser = new FileBrowser("/GAMES");
    browser->setLogger(log);
    M1Shield.setScreen(browser);
    log.lines.clear();
    CHECK(!browser->navigateToDirectory("/NOPE") && holds(log.lines, "0 FileBrowser[File Browser]: _navigateToDirectory(): '/NOPE' is not entered\n"),
          "a folder the card does not have is a debug line that names it, on the logger of the browser");
    CHECK(holds(log.lines, "is not entered\n1 ContentScreen[File Browser]: notify(): "), "in front of the line of the notification that gives the reason");
    log.lines.clear();
    CHECK(!browser->navigateToDirectory(longPath.c_str()) && holds(log.lines, ("0 FileBrowser[File Browser]: _navigateToDirectory(): '" + longPath + "' is not entered\n").c_str()),
          "so is a path too long to represent, as it was asked for");

    browser = new FileBrowser("/GAMES", "", true);
    browser->setLogger(log);
    M1Shield.setScreen(browser);
    log.lines.clear();
    CHECK(!browser->navigateToDirectory("/") && holds(log.lines, "0 FileBrowser[File Browser]: _navigateToDirectory(): '/' is not entered\n"),
          "and so is a folder outside the root of a restricted browser");
    log.lines.clear();
    CHECK(browser->navigateToDirectory("ARCADE") && !holds(log.lines, "is not entered"), "a folder that is entered logs no such line");

    log.mute();
    M1Shield.setScreen(new BlankScreen());
    loadCard();
}

// A text viewer whose page needs more memory than it may take, as on a panel
// of 800x480, logs why only while 800 bytes lie between the heap and the stack
static void testNoMemoryLines()
{
    printf("a text viewer without memory for its page, short of stack\n");

    startShield("A", 800, 480);
    loadCard();
    fakeCard().addFile("/BIG.TXT", numberedLines(100, "\n"));
    static KeptLines &log = *new KeptLines; // The screens keep a reference to it

    fakeHeapStackGap() = 799;
    TextFileViewer *viewer = new TextFileViewer("/BIG.TXT");
    viewer->setLogger(log);
    M1Shield.setScreen(viewer);
    CHECK(holds(takeTexts(), "Out of memory"), "below 800 bytes of stack it shows 'Out of memory'");
    checkText(log.lines, "", "and logs neither the path nor the error state");

    log.lines.clear();
    fakeHeapStackGap() = 8192;
    viewer = new TextFileViewer("/BIG.TXT");
    viewer->setLogger(log);
    M1Shield.setScreen(viewer);
    checkText(log.lines,
              "0 TextFileViewer[BIG.TXT]: _showProblem(): '/BIG.TXT' is not shown\n"
              "2 ContentScreen[BIG.TXT]: _setErrorState(): 'Out of memory' is shown in place of the content\n",
              "with the stack for them it logs both");

    log.mute();
    loadCard();
}

// The texts printed on display A since the calls were last taken whose
// cursor was set on a row from fromY on, each as "y text", with "|" between
// them; every call is forgotten
static std::string linesFrom(int fromY)
{
    std::string texts;
    int x = 0, y = -1;
    for (const std::string &call : gfxCalls())
    {
        const size_t quote = call.find(" print \"");
        if (call.empty() || call[0] != 'A' || sscanf(call.c_str() + 1, " setCursor %d %d", &x, &y) == 2)
        {
            continue;
        }
        if (quote != std::string::npos && y >= fromY)
        {
            texts += (texts.empty() ? "" : "|") + std::to_string(y) + " " + printedText(call, quote);
        }
    }
    gfxCalls().clear();
    return texts;
}

// The hints that leave an error state, on a display without a footer: whole
// hints, on a second centred line where the first holds not all of them and
// the content area has room, and dropped least help first where it has none
static void testSmallErrorHints()
{
    printf("the hints under an error on a display without a footer\n");

    static const struct
    {
        uint16_t width;
        uint16_t height;
        bool monochrome;
        int line;              // Row of the line under the message
        const char *hex;       // Hex viewer with a back screen: back, page, ends and retry
        const char *hexAlone;  // The same without a back screen
        const char *text;      // Text viewer that could not count its file: back, reread and auto
        const char *textPage;  // Text viewer scrolled sideways whose page could not be read: back, page, scroll and auto
    } PANELS[] = {
        {128, 64, true, 42, "42 [M]Back [^v]Page|52 [<>]Ends [S]Retry", "42 [^v]Page [<>]Ends|52 [S]Retry",
         "42 [M]Back [^v]Retry|52 [S]Auto", "42 [M]Back [^v]Page|52 [<>]Scroll [S]Auto"},
        {160, 128, false, 74, "74 [M]Back [^v]Page [<>]Ends|84 [S]Retry", "74 [^v]Page [<>]Ends [S]Retry",
         "74 [M]Back [^v]Retry [S]Auto", "74 [M]Back [^v]Page|84 [<>]Scroll [S]Auto"},
    };
    for (const auto &panel : PANELS)
    {
        const std::string size = std::to_string(panel.width) + "x" + std::to_string(panel.height) + ": ";
        startShield("A", panel.width, panel.height, panel.monochrome);
        loadCard();
        std::string longLines;
        for (int i = 0; i < 40; i++)
        {
            longLines += "A line far too long for a small panel, number " + std::to_string(i) + "\n";
        }
        fakeCard().addFile("/LONG.TXT", longLines);

        fakeCard().inserted = false;
        BinaryFileViewer *hex = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
        hex->setBackScreen([](void *) -> Screen * { return nullptr; });
        M1Shield.setScreen(hex);
        takeCalls();
        hex->refresh();
        checkText(linesFrom(panel.line), panel.hex, (size + "the hex viewer's four hints stand whole, the rest on a second line").c_str());

        hex = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
        M1Shield.setScreen(hex);
        takeCalls();
        hex->refresh();
        checkText(linesFrom(panel.line), panel.hexAlone, (size + "without a back screen a line holds as many whole hints as its columns take").c_str());

        TextFileViewer *text = new TextFileViewer("/GAMES/ZORK.TXT");
        text->setBackScreen([](void *) -> Screen * { return nullptr; });
        M1Shield.setScreen(text);
        takeCalls();
        text->refresh();
        checkText(linesFrom(panel.line), panel.text, (size + "the text viewer keeps [^v]Retry, its one way to read the card again").c_str());

        fakeCard().inserted = true;
        text = new TextFileViewer("/LONG.TXT");
        text->setBackScreen([](void *) -> Screen * { return nullptr; });
        M1Shield.setScreen(text);
        press(FAKE_PIN_RIGHT);
        fakeCard().failReads = true;
        press(FAKE_PIN_DOWN);
        fakeCard().failReads = false;
        takeCalls();
        text->refresh();
        checkText(linesFrom(panel.line), panel.textPage, (size + "a page that could not be read keeps [^v]Page, which reads it again").c_str());
    }

    // On 128x64 a notification takes the rows of the second line. The hints
    // then stand on the first line alone, those that help least left out
    // first, and the second line comes back with the content once it goes.
    startShield("A", 128, 64, true);
    loadCard();
    fakeCard().inserted = false;
    BinaryFileViewer *hex = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    hex->setBackScreen([](void *) -> Screen * { return nullptr; });
    M1Shield.setScreen(hex);
    hex->notify("Saved", 60000);
    takeCalls();
    hex->refresh();
    checkText(linesFrom(42), "42 [M]Back [S]Retry|53 Saved", "under a notification the line keeps [M]Back and [S]Retry and leaves out [<>]Ends, then [^v]Page");
    hex->dismissNotification();
    checkText(linesFrom(42), "42 [M]Back [^v]Page|52 [<>]Ends [S]Retry", "once the notification is gone the two lines stand again");
    fakeCard().inserted = true;
    loadCard();
}

// The note of an empty file in a hex viewer, which is no error, on a display
// without a footer: the hints stand one line under it, as under an error,
// since SELECT reads the file again there, and follow a back screen set
// while it shows; a large display keeps them in its footer alone
static void testHexEmptyHints()
{
    printf("the hints under an empty hex file on a display without a footer\n");

    static const struct
    {
        uint16_t width;
        uint16_t height;
        bool monochrome;
        int line; // Row of the line under the note
    } PANELS[] = {{128, 64, true, 42}, {160, 128, false, 74}};
    for (const auto &panel : PANELS)
    {
        const std::string size = std::to_string(panel.width) + "x" + std::to_string(panel.height) + ": ";
        const std::string row = std::to_string(panel.line) + " ";
        startShield("A", panel.width, panel.height, panel.monochrome);
        loadCard();
        fakeCard().addFile("/EMPTY.BIN", "");

        BinaryFileViewer *hex = new BinaryFileViewer("/EMPTY.BIN");
        hex->setBackScreen([](void *) -> Screen * { return nullptr; });
        M1Shield.setScreen(hex);
        takeCalls();
        hex->refresh();
        checkText(linesFrom(panel.line), row + "[M]Back [S]Retry", (size + "an empty file has [M]Back and [S]Retry under its note").c_str());

        hex = new BinaryFileViewer("/EMPTY.BIN");
        M1Shield.setScreen(hex);
        takeCalls();
        hex->refresh();
        checkText(linesFrom(panel.line), row + "[S]Retry", (size + "without a back screen SELECT, which reads it again, stands alone").c_str());

        takeCalls();
        hex->setBackScreen([](void *) -> Screen * { return nullptr; });
        checkText(linesFrom(panel.line), row + "[M]Back [S]Retry", (size + "a back screen set while the note shows joins the line at once").c_str());

        fakeCard().find("/EMPTY.BIN")->bytes = std::string(20, 'A');
        takeCalls();
        press(FAKE_PIN_SELECT);
        CHECK(!holds(linesFrom(panel.line), "Retry"), (size + "once SELECT has read the bytes no hint stands under the page").c_str());
    }

    startShield("A", 320, 240);
    loadCard();
    fakeCard().addFile("/EMPTY.BIN", "");
    BinaryFileViewer *hex = new BinaryFileViewer("/EMPTY.BIN");
    M1Shield.setScreen(hex);
    takeCalls();
    hex->refresh();
    CHECK(!holds(takeTextsOf(0, FOOTER_TOP), "Retry"), "a display with a footer draws no hint under the note");
    checkText(hints(hex), "[S] Retry", "its footer names SELECT");
    loadCard();
}

void testScreenViewers()
{
    testTextFollow();
    testTextFollowPageFails();
    testTextRetry();
    testTextAutoEnd();
    testTextColumns();
    testTextScrollReset();
    testViewerScroll();
    testTextSteps();
    testViewerReports();
    testTextLargeSize();
    testTextMonoColors();
    testTextLineEnds();
    testViewerLoadingHints();
    testHexRows();
    testHexRight();
    testHexRefresh();
    testHexSelectRetry();
    testSmallErrorHints();
    testHexEmptyHints();
    testHexTextSize();
    testStickDiagonal();
    testFileLogs();
    testViewerCardStates();
    testRefusedPathLogs();
    testNoMemoryLines();
}
