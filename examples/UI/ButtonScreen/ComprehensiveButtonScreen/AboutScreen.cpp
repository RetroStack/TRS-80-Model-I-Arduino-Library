#include "AboutScreen.h"

AboutScreen::AboutScreen() : ConsoleScreen()
{
    setTitleF(F("About"));
}

void AboutScreen::_executeOnce()
{
    cls();
    println(F("TRS-80 Model I Library"));
    println(F("ButtonScreen Demo"));
    println();
    println(F("MENU: Return"));
}
