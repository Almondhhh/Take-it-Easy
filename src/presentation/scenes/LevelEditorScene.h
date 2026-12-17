#pragma once

#include "cocos2d.h"
#include "gameplay/EditableLevel.h"
#include "ui/UITextField.h"
#include "ui/UIButton.h"

struct GLFWwindow;

namespace restaurant::presentation {

// 持有编辑草稿；试玩使用副本，场景栈保留草稿，不从对局回写地图。
class LevelEditorScene final : public cocos2d::Scene {
public:
    CREATE_FUNC(LevelEditorScene);
    bool init() override;
    void onEnter() override;
    void onExit() override;

private:
    void redraw();
    void updateFields();
    void readFields();
    void changeMusic(int step);
    void previewMusic(bool preview);
    void status(const std::string& message);
    void ask(const std::string& text, std::function<void()> confirm);
    void source(game::editor::EditableLevel level, bool dirty);
    void showIssues(std::vector<std::string> issues, std::size_t first = 0);
    void save(bool overwrite = false);
    void load();
    void play();
    void captureSmoke(const std::string& view);
    void (*previousClose_)(GLFWwindow*) = nullptr;

    game::editor::EditableLevel level_;
    game::editor::ObjectKind selected_ = game::editor::ObjectKind::Wall;
    bool dirty_ = false;
    bool previewing_ = false;
    bool smokeStarted_ = false;
    int slot_ = 1;
    cocos2d::Node* grid_ = nullptr;
    cocos2d::Node* objects_ = nullptr;
    cocos2d::DrawNode* cursor_ = nullptr;
    cocos2d::Label* status_ = nullptr;
    cocos2d::Label* selectedLabel_ = nullptr;
    cocos2d::Label* fileLabel_ = nullptr;
    cocos2d::Label* musicTitle_ = nullptr;
    cocos2d::ui::Button* preview_ = nullptr;
    cocos2d::Node* modal_ = nullptr;
    cocos2d::ui::TextField* name_ = nullptr;
    cocos2d::ui::TextField* duration_ = nullptr;
    cocos2d::ui::TextField* target_ = nullptr;
    cocos2d::ui::Button* mode_ = nullptr;
    cocos2d::ui::Button* preset_ = nullptr;
    cocos2d::ui::Button* orders_ = nullptr;
    cocos2d::ui::Button* slotButton_ = nullptr;
};

} // namespace restaurant::presentation
