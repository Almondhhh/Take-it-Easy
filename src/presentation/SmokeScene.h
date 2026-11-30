#pragma once

#include "cocos2d.h"

class SmokeScene final : public cocos2d::Scene {
public:
    static cocos2d::Scene* createScene();
    bool init() override;

    CREATE_FUNC(SmokeScene);

private:
    cocos2d::Label* inputStatus_ = nullptr;
};
