#include "SmokeScene.h"

#include "core/EnvironmentInfo.h"

#include <cstdlib>
#include <fstream>
#include <string>

USING_NS_CC;

Scene* SmokeScene::createScene()
{
    return SmokeScene::create();
}

bool SmokeScene::init()
{
    if (!Scene::init()) {
        return false;
    }

    const auto visibleSize = Director::getInstance()->getVisibleSize();
    const auto center = Vec2(visibleSize.width * 0.5F, visibleSize.height * 0.5F);

    auto* title = Label::createWithSystemFont(
        std::string(game::core::EnvironmentInfo::projectName()), "Arial", 36);
    title->setPosition(center + Vec2(0.0F, 90.0F));
    addChild(title);

    auto* ready = Label::createWithSystemFont(
        "Timed Restaurant environment: READY", "Arial", 25);
    ready->setTextColor(Color4B(110, 230, 140, 255));
    ready->setPosition(center + Vec2(0.0F, 25.0F));
    addChild(ready);

    inputStatus_ = Label::createWithSystemFont(
        "Press WASD or arrow keys to verify input", "Arial", 22);
    inputStatus_->setPosition(center + Vec2(0.0F, -45.0F));
    addChild(inputStatus_);

    auto* keyboard = EventListenerKeyboard::create();
    keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
        inputStatus_->setString("Input received. Key code: " +
                                std::to_string(static_cast<int>(key)));
        inputStatus_->setTextColor(Color4B::YELLOW);

        if (const char* smokeFile = std::getenv("PARADIGMS_INPUT_SMOKE_FILE")) {
            std::ofstream(smokeFile) << static_cast<int>(key) << '\n';
        }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);

    return true;
}
