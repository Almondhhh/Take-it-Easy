#include "AppDelegate.h"

#include "SmokeScene.h"

USING_NS_CC;

void AppDelegate::initGLContextAttrs()
{
    GLContextAttrs attributes{8, 8, 8, 8, 24, 8, 0};
    GLView::setGLContextAttrs(attributes);
}

bool AppDelegate::applicationDidFinishLaunching()
{
    auto* director = Director::getInstance();
    auto* view = director->getOpenGLView();

    if (view == nullptr) {
        view = GLViewImpl::createWithRect(
            "Programming Paradigms - Environment Check",
            Rect(0.0F, 0.0F, 960.0F, 540.0F));
        director->setOpenGLView(view);
    }

    view->setDesignResolutionSize(960.0F, 540.0F, ResolutionPolicy::SHOW_ALL);
    director->setDisplayStats(true);
    director->setAnimationInterval(1.0F / 60.0F);
    director->runWithScene(SmokeScene::createScene());
    return true;
}

void AppDelegate::applicationDidEnterBackground()
{
    Director::getInstance()->stopAnimation();
}

void AppDelegate::applicationWillEnterForeground()
{
    Director::getInstance()->startAnimation();
}
