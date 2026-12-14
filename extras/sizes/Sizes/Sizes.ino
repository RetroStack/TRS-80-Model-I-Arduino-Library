/*
 * Sizes - a probe that makes the compiler print the size of the larger objects of the library, of the
 * loggers and of the bus classes, whose sizes the pages of docs/ quote
 *
 * This sketch does not compile, on purpose. Each line below names an incomplete template with the size of
 * one class in it, so that the compiler stops with one error per class, which reads like
 *   error: aggregate 'SizeIs<N, 2> a2' has incomplete type and cannot be defined
 * where N is sizeof(ContentScreen) and 2 is the tag of its line below. Compile it against your working copy:
 *   arduino-cli compile --fqbn arduino:avr:mega --library . extras/sizes/Sizes
 * The README beside this folder holds the sizes it printed last, and extras/tools/doc-check.py checks the
 * pages of docs/ that quote them against that table.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Display_ST7789_320x240.h>
#include <M1Shield.h>
#include <Display_SH1106.h>
#include <Display_SSD1306.h>
#include <RenderManager.h>
#include <DisplayRenderTarget.h>
#include <Screen.h>
#include <ContentScreen.h>
#include <MenuScreen.h>
#include <ButtonScreen.h>
#include <ConsoleScreen.h>
#include <LoggerScreen.h>
#include <FileBrowser.h>
#include <TextFileViewer.h>
#include <BinaryFileViewer.h>
#include <ILogger.h>
#include <SerialLogger.h>
#include <SDCardLogger.h>
#include <CompositeLogger.h>
#include <Video.h>
// After a header of this library: Arduino's own Keyboard library has a Keyboard.h too
#include <Keyboard.h>
#include <KeyboardChangeIterator.h>
#include <ROM.h>
#include <Cassette.h>
#include <utils.h>

// Declared and never defined: an object of it cannot be made, and the error names N
template <unsigned N, unsigned Tag>
struct SizeIs;

SizeIs<sizeof(Screen), 1> a1;
SizeIs<sizeof(ContentScreen), 2> a2;
SizeIs<sizeof(MenuScreen), 3> a3;
SizeIs<sizeof(ButtonScreen), 4> a4;
SizeIs<sizeof(ConsoleScreen), 5> a5;
SizeIs<sizeof(LoggerScreen), 6> a6;
SizeIs<sizeof(FileBrowser), 7> a7;
SizeIs<sizeof(TextFileViewer), 8> a8;
SizeIs<sizeof(BinaryFileViewer), 9> a9;
SizeIs<sizeof(M1ShieldClass), 10> a10;
SizeIs<sizeof(RenderManager), 11> a11;
SizeIs<sizeof(DisplayRenderTarget), 12> a12;
SizeIs<sizeof(Display_ST7789_320x240), 13> a13;
SizeIs<sizeof(Display_SH1106), 14> a14;
SizeIs<sizeof(Display_SSD1306), 15> a15;
SizeIs<sizeof(ILogger), 16> a16;
SizeIs<sizeof(SerialLogger), 17> a17;
SizeIs<sizeof(SDCardLogger), 18> a18;
SizeIs<sizeof(CompositeLogger), 19> a19;
SizeIs<sizeof(Video), 20> a20;
SizeIs<sizeof(Keyboard), 21> a21;
SizeIs<sizeof(KeyboardChangeIterator), 22> a22;
SizeIs<sizeof(ROM), 23> a23;
SizeIs<sizeof(Cassette), 24> a24;
SizeIs<sizeof(TextPageIndex), 25> a25;

void setup()
{
}

void loop()
{
}
