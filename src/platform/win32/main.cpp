#include "main.h"

#include "AppDelegate.h"
#include "cocos2d.h"

int WINAPI _tWinMain(HINSTANCE, HINSTANCE, LPTSTR, int)
{
    AppDelegate application;
    return cocos2d::Application::getInstance()->run();
}
