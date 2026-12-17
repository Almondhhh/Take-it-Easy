#include "presentation/scenes/LevelEditorScene.h"
#include "base/ccUtils.h"
#include "gameplay/LevelStorage.h"
#include "presentation/audio/AudioManager.h"
#include "presentation/map/FormalMapView.h"
#include "presentation/scenes/RestaurantScene.h"
#include "ui/UIButton.h"
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
#include "platform/CCGL.h"
#endif

#include <charconv>
#include <cstdlib>
#include <fstream>

using namespace cocos2d;
namespace restaurant::presentation {
namespace {
using namespace game::editor;
using K = ObjectKind;
constexpr char font[] = "assets/ui/fusion-pixel-12px-proportional-zh_hans.ttf";
const Color4B ink(76,48,31,255);
const Color4F wood(.35F,.22F,.15F,1);
const Color4F cream(.97F,.92F,.81F,1);
const Color4F gridLine(.43F,.32F,.22F,.37F);

void box(Node* parent, Rect rect, Color4F fill) {
    auto* draw = DrawNode::create();
    const Vec2 upper(rect.getMaxX(),rect.getMaxY());
    draw->drawSolidRect(rect.origin,upper,fill);
    draw->drawRect(rect.origin,upper,wood);
    parent->addChild(draw);
}

Label* labelAt(Node* parent, const std::string& caption, int size, Vec2 location) {
    auto* label = Label::createWithTTF(caption.empty() ? " " : caption,font,static_cast<float>(size));
    label->setTextColor(ink);
    label->setPosition(location);
    parent->addChild(label);
    return label;
}

ui::Button* button(Node* parent, const std::string& caption, Vec2 center, Size size,
                   std::function<void()> action, int fontSize = 18) {
    auto* widget = ui::Button::create("assets/ui/Button_Normal.png","assets/ui/Button_Pressed.png",
        "assets/ui/Button_Hover.png");
    widget->setScale9Enabled(true);
    widget->setContentSize(size);
    widget->setPosition(center);
    widget->setTitleFontName(font);
    widget->setTitleFontSize(static_cast<float>(fontSize));
    widget->setTitleColor(Color3B(ink));
    widget->setTitleText(caption);
    widget->addClickEventListener([action = std::move(action)](Ref*) {
        AudioManager::instance().play(Sound::Click,true);
        const auto activate = action;
        activate();
    });
    parent->addChild(widget,2);
    return widget;
}

ui::TextField* field(Node* parent, const char* caption, float y, int maxLength) {
    labelAt(parent,caption,16,{1121,y+26});
    box(parent,{1000,y-16,242,32},cream);
    auto* edit = ui::TextField::create("点击输入",font,20);
    edit->setTextColor(ink);
    edit->setTouchEnabled(true);
    edit->setTouchAreaEnabled(true);
    edit->setTouchSize({242,32});
    edit->setTextAreaSize({230,29});
    edit->setTextHorizontalAlignment(TextHAlignment::CENTER);
    edit->setTextVerticalAlignment(TextVAlignment::CENTER);
    edit->setMaxLengthEnabled(true);
    edit->setMaxLength(maxLength);
    edit->setCursorEnabled(true);
    edit->setPosition({1121,y});
    parent->addChild(edit,2);
    return edit;
}

int integer(const char* text) {
    const char* end = text + std::char_traits<char>::length(text);
    int value = 0;
    const auto out = std::from_chars(text,end,value);
    return out.ec == std::errc{} && out.ptr == end ? value : 0;
}

LevelStorage storage() {
    const auto writable = FileUtils::getInstance()->getWritablePath();
    return LevelStorage(std::filesystem::u8path(writable) / "custom-levels");
}

void trace(const std::string& message) {
    if (std::getenv("RESTAURANT_SMOKE_VIEW")) std::ofstream("smoke-trace.txt",std::ios::app) << message << '\n';
}
}

bool LevelEditorScene::init() {
    if (!Scene::init()) return false;
    box(this,{0,0,1280,720},cream);
    labelAt(this,"关卡编辑器",34,{640,660});
    labelAt(this,"左键放置 · 右键删除 · 工位占 2×2 格",19,{599,630});
    box(this,{13,118,205,490},{.90F,.82F,.67F,1});
    box(this,{975,118,292,490},{.90F,.82F,.67F,1});

    grid_ = Node::create();
    grid_->setPosition({232,119});
    grid_->setScale(.95F);
    addChild(grid_,1);
    box(grid_,{0,0,game::layout::kitchenWidth,game::layout::kitchenHeight},{.78F,.63F,.47F,1});
    objects_ = Node::create();
    grid_->addChild(objects_,1);
    auto* lines = DrawNode::create();
    for (int x=0; x<=columns; ++x)
        lines->drawLine({float(x*cell),0},{float(x*cell),float(rows*cell)},gridLine);
    for (int y=0; y<=rows; ++y)
        lines->drawLine({0,float(y*cell)},{float(columns*cell),float(y*cell)},gridLine);
    grid_->addChild(lines,2);
    cursor_ = DrawNode::create();
    grid_->addChild(cursor_,3);

    for (int i=0; i<=static_cast<int>(K::Count); ++i) {
        const K kind = static_cast<K>(i);
        const auto title = kind == K::Count ? "橡皮擦" : style(kind).name;
        auto* tool = button(this,title,{65.0F+101*(i%2),581.0F-41*(i/2)},{94,34},[this,kind,title] {
            if (modal_) return;
            selected_ = kind;
            selectedLabel_->setString(std::string("正在使用：") + title);
            cursor_->clear();
        },16);
        if (kind == K::P1 || kind == K::P2)
            tool->setTitleColor(FormalMapView::spawnMarkerColor(kind == K::P2));
    }
    selectedLabel_ = labelAt(this,"正在使用：墙体",16,{115,153});

    name_ = field(this,"关卡名称",551,96);
    duration_ = field(this,"时长（秒）",497,3);
    target_ = field(this,"三星目标（分）",443,5);
    mode_ = button(this,"",{1059,402},{116,32},[this] {
        if (modal_) return;
        level_.playerCount = 3 - level_.playerCount;
        mode_->setTitleText(level_.playerCount == 1 ? "模式：单人" : "模式：双人");
        dirty_ = true;
    });
    orders_ = button(this,"",{1182,402},{116,32},[this] {
        if (modal_) return;
        if (level_.preset == Preset::EggPractice) return;
        level_.orders = level_.orders % 3 + 1;
        orders_->setTitleText("同时订单：" + std::to_string(level_.orders));
        dirty_ = true;
    });
    preset_ = button(this,"",{1121,365},{242,32},[this] {
        if (modal_) return;
        level_.preset = static_cast<Preset>((static_cast<int>(level_.preset)+1) % static_cast<int>(Preset::Count));
        if (level_.preset == Preset::EggPractice) level_.orders = 1;
        preset_->setTitleText(std::string("菜谱：") + presetName(level_.preset));
        orders_->setTitleText("同时订单：" + std::to_string(level_.orders));
        dirty_ = true;
    });
    labelAt(this,"背景音乐",17,{1121,331});
    box(this,{998,231,246,87},cream);
    musicTitle_ = labelAt(this," ",17,{1121,291});
    musicTitle_->setDimensions(171,45);
    musicTitle_->setHorizontalAlignment(TextHAlignment::CENTER);
    musicTitle_->setVerticalAlignment(TextVAlignment::CENTER);
    button(this,"<",{1019,290},{34,35},[this] { if (!modal_) changeMusic(-1); },23);
    button(this,">",{1223,290},{34,35},[this] { if (!modal_) changeMusic(1); },23);
    preview_ = button(this,"试听",{1121,249},{136,28},[this] { if (!modal_) previewMusic(!previewing_); },16);

    slotButton_ = button(this,"",{1121,191},{242,38},[this] {
        if (modal_) return;
        slot_ = slot_ % LevelStorage::slotCount + 1;
        slotButton_->setTitleText("存档槽 " + std::to_string(slot_) + " / 5");
        fileLabel_->setString(storage().exists(slot_) ? "已有地图" : "空槽");
    });
    fileLabel_ = labelAt(this,"",15,{1121,149});
    status_ = labelAt(this,"新建后放置对象，或打开示例厨房。",18,{640,91});

    button(this,"新建",{87,43},{141,49},[this] {
        if (modal_) return;
        readFields();
        const auto action = [this] { source({},false); status("已新建空地图"); };
        if (dirty_) ask("丢弃未保存的修改并新建？",action); else action();
    });
    button(this,"示例厨房",{245,43},{145,49},[this] {
        if (modal_) return;
        readFields();
        const auto action = [this] { source(sampleKitchen(),true); status("已打开示例：可直接检查、保存或试玩"); };
        if (dirty_) ask("丢弃未保存的修改并打开示例？",action); else action();
    });
    button(this,"保存",{401,43},{140,49},[this] {
        if (modal_) return;
        if (storage().exists(slot_)) ask("覆盖当前存档槽的地图？",[this] { save(true); });
        else save();
    });
    button(this,"载入",{552,43},{140,49},[this] {
        if (modal_) return;
        readFields();
        if (dirty_) ask("丢弃未保存的修改并载入？",[this] { load(); }); else load();
    });
    button(this,"清空",{702,43},{140,49},[this] {
        if (!modal_) ask("清空地图上的全部对象？",[this] {
            level_.objects.clear(); dirty_ = true; redraw(); status("地图已清空，经营参数保留");
        });
    });
    button(this,"检查地图",{854,43},{142,49},[this] {
        if (modal_) return;
        readFields();
        auto issues = validate(level_);
        if (issues.empty()) status("检查通过，可以试玩");
        else showIssues(std::move(issues));
    });
    button(this,"开始试玩",{1008,43},{144,49},[this] { if (!modal_) play(); });
    button(this,"返回",{1171,43},{152,49},[this] {
        if (modal_) return;
        readFields();
        const auto leave = [] { Director::getInstance()->replaceScene(RestaurantScene::open(RestaurantScene::Page::Menu)); };
        if (dirty_) ask("放弃未保存的修改并返回主菜单？",leave); else leave();
    });

    auto* mouse = EventListenerMouse::create();
    mouse->onMouseMove = [this](EventMouse* event) {
        cursor_->clear();
        if (modal_) return;
        const auto position = grid_->convertToNodeSpace(event->getLocationInView());
        if (!Rect(0,0,float(columns*cell),float(rows*cell)).containsPoint(position)) return;
        const float x = static_cast<int>(position.x)/cell*float(cell);
        const float y = static_cast<int>(position.y)/cell*float(cell);
        const float side = selected_ == K::Count ? cell : style(selected_).cells*float(cell);
        const bool fits = x+side <= columns*cell && y+side <= rows*cell;
        cursor_->drawRect({x,y},{x+side,y+side},fits ? Color4F(1,.94F,.58F,1) : Color4F(.78F,.18F,.12F,1));
    };
    mouse->onMouseDown = [this](EventMouse* event) {
        if (modal_) return;
        const auto position = grid_->convertToNodeSpace(event->getLocationInView());
        if (position.x < 0 || position.y < 0 || position.x >= columns*cell || position.y >= rows*cell) return;
        const int x = static_cast<int>(position.x) / cell, y = static_cast<int>(position.y) / cell;
        const auto key = event->getMouseButton();
        bool changed = false;
        if (key == EventMouse::MouseButton::BUTTON_RIGHT || selected_ == K::Count) changed = erase(level_,x,y);
        else if (key == EventMouse::MouseButton::BUTTON_LEFT) {
            std::string error;
            changed = place(level_,{selected_,x,y},error);
            if (!changed) status(error);
        }
        if (changed) { dirty_ = true; redraw(); status("地图已修改，尚未保存"); }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(mouse,this);
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    auto* resize = EventListenerCustom::create(GLViewImpl::EVENT_WINDOW_RESIZED,
        [this](EventCustom*) { redraw(); });
    _eventDispatcher->addEventListenerWithSceneGraphPriority(resize, this);
#endif
    updateFields();
    return true;
}

void LevelEditorScene::onEnter() {
    Scene::onEnter();
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    auto* gl = static_cast<GLViewImpl*>(Director::getInstance()->getOpenGLView());
    glfwSetWindowSizeLimits(gl->getWindow(),680,420,GLFW_DONT_CARE,GLFW_DONT_CARE);
    previousClose_ = glfwSetWindowCloseCallback(gl->getWindow(),[](GLFWwindow* window) {
        auto* scene = static_cast<LevelEditorScene*>(Director::getInstance()->getRunningScene());
        scene->readFields();
        if (scene->dirty_) {
            glfwSetWindowShouldClose(window,GLFW_FALSE);
            if (!scene->modal_) scene->ask("放弃未保存的修改并关闭游戏？",[window] {
                glfwSetWindowShouldClose(window,GLFW_TRUE);
            });
        } else if (scene->previousClose_) scene->previousClose_(window);
    });
#endif
    AudioManager::instance().enter(Music::Kitchen,false);
    const char* smoke = std::getenv("RESTAURANT_SMOKE_VIEW");
    const std::string view = smoke ? smoke : "";
    if (view.rfind("b8_",0) != 0) return;
    if (smokeStarted_) {
        if (view == "b8_return") {
            trace(level_.name == "示例厨房" && !dirty_ ? "B8 returned with saved draft PASS" : "B8 FAIL return");
            captureSmoke(view);
        }
        return;
    }
    smokeStarted_ = true;
    scheduleOnce([this,view](float) {
        if (view.rfind("b8_spawn_edge",0) == 0) {
            if (!std::getenv("RESTAURANT_SMOKE_WRITABLE")) return;
            std::string error;
            const Object first{K::P1,8,0}, second{K::P2,9,0};
            auto draft = level_;
            const bool placed = place(draft,first,error) && place(draft,second,error);
            source(std::move(draft),true);
            save(true);
            const bool removed = erase(level_,second.x,second.y);
            load();
            const bool restored = level_.objects == std::vector{first,second};
            trace(placed && removed && restored ? "Spawn adjacent bottom row PASS" : "Spawn adjacent bottom row FAIL");
            captureSmoke(view);
            return;
        }
        auto example = sampleKitchen();
        if (view == "b8_coop") example.playerCount = 2;
        if (view == "b8_takeaway") { example.preset = Preset::Takeaway; example.orders = 3; }
        if (view == "b8_baking") { example.preset = Preset::Baking; example.orders = 3; }
        source(std::move(example),true);
        if (view == "b8_six_music") {
            changeMusic(-1);
            previewMusic(true);
            for (int track = 1; track < static_cast<int>(MusicChoice::Count); ++track) changeMusic(1);
            previewMusic(false);
            captureSmoke(view);
            return;
        }
        if (view.rfind("b8_music_",0) == 0) {
            changeMusic(1);
            previewMusic(true);
            changeMusic(1);
            if (view == "b8_music_min" || view == "b8_music_max") captureSmoke(view);
            else {
                previewMusic(false);
                save(true);
                source({},false);
                load();
                previewMusic(true);
                play();
            }
            return;
        }
        if (view == "b8_silent") level_.music = MusicChoice::Silent;
        if (view == "b8_editor") {
            status("已打开示例：可直接检查、保存或试玩");
            captureSmoke(view);
            return;
        }
        const auto expected = level_.objects;
        save(true);
        source({},false);
        load();
        if (level_.objects != expected || !validate(level_).empty()) {
            trace("B8 FAIL storage round trip");
            captureSmoke(view);
            return;
        }
        trace("B8 saved, reloaded and validated PASS");
        play();
    },.25F,"editor-smoke");
}

void LevelEditorScene::onExit() {
    previewing_ = false;
    preview_->setTitleText("试听");
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    auto* gl = static_cast<GLViewImpl*>(Director::getInstance()->getOpenGLView());
    if (gl && gl->getWindow()) {
        glfwSetWindowCloseCallback(gl->getWindow(),previousClose_);
        glfwSetWindowSizeLimits(gl->getWindow(),GLFW_DONT_CARE,GLFW_DONT_CARE,GLFW_DONT_CARE,GLFW_DONT_CARE);
    }
#endif
    AudioManager::instance().leave(!previewing_);
    Scene::onExit();
}

void LevelEditorScene::captureSmoke(const std::string& view) {
    scheduleOnce([view](float) {
        utils::captureScreen([](bool success,const std::string& path) {
            trace(success ? "capture success" : "capture failed");
            trace(path);
            Director::getInstance()->end();
        },"smoke-" + view + ".png");
    },.4F,"editor-capture");
}

void LevelEditorScene::redraw() {
    objects_->removeAllChildren();
    const auto* view = Director::getInstance()->getOpenGLView();
    const bool compactSpawnMarkers = view->getScaleX() * grid_->getScaleX() * cell < 22.0F;
    for (const auto& object : level_.objects)
        FormalMapView::drawEditableObject(objects_, object, compactSpawnMarkers);
}

void LevelEditorScene::updateFields() {
    musicTitle_->setString(std::string(musicOptions[static_cast<int>(level_.music)].title));
    name_->setString(level_.name);
    duration_->setString(std::to_string(level_.duration));
    target_->setString(std::to_string(level_.target));
    mode_->setTitleText(level_.playerCount==1 ? "模式：单人" : "模式：双人");
    preset_->setTitleText(std::string("菜谱：") + presetName(level_.preset));
    orders_->setTitleText("同时订单：" + std::to_string(level_.orders));
    slotButton_->setTitleText("存档槽 " + std::to_string(slot_) + " / 5");
    fileLabel_->setString(storage().exists(slot_) ? "已有地图" : "空槽");
}

void LevelEditorScene::readFields() {
    const std::string name = name_->getString();
    const int duration = integer(duration_->getString().c_str()), target = integer(target_->getString().c_str());
    dirty_ = dirty_ || name != level_.name || duration != level_.duration || target != level_.target;
    level_.name = name;
    level_.duration = duration;
    level_.target = target;
}

void LevelEditorScene::status(const std::string& message) { status_->setString(message); }

void LevelEditorScene::source(EditableLevel level, bool dirty) {
    if (previewing_) previewMusic(false);
    level_ = std::move(level);
    dirty_ = dirty;
    updateFields();
    redraw();
}

void LevelEditorScene::ask(const std::string& text, std::function<void()> confirm) {
    modal_ = Node::create();
    addChild(modal_,100);
    box(modal_,{0,0,1280,720},{.21F,.14F,.09F,.63F});
    box(modal_,{350,262,580,196},cream);
    labelAt(modal_,text,23,{640,399});
    const auto close = [this] { modal_->removeFromParent(); modal_ = nullptr; };
    button(modal_,"取消",{526,319},{174,46},close);
    button(modal_,"确认",{754,319},{174,46},[close,confirm = std::move(confirm)] { close(); confirm(); });
    auto* block = EventListenerTouchOneByOne::create();
    block->setSwallowTouches(true);
    block->onTouchBegan = [](Touch*,Event*) { return true; };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(block,modal_);
}

void LevelEditorScene::showIssues(std::vector<std::string> issues, std::size_t first) {
    modal_ = Node::create();
    addChild(modal_,100);
    box(modal_,{0,0,1280,720},{.21F,.14F,.09F,.63F});
    box(modal_,{304,151,672,419},cream);
    labelAt(modal_,"地图检查发现 " + std::to_string(issues.size()) + " 项问题",24,{640,528});
    constexpr std::size_t perPage = 8;
    for (std::size_t i=first; i<issues.size() && i<first+perPage; ++i)
        labelAt(modal_,issues[i],19,{640,486-(i-first)*33.0F});
    const auto close = [this] { modal_->removeFromParent(); modal_ = nullptr; };
    button(modal_,"关闭",{640,190},{145,44},close);
    if (first) button(modal_,"上一页",{451,190},{145,44},[this,close,issues,first] {
        close(); showIssues(issues,first-perPage);
    });
    if (first+perPage < issues.size()) button(modal_,"下一页",{829,190},{145,44},[this,close,issues,first] {
        close(); showIssues(issues,first+perPage);
    });
    auto* block = EventListenerTouchOneByOne::create();
    block->setSwallowTouches(true);
    block->onTouchBegan = [](Touch*,Event*) { return true; };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(block,modal_);
}

void LevelEditorScene::save(bool overwrite) {
    readFields();
    auto issues = validateParameters(level_);
    if (!issues.empty()) { showIssues(std::move(issues)); return; }
    std::string error;
    if (!storage().save(slot_,level_,overwrite,error)) { status(error); return; }
    dirty_ = false;
    fileLabel_->setString("已有地图");
    status(validate(level_).empty() ? "地图已保存，可试玩" : "草稿已保存，地图尚未通过检查");
}

void LevelEditorScene::load() {
    std::string error;
    const auto loaded = storage().load(slot_,error);
    if (!loaded) { status(error); return; }
    source(*loaded,false);
    status(!error.empty() ? error :
        validate(level_).empty() ? "地图已载入，可试玩" : "草稿已载入，请检查地图");
}

void LevelEditorScene::changeMusic(int step) {
    const int count = static_cast<int>(MusicChoice::Count);
    level_.music = static_cast<MusicChoice>((static_cast<int>(level_.music)+step+count)%count);
    musicTitle_->setString(std::string(musicOptions[static_cast<int>(level_.music)].title));
    dirty_ = true;
    if (previewing_) previewMusic(true);
}

void LevelEditorScene::previewMusic(bool preview) {
    previewing_ = preview;
    preview_->setTitleText(preview ? "停止试听" : "试听");
    AudioManager::instance().enter(preview ? musicForCustom(level_.music) : Music::Kitchen,false);
}

void LevelEditorScene::play() {
    readFields();
    auto issues = validate(level_);
    if (!issues.empty()) { showIssues(std::move(issues)); return; }
    Director::getInstance()->pushScene(RestaurantScene::open(RestaurantScene::Page::Playing,1,{},
        level_.playerCount == 2,std::make_shared<const EditableLevel>(level_)));
}

} // namespace restaurant::presentation
