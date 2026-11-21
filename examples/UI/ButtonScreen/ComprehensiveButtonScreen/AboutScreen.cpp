#include "AboutScreen.h"

AboutScreen::AboutScreen() : ConsoleScreen()
{
    setTitleF(F("About"));
}

void AboutScreen::_executeOnce()
{
    cls();
    println(F("TRS-80 Model I Library"));
    println(F("ButtonScreen Demo v1.0"));
    println();
    println(F("MENU: Return"));
}
