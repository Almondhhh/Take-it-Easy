#include "presentation/scenes/RestaurantScene.h"
#include "presentation/scenes/LevelEditorScene.h"
#include "core/BaselineLevels.h"
#include "presentation/map/FormalMapView.h"
#include "presentation/audio/AudioManager.h"
#include "base/ccUtils.h"
#include "ui/UIScale9Sprite.h"
#include "ui/UISlider.h"
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
#include "platform/CCGL.h"
#endif
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>

using namespace cocos2d;
namespace restaurant::presentation {
namespace {
constexpr float MAP_SCALE = 1.125F;
constexpr float PLAYER_SPEED = 115.0F * 1.2F * 1.3F * 1.3F; // V2.3 试玩参数：当前 V2.2 速度再乘 1.3。
const Color4F cream(0.98F, 0.92F, 0.79F, 1);
const Color4F wood(0.30F, 0.18F, 0.13F, 1);
const Color4F muted(0.49F, 0.34F, 0.24F, 1);
const Vec2 mapOrigin(35, 83);
const Rect kitchenPanel(20,63.5F,900,605);
const std::string uiRoot = "assets/ui/";
const std::string menuRoot = uiRoot + "limited_menu/";
const std::string pixelFont = uiRoot + "fusion-pixel-12px-proportional-zh_hans.ttf";
constexpr float ORDER_FIRST_TOP=525.0F;
constexpr float ORDER_CARD_STEP=164.0F;
constexpr const char* ovenArt = "assets/selected/expansion/oven.png";
constexpr const char* bagArt = "assets/selected/expansion/paper_bag.png";
constexpr const char* packingArt = "assets/selected/expansion/packaging_counter.png";
constexpr const char* takeawayArt = "assets/selected/expansion/takeaway_counter.png";
void smokeTrace(const char* message) {
    if (std::getenv("RESTAURANT_SMOKE_VIEW")) std::ofstream("smoke-trace.txt",std::ios::app) << message << '\n';
}
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
void captureResizedWindow(const std::string& view) {
    auto* director = Director::getInstance();
    auto* dispatcher = director->getEventDispatcher();
    auto listener = std::make_shared<EventListenerCustom*>(nullptr);
    *listener = dispatcher->addCustomEventListener(Director::EVENT_AFTER_DRAW,[director,dispatcher,listener,view](EventCustom*) {
        dispatcher->removeEventListener(*listener);
        // Cocos 的默认截屏从 (0,0) 读取视口大小，宽高比变化时会漏掉另一侧留白。
        auto* glView = static_cast<GLViewImpl*>(director->getOpenGLView());
        int width = 0, height = 0;
        glfwGetFramebufferSize(glView->getWindow(),&width,&height);
        const auto stride = static_cast<std::size_t>(width) * 4;
        std::vector<unsigned char> pixels(stride * static_cast<std::size_t>(height));
        glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        for (int row = 0; row < height / 2; ++row) {
            auto first = pixels.begin() + row * stride;
            std::swap_ranges(first,first + stride,pixels.begin() + (height - row - 1) * stride);
        }
        Image image;
        const auto path = FileUtils::getInstance()->getWritablePath() + "smoke-" + view + ".png";
        const bool saved = image.initWithRawData(pixels.data(),pixels.size(),width,height,8) &&
            image.saveToFile(path);
        smokeTrace(saved ? "capture success" : "capture failed");
        smokeTrace(path.c_str());
        director->end();
    });
}
#endif
Label* label(const std::string& text, float size, Vec2 at, Node* parent, Color4B color = {72, 43, 29, 255}) {
    // 字体资源随游戏打包；字体加载失败时保留系统字体回退，避免中文变成空白。
    auto* result = FileUtils::getInstance()->isFileExist(pixelFont)
        ? Label::createWithTTF(text, pixelFont, size) : nullptr;
    if (!result) result = Label::createWithSystemFont(text, "Microsoft YaHei", size);
    result->setTextColor(color); result->setPosition(at); parent->addChild(result); return result;
}
ui::Scale9Sprite* uiPanel(Node* parent, Vec2 center, Size size, const std::string& art = "Panel") {
    auto* sprite = ui::Scale9Sprite::create(Rect(16, 16, 64, 64), uiRoot + art + ".png");
    if (!sprite) return nullptr;
    sprite->setContentSize(size);
    sprite->setPosition(center);
    sprite->getTexture()->setAliasTexParameters();
    parent->addChild(sprite);
    return sprite;
}
void fitTip(ui::Scale9Sprite* background, Label* caption) {
    if (background && caption)
        background->setContentSize({std::clamp(caption->getContentSize().width+32.0F,76.0F,240.0F),38.0F});
}
void panel(Node* parent, Vec2 min, Vec2 max, Color4F fill, Color4F border = muted) {
    auto* draw = DrawNode::create(); draw->drawSolidRect(min, max, fill); draw->drawRect(min,max,border); parent->addChild(draw);
}
std::string seconds(float time) {
    const int total = countdownSeconds(time);
    char buffer[16];
    std::snprintf(buffer,sizeof(buffer), "%02d:%02d", total / 60, total % 60);
    return buffer;
}
std::string nextStarText(const PresentationSnapshot& state) {
    return state.targetReached ? "已达成三星目标" : "距 " + std::to_string(state.stars + 1) +
        " 星差 " + std::to_string(state.pointsToNextStar) + " 分";
}
std::string controlsForPlayer(std::string text,int index) {
    if (index == 1) {
        for (char& key : text) {
            if (key == 'E') key = 'J';
            else if (key == 'F') key = 'K';
            else if (key == 'R') key = 'L';
        }
    }
    return text;
}
std::string itemIcon(const std::string& id) {
    static const std::unordered_map<std::string, std::string> paths{
        {"RAW_TOMATO","ingredients_4x/tomato.png"}, {"CHOPPED_TOMATO","selected/food_states/chopped_tomato.png"},
        {"RAW_LETTUCE","ingredients_4x/lettuce.png"}, {"CHOPPED_LETTUCE","selected/food_states/chopped_lettuce.png"},
        {"RAW_MUSHROOM","ingredients_4x/mushroom.png"}, {"CHOPPED_MUSHROOM","selected/food_states/chopped_mushroom.png"},
        {"RAW_EGG","ingredients_4x/egg.png"}, {"COOKED_EGG","dishes_4x/fried_egg.png"},
        {"MILK","ingredients_4x/milk.png"}, {"BREAD","ingredients_4x/bread.png"},
        {"CHEESE","ingredients_4x/cheese.png"}, {"DISH_D01","dishes_4x/salad.png"},
        {"DISH_D02","selected/expansion/mushroom_soup.png"}, {"DISH_D03","dishes_4x/fried_egg.png"},
        {"DISH_D04","selected/expansion/vegetable_burger.png"}, {"DISH_D05","selected/expansion/mushroom_pizza.png"},
        {"DISH_D06","selected/expansion/mushroom_omelette.png"},
        {"BAKED_TOMATO","selected/expansion/baked_tomato.png"},
        {"BURNT_TOMATO","selected/expansion/burnt_tomato.png"},
        {"DISH_D07","selected/expansion/tomato_plate.png"},
        {"DISH_D08","selected/expansion/tomato_toast.png"},
        {"BURNT_DISH_D01","dishes_4x/burnt_mess.png"},
        {"BURNT_DISH_D02","dishes_4x/burnt_mess.png"}, {"BURNT_DISH_D03","dishes_4x/burnt_mess.png"},
        {"BURNT_DISH_D04","dishes_4x/burnt_mess.png"}, {"BURNT_DISH_D05","dishes_4x/burnt_mess.png"},
        {"BURNT_DISH_D06","dishes_4x/burnt_mess.png"}
    };
    const auto found = paths.find(id.rfind("PACKED_DISH_",0) == 0 ? id.substr(7) : id);
    if (found == paths.end()) return "";
    return (found->second.rfind("selected/",0) == 0 ? "assets/" : "assets/slopbot-cooking/") + found->second;
}
void setIcon(Sprite* sprite, const std::string& id) {
    const auto path = itemIcon(id);
    sprite->setVisible(!path.empty());
    if (!path.empty()) {
        sprite->setTexture(path);
        sprite->getTexture()->setAliasTexParameters();
    }
}
void updateItemBadge(Label* badge, const std::string& id) {
    const auto state = itemStateBadge(id);
    badge->setString(state == "切" ? "" : state.empty() && !id.empty() && itemIcon(id).empty() ? "?" : std::string(state));
    badge->setTextColor(state == "焦" ? Color4B(155,42,30,255) : Color4B(25,95,74,255));
}
Sprite* orderIcon(Node* parent, const std::string& path, float size, Vec2 position) {
    auto* sprite = Sprite::create(path);
    if (!sprite) return nullptr;
    sprite->getTexture()->setAliasTexParameters();
    sprite->setScale(size / std::max(1.0F,sprite->getContentSize().width));
    sprite->setPosition(position);
    parent->addChild(sprite);
    return sprite;
}
float orderRowOffset(std::size_t count, std::size_t index) {
    // 一道菜只有一两种食材时，适当展开行距；三种食材仍能全部放进同一张卡。
    return (count == 1 ? 76.0F : count == 2 ? 67.0F : 61.0F)
        + static_cast<float>(index) * (count == 2 ? 33.0F : 26.0F);
}
float orderMergeOffset(std::size_t count) {
    return count == 1 ? 122.0F : count == 2 ? 133.0F : 138.0F;
}
void menuDecoration(Node* parent, const char* name, Vec2 position, float scale) {
    auto* sprite=Sprite::create(std::string("assets/selected/style_test/")+name+".png");
    if (!sprite) return;
    sprite->getTexture()->setAliasTexParameters();
    sprite->setScale(scale); sprite->setPosition(position); parent->addChild(sprite);
}
void cafeBackdrop(Node* parent) {
    // 菜单背景沿用正式地图的木地板、墙体与家具；所有装饰只存在于 UI 场景。
    auto* floor=Sprite::create("assets/selected/style_test/floor_wood_quiet.png");
    if (floor) {
        Texture2D::TexParams repeated{backend::SamplerFilter::NEAREST,backend::SamplerFilter::NEAREST,
            backend::SamplerAddressMode::REPEAT,backend::SamplerAddressMode::REPEAT};
        floor->getTexture()->setTexParameters(repeated);
        floor->setTextureRect({0,0,1280,720});
        floor->setPosition({640,360});
        parent->addChild(floor);
    }
    auto* blocks=DrawNode::create(); parent->addChild(blocks);
    const Color4F tile(0.88F,0.78F,0.61F,1.0F);
    const Color4F seam(0.79F,0.67F,0.49F,1.0F);
    for (int side=0;side<2;++side) {
        const float start=side==0 ? 32.0F : 992.0F;
        for(float x=start;x<start+256.0F;x+=32.0F)
            for(float y=128.0F;y<544.0F;y+=32.0F) {
                blocks->drawSolidRect({x,y},{x+31,y+31},tile);
                blocks->drawRect({x,y},{x+32,y+32},seam);
            }
    }
    for(int i=0;i<40;++i) {
        menuDecoration(parent,"wall",{16.0F+i*32.0F,688},2.0F);
        menuDecoration(parent,"wall",{16.0F+i*32.0F,656},2.0F);
    }
    for(const float side : {160.0F,1120.0F}) {
        menuDecoration(parent,"window",{side,654},2.2F);
        menuDecoration(parent,"display_shelf",{side,574},2.0F);
        menuDecoration(parent,"table",{side,342},2.2F);
        menuDecoration(parent,"chair",{side-82,295},1.7F);
        menuDecoration(parent,"chair",{side+82,295},1.7F);
        menuDecoration(parent,"plant",{side,160},2.0F);
    }
}
void bearBackdrop(Node* parent) {
    // 用户提供的完整背景保持等比显示；小熊位于右下，菜单面板避开该区域。
    auto* sprite=Sprite::create(uiRoot+"menu_dots_bears.png");
    if (!sprite) return;
    sprite->getTexture()->setAliasTexParameters();
    sprite->setScale(std::max(1280.0F/sprite->getContentSize().width,
                              720.0F/sprite->getContentSize().height));
    sprite->setPosition({640,360}); parent->addChild(sprite);
}
Sprite* menuArt(Node* parent,const char* name,Vec2 center,Size target) {
    auto* sprite=Sprite::create(menuRoot+name+".png");
    if (!sprite) return nullptr;
    sprite->getTexture()->setAliasTexParameters();
    sprite->setScale(std::min(target.width/sprite->getContentSize().width,
                              target.height/sprite->getContentSize().height));
    sprite->setPosition(center); parent->addChild(sprite); return sprite;
}
void menuBackground(Node* parent,bool bears) {
    // 修正版主菜单背景已经包含两只完整的小熊，不能再叠加独立角色图。
    const char* image=bears ? "main_menu_background" : "polka_dot_background";
    if (!menuArt(parent,image,{640,360},{1280,720})) bearBackdrop(parent);
}
void menuTitle(Node* parent,const std::string& caption) {
    if (!menuArt(parent,"title_bear_ear_frame",{640,541},{675,220}))
        uiPanel(parent,{640,541},{500,140},"Panel_Inset");
    label(caption,52,{640,525},parent);
}
void menuButton(Node* parent,const char* artName,const std::string& caption,Vec2 at,
                const std::function<void()>& action,float fontSize=28.0F,Size size={280,76}) {
    auto make=[&]() -> Sprite* {
        auto* art=Sprite::create(menuRoot+artName+".png");
        if (!art) return nullptr;
        art->getTexture()->setAliasTexParameters();
        art->setScale(std::min(size.width/art->getContentSize().width,
                               size.height/art->getContentSize().height));
        label(caption,fontSize,{art->getContentSize().width/2,art->getContentSize().height/2},art);
        return art;
    };
    auto* normal=make(); auto* pressed=make();
    if (!normal || !pressed) {
        // 资源损坏时使用现有按钮，页面仍可操作。
        auto* fallback=ui::Scale9Sprite::create(Rect(12,8,72,16),uiRoot+"Button_Normal.png");
        if (!fallback) return;
        fallback->setContentSize(size); label(caption,fontSize,{size.width/2,size.height/2},fallback);
        auto* item=MenuItemSprite::create(fallback,nullptr,[action](Ref*) {
            AudioManager::instance().play(Sound::Click,true); action();
        });
        auto* menu=Menu::create(item,nullptr); menu->setPosition(at); parent->addChild(menu,10); return;
    }
    pressed->setColor({230,205,164});
    auto* item=MenuItemSprite::create(normal,pressed,[action](Ref*) {
        AudioManager::instance().play(Sound::Click,true); action();
    });
    // MenuItemSprite 按素材原始画布宽度定位子图；缩放后可见边框会向左偏移。
    // 补回原始宽度与显示宽度之差的一半，使按钮的可见边框真正位于 at。
    const float artOffset=(normal->getContentSize().width-normal->getBoundingBox().size.width)*0.5F;
    auto* menu=Menu::create(item,nullptr); menu->setPosition({at.x+artOffset,at.y}); parent->addChild(menu,10);
    auto* mouse=EventListenerMouse::create();
    mouse->onMouseMove=[menu,item,normal](EventMouse* event) {
        const bool inside=item->getBoundingBox().containsPoint(menu->convertToNodeSpace(event->getLocationInView()));
        normal->setColor(inside ? Color3B(255,238,205) : Color3B::WHITE);
    };
    Director::getInstance()->getEventDispatcher()->addEventListenerWithSceneGraphPriority(mouse,menu);
}
}

RestaurantScene::Page RestaurantScene::nextPage_ = RestaurantScene::Page::Menu;
int RestaurantScene::nextLevel_ = 1;
PresentationSnapshot RestaurantScene::nextResult_;
bool RestaurantScene::nextCooperative_ = false;
std::shared_ptr<const game::editor::EditableLevel> RestaurantScene::nextCustom_;

Scene* RestaurantScene::open(Page page, int level, const PresentationSnapshot& result, bool cooperative,
                             std::shared_ptr<const game::editor::EditableLevel> custom) {
    smokeTrace("open entry");
    nextPage_ = page; nextLevel_ = level; nextResult_ = result; nextCooperative_ = cooperative;
    nextCustom_ = std::move(custom);
    auto* created = RestaurantScene::create();
    smokeTrace(created ? "open created" : "open null");
    return created;
}
bool RestaurantScene::init() {
    smokeTrace("scene init entry");
    if (!Scene::init()) { smokeTrace("base Scene init failed"); return false; }
    smokeTrace("scene init");
    page_ = nextPage_; level_ = nextLevel_; cooperative_ = nextCooperative_;
    custom_ = std::move(nextCustom_);
    panel(this,{0,0},{1280,720},wood,wood);
    switch (page_) {
    case Page::Menu: buildMenu(); break;
    case Page::Mode: buildMode(); break;
    case Page::Select: buildSelect(); break;
    case Page::Tutorial: buildGame(); break;
    case Page::Playing: buildGame(); break;
    case Page::Result: buildResult(); break;
    }
    smokeTrace("scene built");
    if (const char* smoke = std::getenv("RESTAURANT_SMOKE_VIEW"); smoke && std::string_view(smoke) != "editor_manual") {
        const std::string view = smoke;
        if (map_ && (view == "debug")) {
            debug_ = true; map_->debugNode()->setVisible(true); debugPlayer_->setVisible(true);
        }
        if (map_ && view == "hover" && !map_->stations().empty()) {
            const auto& station = map_->stations().front();
            hoverLabel_->setString(station.name); hoverTip_->setPosition({station.bounds.getMidX(),station.bounds.getMaxY()+22}); hoverTip_->setVisible(true);
        }
        if (map_ && view == "interact" && !map_->stations().empty()) {
            players_[0].position = map_->stations().front().interaction; players_[0].actor->setPosition(players_[0].position); updateTarget();
        }
        if (map_ && view == "pause") setPaused(true);
        if (map_ && view == "help") showHelp();
        if (view.rfind("b2_",0) == 0)
            scheduleOnce([this,view](float) { runB2Smoke(view); },0.15F,"b2-setup");
        if (custom_ && page_ == Page::Playing && view.rfind("b8_",0) == 0)
            scheduleOnce([this,view](float) { runCustomSmoke(view); },0.15F,"b8-setup");
        if (view.rfind("b7_",0) == 0 && dynamicLayout_)
            scheduleOnce([this,view](float) { runMovingKitchenSmoke(view); },0.15F,"b7-setup");
        if (view.rfind("b5_",0) == 0)
            scheduleOnce([this,view](float) { runBakerySmoke(view); },0.15F,"b5-setup");
        if (view == "b6_takeaway" || view == "b6_coop" || view == "b6_packed" || view.rfind("b81_",0) == 0 ||
            view == "b62_processing" || view == "b62_ready")
            scheduleOnce([this,view](float) { runTakeawaySmoke(view); },0.15F,"b6-setup");
        if (view == "b62_help" && map_) showHelp();
        if (view.rfind("b63_",0) == 0 && map_) {
            scheduleOnce([this,view](float) {
                using game::core::FulfillmentType;
                const auto has = [this](bool rush, FulfillmentType fulfillment) {
                    const auto& orders = bridge_->snapshot().orders;
                    return std::any_of(orders.begin(),orders.end(),[=](const auto& order) {
                        return order.isRush == rush && order.fulfillment == fulfillment;
                    });
                };
                const bool initial = view == "b63_takeaway";
                if (!initial) {
                    std::vector<StationSpec> specs;
                    for (const auto& station : map_->stations())
                        specs.push_back({station.id,station.type,station.ingredient});
                    for (int attempt=0; attempt<100; ++attempt) {
                        bridge_->startLevel(level_,specs,cooperative_ ? 2 : 1);
                        bridge_->update(64);
                        if (has(true,FulfillmentType::DineIn) && has(true,FulfillmentType::Takeaway)) break;
                    }
                    for (const auto& entry : orderCards_) entry.second.content->removeFromParent();
                    orderCards_.clear();
                    activeOrderIds_.clear();
                }
                const bool found = initial ?
                    has(false,FulfillmentType::DineIn) && has(false,FulfillmentType::Takeaway) :
                    has(true,FulfillmentType::DineIn) && has(true,FulfillmentType::Takeaway);
                smokeTrace(found ? "B63 order variants PASS" : "B63 order variants FAIL");
                bridge_->takeEvents();
                updateHud();
            },0.15F,"b63-orders");
        }
        if (page_ == Page::Result && (view == "b4_audio_restart" || view == "b4_audio_return")) {
            scheduleOnce([this,view](float) {
                Director::getInstance()->replaceScene(view == "b4_audio_restart" ?
                    open(Page::Playing,level_,{},cooperative_) : open(Page::Menu));
            },0.15F,"audio-exit");
        }
        if (page_ == Page::Result && view == "b4_audio_oneshot") {
            scheduleOnce([](float) {
                smokeTrace(AudioManager::instance().hasActiveAudio() ? "Result jingle active PASS" : "Result jingle active FAIL");
            },0.15F,"audio-playing");
            scheduleOnce([](float) {
                smokeTrace(AudioManager::instance().hasActiveAudio() ? "Result jingle ended FAIL" : "Result jingle ended PASS");
            },4.15F,"audio-ended");
        }
        if (view == "b4_coop1" || view == "b4_coop2" || view == "b4_roundtrip" ||
            view == "b41_coop_min" || view == "b41_coop_max")
            scheduleOnce([this,view](float) { runCoopSmoke(view); },0.15F,"b4-setup");
        // 验收视图只驱动真实控制器动作，不直接伪造 UI 数量或工位状态。
        if (map_ && view == "v21_inventory") {
            for (const int id : {101,103,104,101}) bridge_->submit(PresentationAction::Interact,id);
            updateHud();
        }
        if (map_ && view == "v22_inventory") {
            for (const int id : {101,103,104,101}) bridge_->submit(PresentationAction::Interact,id);
            bridge_->selectSlot(8); updateHud();
        }
        if (map_ && (view == "v22_reach1" || view == "v22_reach2")) {
            std::ofstream reach("v22-reach-trace.txt");
            for (const auto& station : map_->stations()) {
                const auto b = station.bounds;
                const Vec2 probes[] = {{b.getMinX()-20,b.getMidY()},{b.getMaxX()+20,b.getMidY()},
                                       {b.getMidX(),b.getMinY()-20},{b.getMidX(),b.getMaxY()+20}};
                const char* sides[] = {"left","right","below","above"};
                for (int side=0;side<4;++side) {
                    const bool standing = map_->canOccupy(probes[side],9);
                    const auto approach = map_->approachFor(station,probes[side]);
                    const auto* target = map_->targetAt(probes[side]);
                    reach << station.id << ' ' << sides[side] << " standing=" << standing
                          << " reachable=" << static_cast<bool>(approach)
                          << " selected=" << (target ? target->id : 0) << '\n';
                }
            }
            reach << "far=" << (map_->targetAt({384,260}) ? 1 : 0) << '\n';
        }
        if (map_ && view == "v21_progress") {
            bridge_->submit(PresentationAction::Interact,101);
            bridge_->submit(PresentationAction::Interact,201);
            bridge_->update(1.0F);
            updateHud();
        }
        if (map_ && view == "v21_burn") {
            bridge_->submit(PresentationAction::Interact,103);
            bridge_->submit(PresentationAction::Interact,201);
            bridge_->update(2.5F);
            bridge_->submit(PresentationAction::Interact,201);
            bridge_->submit(PresentationAction::Interact,202);
            bridge_->update(11.0F);
            updateHud();
        }
        if (map_ && (view == "v21_ready" || view == "v21_hover_state")) {
            bridge_->submit(PresentationAction::Interact,101);
            bridge_->submit(PresentationAction::Interact,201);
            bridge_->update(2.5F);
            if (view == "v21_hover_state") {
                auto found = std::find_if(map_->stations().begin(),map_->stations().end(),[](const FormalStation& value){return value.id == 201;});
                if (found != map_->stations().end()) {
                    hoveredStationId_ = 201;
                    hoverTip_->setPosition({found->bounds.getMidX(),found->bounds.getMaxY()+22});
                    hoverTip_->setVisible(true);
                }
            }
            updateHud();
        }
        if (map_ && (view == "v21_heat" || view == "v21_risk")) {
            bridge_->submit(PresentationAction::Interact,104);
            bridge_->submit(PresentationAction::Interact,202);
            bridge_->update(view == "v21_heat" ? 1.0F : 6.5F);
            updateHud();
        }
        if (map_ && view.rfind("v23_dish_",0) == 0) {
            const int recipe = view.back()-'0';
            const auto hasOmeletteOrder = [this] {
                const auto& orders = bridge_->snapshot().orders;
                return std::any_of(orders.begin(),orders.end(),
                    [](const auto& order) { return order.recipeId == "D06"; });
            };
            if (recipe == 6 && !hasOmeletteOrder()) {
                std::vector<StationSpec> specs;
                for (const auto& station : map_->stations())
                    specs.push_back({station.id,station.type,station.ingredient});
                for (int attempt = 0; attempt < 16 && !hasOmeletteOrder(); ++attempt)
                    bridge_->startLevel(level_,specs);
                for (const auto& entry : orderCards_)
                    entry.second.content->removeFromParent();
                orderCards_.clear();
                activeOrderIds_.clear();
            }
            auto take = [this](int station,const std::string& id) {
                bridge_->submit(PresentationAction::Interact,station);
                const auto& inventory=bridge_->snapshot().inventory;
                for(int slot=0;slot<9;++slot) if(inventory[slot].itemId==id) { bridge_->selectSlot(slot); break; }
            };
            auto cut = [this,&take](int station,const std::string& id) {
                take(station,id);
                bridge_->submit(PresentationAction::Interact,201);
                bridge_->update(2.5F);
                bridge_->submit(PresentationAction::Interact,201);
            };
            if (recipe==1) { cut(101,"RAW_TOMATO"); bridge_->submit(PresentationAction::Interact,203);
                cut(102,"RAW_LETTUCE"); bridge_->submit(PresentationAction::Interact,203); }
            if (recipe==2) { cut(103,"RAW_MUSHROOM"); bridge_->submit(PresentationAction::Interact,202);
                take(105,"MILK"); bridge_->submit(PresentationAction::Interact,202); }
            if (recipe==3) { take(104,"RAW_EGG"); bridge_->submit(PresentationAction::Interact,202); }
            if (recipe==4) { take(106,"BREAD"); bridge_->submit(PresentationAction::Interact,203);
                cut(101,"RAW_TOMATO"); bridge_->submit(PresentationAction::Interact,203);
                cut(102,"RAW_LETTUCE"); bridge_->submit(PresentationAction::Interact,203); }
            if (recipe==5) { take(106,"BREAD"); bridge_->submit(PresentationAction::Interact,202);
                cut(103,"RAW_MUSHROOM"); bridge_->submit(PresentationAction::Interact,202);
                take(107,"CHEESE"); bridge_->submit(PresentationAction::Interact,202); }
            if (recipe==6) { cut(103,"RAW_MUSHROOM"); bridge_->submit(PresentationAction::Interact,202);
                take(104,"RAW_EGG"); bridge_->submit(PresentationAction::Interact,202);
                take(107,"CHEESE"); bridge_->submit(PresentationAction::Interact,202); }
            if (recipe==1 || recipe==4) {
                bridge_->submit(PresentationAction::ConfirmPlate,203);
                bridge_->submit(PresentationAction::Interact,203);
            } else {
                bridge_->submit(PresentationAction::ConfirmStove,202);
                bridge_->update(6.0F);
                if (view != "v23_dish_ready_6") bridge_->submit(PresentationAction::Interact,202);
            }
            updateHud();
            if (recipe == 6) {
                const auto& state = bridge_->snapshot();
                const bool visible = view == "v23_dish_ready_6" ?
                    std::any_of(state.stations.begin(),state.stations.end(),
                        [](const auto& station) { return station.ready && station.itemId == "DISH_D06"; }) :
                    state.inventory[state.selectedSlot].itemId == "DISH_D06";
                smokeTrace(visible && hasOmeletteOrder() ? "D06 display PASS" : "D06 display FAIL");
            }
        }
        if (map_ && (view == "v23_shelves1" || view == "v23_shelves2")) {
            std::ofstream check("v23-shelf-trace.txt");
            for (const int id : {105,106,107}) {
                const bool exists = std::any_of(map_->stations().begin(),map_->stations().end(),
                    [id](const FormalStation& station){return station.id==id;});
                if (!exists) continue;
                const auto feedback = bridge_->submit(PresentationAction::Interact,id);
                check << id << " present=1 pickup=" << feedback.show << " inventory=";
                for (const auto& slot : bridge_->snapshot().inventory)
                    if (!slot.itemId.empty()) check << slot.itemId << ':' << slot.quantity << ' ';
                check << '\n';
            }
            updateHud();
        }
        if (map_ && (view == "ui_win" || view == "ui_goal" || view == "ui_loss" || view == "ui_refill")) {
            // 验收画面由真实控制器推进到结算；不向 UI 填入编造的统计数据。
            scheduleOnce([this,view](float) {
                if (view != "ui_loss") {
                    auto take = [this](int station,const std::string& id) {
                        bridge_->submit(PresentationAction::Interact,station);
                        const auto& inventory=bridge_->snapshot().inventory;
                        for(int slot=0;slot<9;++slot) if(inventory[slot].itemId==id) {
                            bridge_->selectSlot(slot); break;
                        }
                    };
                    auto cut = [this,&take](int station,const std::string& id) {
                        take(station,id); bridge_->submit(PresentationAction::Interact,201);
                        bridge_->update(2.5F); bridge_->submit(PresentationAction::Interact,201);
                    };
                    for(int attempt=0;attempt<(view == "ui_refill" ? 1 : 16) &&
                            bridge_->snapshot().score<bridge_->snapshot().target;++attempt) {
                        const auto& orders=bridge_->snapshot().orders;
                        if(orders.empty()) { bridge_->update(14.1F); continue; }
                        const int oldOrderId=orders.front().orderId;
                        const int recipe=orders.front().recipeId.back()-'0';
                        if (recipe==1) { cut(101,"RAW_TOMATO"); bridge_->submit(PresentationAction::Interact,203);
                            cut(102,"RAW_LETTUCE"); bridge_->submit(PresentationAction::Interact,203); }
                        if (recipe==2) { cut(103,"RAW_MUSHROOM"); bridge_->submit(PresentationAction::Interact,202);
                            take(105,"MILK"); bridge_->submit(PresentationAction::Interact,202); }
                        if (recipe==3) { take(104,"RAW_EGG"); bridge_->submit(PresentationAction::Interact,202); }
                        if (recipe==4) { take(106,"BREAD"); bridge_->submit(PresentationAction::Interact,203);
                            cut(101,"RAW_TOMATO"); bridge_->submit(PresentationAction::Interact,203);
                            cut(102,"RAW_LETTUCE"); bridge_->submit(PresentationAction::Interact,203); }
                        if (recipe==1 || recipe==4) {
                            bridge_->submit(PresentationAction::ConfirmPlate,203);
                            bridge_->submit(PresentationAction::Interact,203);
                        } else {
                            bridge_->submit(PresentationAction::ConfirmStove,202);
                            bridge_->update(6.0F); bridge_->submit(PresentationAction::Interact,202);
                        }
                        bridge_->submit(PresentationAction::Interact,301);
                        bridge_->update(0.2F);
                        if (view == "ui_refill") {
                            const auto& now=bridge_->snapshot();
                            std::ofstream("ui-refill-trace.txt") << "delivered=" << oldOrderId
                                << " active=" << now.orders.size() << " score=" << now.score << '\n';
                        }
                    }
                }
                if (view == "ui_refill" || view == "ui_goal") {
                    if (view == "ui_goal") {
                        const auto& state = bridge_->snapshot();
                        smokeTrace(state.targetReached && state.stars == 3 && state.pointsToNextStar == 0 &&
                            !state.finished && state.remaining > 0 ? "B41 live target PASS" : "B41 live target FAIL");
                    }
                    showFeedbackEvents();
                    updateHud();
                    scheduleOnce([view](float) {
                        utils::captureScreen([](bool success,const std::string& path) {
                            smokeTrace(success ? "capture success" : "capture failed");
                            smokeTrace(path.c_str()); Director::getInstance()->end();
                        },"smoke-"+view+".png");
                    },0.65F,"ui-refill-capture");
                    return;
                }
                bridge_->update(bridge_->snapshot().remaining+0.1F);
                const auto result=bridge_->snapshot();
                std::ofstream("ui-result-trace.txt",std::ios::app) << view << " score=" << result.score
                    << " target=" << result.target << " completed=" << result.completed
                    << " expired=" << result.expired << " burned=" << result.burned << '\n';
                Director::getInstance()->replaceScene(RestaurantScene::open(Page::Result,level_,result));
            },0.1F,"ui-result-setup");
        } else if (page_ == Page::Tutorial && view.rfind("tutorial_",0) == 0) {
            scheduleOnce([this](float) { runTutorialSmoke(); },0.2F,"tutorial-flow");
        } else if (view == "b8_return" && custom_) {
            if (page_ == Page::Result) scheduleOnce([](float) { Director::getInstance()->popScene(); },.25F,"editor-return");
        } else scheduleOnce([view](float) {
            smokeTrace("capture scheduled");
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
            if (view == "b2_small" || view == "b2_wide" || view == "b41_coop_min" || view == "b41_coop_max" ||
                view == "select_coop_min" || view == "select_coop_max" ||
                view == "b63_rush_min" || view == "b63_rush_max") {
                captureResizedWindow(view);
                return;
            }
#endif
            utils::captureScreen([](bool success, const std::string& path) { smokeTrace(success ? "capture success" : "capture failed"); smokeTrace(path.c_str()); Director::getInstance()->end(); },"smoke-" + view + ".png");
        },view == "b4_audio_oneshot" ? 4.4F : view.rfind("b2_",0) == 0 ? 0.50F :
          view.rfind("v21_",0) == 0 || view.rfind("v22_",0) == 0 || view.rfind("v23_",0) == 0 ? 0.2F : 2.0F,"smoke-capture");
    }
    auto* keyboard = EventListenerKeyboard::create();
    keyboard->onKeyPressed = [this](EventKeyboard::KeyCode code, Event*) { keyDown(code); };
    keyboard->onKeyReleased = [this](EventKeyboard::KeyCode code, Event*) { keyUp(code); };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard,this);
#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
    for (const auto& event : {GLViewImpl::EVENT_WINDOW_UNFOCUSED, GLViewImpl::EVENT_WINDOW_FOCUSED}) {
        auto* listener = EventListenerCustom::create(event,[this](EventCustom*) { clearInput(); });
        _eventDispatcher->addEventListenerWithSceneGraphPriority(listener,this);
    }
#endif
    if (inKitchen()) scheduleUpdate();
    return true;
}
void RestaurantScene::onEnter() {
    Scene::onEnter();
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    if (cooperative_ && page_ == Page::Playing) {
        auto* window = static_cast<GLViewImpl*>(Director::getInstance()->getOpenGLView())->getWindow();
        glfwSetWindowSizeLimits(window,680,420,GLFW_DONT_CARE,GLFW_DONT_CARE);
        int width = 0, height = 0;
        glfwGetWindowSize(window,&width,&height);
        if (width < 680 || height < 420) glfwSetWindowSize(window,std::max(width,680),std::max(height,420));
        if (std::getenv("RESTAURANT_SMOKE_VIEW")) {
            const auto line = "B41 coop window " + std::to_string(width) + "x" + std::to_string(height) +
                " max=" + std::to_string(glfwGetWindowAttrib(window,GLFW_MAXIMIZED));
            smokeTrace(line.c_str());
        }
    }
#endif
    auto& audio = AudioManager::instance();
    const Music music = page_ == Page::Result ? Music::None : !inKitchen() ? Music::Kitchen :
        custom_ ? musicForCustom(custom_->music) :
        musicForLevel(page_ == Page::Tutorial ? game::core::openingDayId : game::core::baselineLevelId(level_));
    audio.enter(music, paused_);
    if (page_ == Page::Result) {
        audio.play(resultSound(nextResult_.stars));
        if (std::getenv("RESTAURANT_SMOKE_VIEW")) {
            const auto line = "B41 result score=" + std::to_string(nextResult_.score) +
                " target=" + std::to_string(nextResult_.target) + " stars=" + std::to_string(nextResult_.stars) +
                " reached=" + std::to_string(nextResult_.targetReached) +
                " gap=" + std::to_string(nextResult_.pointsToNextStar);
            smokeTrace(line.c_str());
        }
    }
}
void RestaurantScene::onExit() {
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    if (cooperative_ && page_ == Page::Playing) {
        auto* view = static_cast<GLViewImpl*>(Director::getInstance()->getOpenGLView());
        if (view) glfwSetWindowSizeLimits(view->getWindow(),GLFW_DONT_CARE,GLFW_DONT_CARE,GLFW_DONT_CARE,GLFW_DONT_CARE);
    }
#endif
    auto& audio = AudioManager::instance();
    const char* smoke = std::getenv("RESTAURANT_SMOKE_VIEW");
    const std::string_view view = smoke ? smoke : "";
    const bool testJingle = page_ == Page::Result && (view == "b4_audio_restart" || view == "b4_audio_return");
    const bool wasPlaying = testJingle && audio.hasActiveAudio();
    audio.leave(!inKitchen() && page_ != Page::Result);
    if (testJingle) smokeTrace(wasPlaying && !audio.hasActiveAudio() ? "Result jingle stopped PASS" : "Result jingle stopped FAIL");
    Scene::onExit();
}
void RestaurantScene::addButton(const std::string& caption, Vec2 where, const std::function<void()>& action, float size, Color3B color) {
    // 同一套奶油色按钮分别提供普通、悬停和按下画面。
    const float width = caption == "暂停" ? 105.0F : 230.0F;
    auto state = [caption,size,color,width](const char* suffix) -> ui::Scale9Sprite* {
        auto* art = ui::Scale9Sprite::create(Rect(12,8,72,16),uiRoot + suffix + ".png");
        art->setContentSize({width,55});
        art->getTexture()->setAliasTexParameters();
        auto* captionLabel = label(caption,size,{width/2,27},art,{color.r,color.g,color.b,255});
        captionLabel->setAnchorPoint({0.5F,0.5F});
        return art;
    };
    auto* item = MenuItemSprite::create(state("Button_Normal"),state("Button_Pressed"),
        [action](Ref*) { AudioManager::instance().play(Sound::Click,true); action(); });
    auto* menu = Menu::create(item,nullptr); menu->setPosition(where); addChild(menu,10);
    auto hovered=std::make_shared<bool>(false);
    auto* mouse=EventListenerMouse::create();
    mouse->onMouseMove=[menu,item,state,hovered](EventMouse* event) {
        const bool inside=item->getBoundingBox().containsPoint(menu->convertToNodeSpace(event->getLocationInView()));
        if (inside!=*hovered) {
            *hovered=inside;
            item->setNormalImage(state(inside ? "Button_Hover" : "Button_Normal"));
        }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(mouse,menu);
}
void RestaurantScene::addIconButton(const std::string& symbol, const std::string& description,
                                    Vec2 where, const std::function<void()>& action) {
    auto state=[symbol](const char* suffix) {
        auto* art=Sprite::create(uiRoot+"Button_Round_"+suffix+".png");
        art->getTexture()->setAliasTexParameters();
        art->setScale(1.125F);
        label(symbol,19,{16,16},art);
        return art;
    };
    auto* item=MenuItemSprite::create(state("Normal"),state("Pressed"),
        [action](Ref*) { AudioManager::instance().play(Sound::Click,true); action(); });
    auto* menu=Menu::create(item,nullptr); menu->setPosition(where); addChild(menu,40);
    auto* tip=label(description,14,{where.x,645},this,{255,242,215,255});
    tip->setLocalZOrder(41); tip->setVisible(false);
    auto hovered=std::make_shared<bool>(false);
    auto* mouse=EventListenerMouse::create();
    mouse->onMouseMove=[menu,item,state,hovered,tip](EventMouse* event) {
        const bool inside=item->getBoundingBox().containsPoint(menu->convertToNodeSpace(event->getLocationInView()));
        if (inside!=*hovered) {
            *hovered=inside; tip->setVisible(inside);
            item->setNormalImage(state(inside ? "Hover" : "Normal"));
        }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(mouse,menu);
}
void RestaurantScene::buildMenu() {
    menuBackground(this,true);
    menuTitle(this,"轻松小厨");
    const auto button = [this](int row, const char* caption, const std::function<void()>& action) {
        constexpr float firstY = 391.0F;
        constexpr float spacing = 76.0F;
        menuButton(this,"button_secondary",caption,{640,firstY - spacing * static_cast<float>(row)},action);
    };
    button(0,"开始游戏",[] { Director::getInstance()->replaceScene(open(Page::Mode)); });
    button(1,"新手教学",[] { Director::getInstance()->replaceScene(RestaurantScene::open(Page::Tutorial)); });
    button(2,"声音设置",[this] { showAudioSettings(); });
    button(3,"关卡编辑器",[] { Director::getInstance()->replaceScene(LevelEditorScene::create()); });
    button(4,"退出游戏",[] { Director::getInstance()->end(); });
}
void RestaurantScene::buildMode() {
    menuBackground(this,false);
    menuTitle(this,"选择模式");
    menuButton(this,"button_secondary","单人游戏",{640,388},[] {
        Director::getInstance()->replaceScene(open(Page::Select));
    });
    menuButton(this,"button_secondary","双人合作",{640,289},[] {
        Director::getInstance()->replaceScene(open(Page::Select,1,{},true));
    });
    menuButton(this,"button_return","返回",{640,160},[] {
        Director::getInstance()->replaceScene(open(Page::Menu));
    });
}
void RestaurantScene::buildSelect() {
    menuBackground(this,false);
    label(cooperative_ ? "双人合作" : "单人游戏",29,{640,620},this);
    const auto& cards = game::core::formalLevels;
    const Size cardSize{354,188};
    const Size buttonSize{202,54};
    const Vec2 centers[] = {{248,500},{640,500},{1032,500},{444,292},{836,292}};
    for (int i = 0; i < static_cast<int>(cards.size()); ++i) {
        const auto& card = cards[i];
        const int level = i + 1;
        const auto rules = game::core::baselineLevelRules(card.id);
        const auto center = centers[i];
        uiPanel(this,center,cardSize,"Panel_Inset");
        label(card.title,28,center + Vec2(0,60),this);
        label(std::string("难度 ") + card.difficulty,18,center + Vec2(0,29),this,{120,78,49,255});
        label(std::string(card.description) + "　│　三星目标 " + std::to_string(rules->targetScore) + " 分",
            16,center + Vec2(0,2),this);
        menuButton(this,"button_primary","进入关卡",center + Vec2(0,-32),[this,level] {
            Director::getInstance()->replaceScene(open(Page::Playing,level,{},cooperative_));
        },21,buttonSize);
    }
    menuButton(this,"button_return","返回模式选择",{640,133},[] { Director::getInstance()->replaceScene(open(Page::Mode)); },22,{275,60});
}
void RestaurantScene::buildGame() {
    smokeTrace("map start");
    uiPanel(this,{640,360},{1260,710});
    uiPanel(this,{kitchenPanel.getMidX(),kitchenPanel.getMidY()},kitchenPanel.size,"Panel_Inset");
    map_ = FormalMapView::create(); std::string error;
    if (custom_) map_->load(*custom_);
    else if (!map_->load(game::core::formalLevels.at(level_ - 1).map,error)) {
        smokeTrace("map failed");
        smokeTrace(error.c_str());
        label("地图加载失败：" + error,18,{640,360},this,{180,20,20,255});
        addButton("返回",{640,290},[] { Director::getInstance()->replaceScene(open(Page::Mode)); });
        map_ = nullptr;
        return;
    }
    smokeTrace("map loaded");
    players_[0].position = map_->spawn();
    if (cooperative_) {
        const auto second = map_->cooperativeSpawn();
        if (!second) {
            label("此地图没有可达的第二出生点",20,{640,360},this);
            addButton("返回",{640,290},[] { Director::getInstance()->replaceScene(open(Page::Mode)); });
            map_ = nullptr;
            return;
        }
        players_[1].position = *second;
    }
    std::vector<StationSpec> specs;
    for (const auto& station : map_->stations()) specs.push_back({station.id,station.type,station.ingredient});
    auto live = std::make_unique<LivePresentationBridge>();
    try {
        if (custom_) live->startLevel("custom",game::editor::levelRules(*custom_),specs,custom_->playerCount);
        else if (page_ == Page::Tutorial) live->startTutorial(specs);
        else live->startLevel(level_,specs,cooperative_ ? 2 : 1);
    }
    catch (const std::exception& ex) {
        label("玩法逻辑初始化失败：" + std::string(ex.what()),17,{640,360},this,{180,20,20,255});
        addButton("返回",{640,290},[this] {
            if (custom_) Director::getInstance()->popScene();
            else Director::getInstance()->replaceScene(open(Page::Mode));
        });
        map_ = nullptr;
        return;
    }
    bridge_ = std::move(live);
    if (std::getenv("RESTAURANT_SMOKE_VIEW")) {
        for (const auto& station : map_->stations()) {
            const auto* selected = map_->targetAt(station.interaction);
            const auto line = std::to_string(station.id) + " -> " + (selected ? std::to_string(selected->id) : "none");
            smokeTrace(line.c_str());
        }
    }
    map_->setPosition(mapOrigin); map_->setScale(MAP_SCALE); addChild(map_,2);
    if (map_->hasMovingStation()) {
        const auto* smoke = std::getenv("RESTAURANT_SMOKE_VIEW");
        if (smoke && std::string_view(smoke).rfind("b7_",0) == 0) dynamicLayout_.emplace(71);
        else dynamicLayout_.emplace();
        landingMarker_ = DrawNode::create();
        map_->addChild(landingMarker_,40);
    }
    players_[0].position = map_->spawn();
    tutorialStartPosition_ = players_[0].position;
    for (int i=0; i<(cooperative_ ? 2 : 1); ++i) buildPlayer(i);
    hoverTip_ = Node::create(); map_->addChild(hoverTip_,80); hoverTip_->setVisible(false);
    hoverBackground_=ui::Scale9Sprite::create(Rect(12,8,56,24),uiRoot+"Tooltip.png");
    hoverBackground_->setContentSize({80,38}); hoverBackground_->getTexture()->setAliasTexParameters();
    hoverTip_->addChild(hoverBackground_);
    hoverLabel_ = label("",15,{0,0},hoverTip_);
    debugPlayer_ = DrawNode::create(); map_->addChild(debugPlayer_,110); debugPlayer_->setVisible(false);
    selectedDebugLabel_ = label("",12,{390,500},map_->debugNode(),{255,255,150,255});
    for (const auto& station : map_->stations()) {
        StationVisual visual;
        visual.id = station.id;
        visual.center = {station.bounds.getMidX(),station.bounds.getMidY()};
        if ((level_ == 5 || custom_) && (station.type == "ServingCounter" || station.type == "TakeawayServingCounter" ||
                           station.type == "PackagingCounter")) {
            const bool packaging = station.type == "PackagingCounter";
            auto* sign = label(packaging ? "打包台" : station.type == "ServingCounter" ? "堂食口" : "外带口",12,
                visual.center + Vec2(packaging ? -55.0F : 54.0F,0),
                map_,{255,238,204,255});
            sign->enableOutline({68,43,29,255},1);
            sign->setLocalZOrder(48);
        }
        auto* status = label("",11,{station.bounds.getMidX(),station.bounds.getMinY()-9},map_,{255,238,204,255});
        status->enableOutline({68,43,29,255},1);
        status->setLocalZOrder(60);
        status->setVisible(false);
        visual.status = status;
        visual.item = Sprite::create(itemIcon("RAW_TOMATO"));
        visual.item->setScale(0.30F); visual.item->setPosition(visual.center); visual.item->setVisible(false);
        map_->addChild(visual.item,55);
        visual.badge = label("",13,visual.center + Vec2(14,10),map_);
        visual.badge->setLocalZOrder(66);
        visual.badge->enableOutline({255,248,228,255},2);
        visual.effect = Sprite::create("assets/slopbot-cooking/anim_4x/steam_00.png");
        visual.effect->setScale(0.32F); visual.effect->setPosition(visual.center + Vec2(0,14)); visual.effect->setVisible(false);
        map_->addChild(visual.effect,57);
        visual.flame = Sprite::create("assets/slopbot-cooking/anim_4x/stove_flame_00.png");
        visual.flame->setScale(0.30F); visual.flame->setPosition(visual.center + Vec2(0,5)); visual.flame->setVisible(false);
        map_->addChild(visual.flame,56);
        visual.bar = DrawNode::create(); map_->addChild(visual.bar,65);
        stationVisuals_.push_back(visual);
    }

    // 九格快捷栏只从控制器快照读取物品、数量与选中索引，UI 不维护物品副本。
    uiPanel(this,{1090,339},{335,650});
    const bool tutorialHud = page_ == Page::Tutorial;
    auto* title = label(custom_ ? custom_->name : std::string(game::core::formalLevels.at(level_ - 1).title).substr(4),
          27,{1080,tutorialHud ? 638.0F : 649.0F},this);
    if (title->getContentSize().width > 298) title->setScale(298 / title->getContentSize().width);
    timeLabel_ = label("",23,{1080,tutorialHud ? 602.0F : 611.0F},this);
    scoreLabel_ = label("",19,{1080,tutorialHud ? 571.0F : 582.0F},this);
    scoreDeltaLabel_ = label("",15,{1203,580},this,{45,110,62,255});
    scoreDeltaLabel_->enableOutline({255,248,228,255},1);
    scoreDeltaLabel_->setVisible(false);
    comboLabel_ = label("订单",16,{1080,540},this,{132,91,55,255});
    starProgressLabel_ = label("",14,{1080,559},this);
    comboBar_ = DrawNode::create();
    addChild(comboBar_);
    for (int i=0;i<3;++i) {
        const float top = ORDER_FIRST_TOP - static_cast<float>(i) * ORDER_CARD_STEP;
        uiPanel(this,{1092,top-80},{300,160},"Panel_Inset");
    }
    orderHoverTip_ = Node::create(); addChild(orderHoverTip_,80); orderHoverTip_->setVisible(false);
    auto* orderHoverBackground=ui::Scale9Sprite::create(Rect(12,8,56,24),uiRoot+"Tooltip.png");
    orderHoverBackground->setContentSize({146,36}); orderHoverBackground->getTexture()->setAliasTexParameters();
    orderHoverTip_->addChild(orderHoverBackground);
    orderHoverLabel_ = label("",14,{0,0},orderHoverTip_);
    noticeNode_ = Node::create();
    noticeNode_->setCascadeOpacityEnabled(true);
    noticeNode_->setVisible(false);
    const bool tutorial = page_ == Page::Tutorial;
    noticeNode_->setPosition({480,tutorial ? 704.0F : 688.0F});
    addChild(noticeNode_,43);
    uiPanel(noticeNode_,{0,0},{552,tutorial ? 24.0F : 50.0F},"Panel_Inset");
    noticeTitle_ = label("",tutorial ? 16.0F : 21.0F,{0,tutorial ? 0.0F : 6.0F},noticeNode_);
    noticeTitle_->setHorizontalAlignment(TextHAlignment::CENTER);
    noticeMark_ = DrawNode::create();
    noticeNode_->addChild(noticeMark_);
    noticeDetail_ = label("",14,{0,-13},noticeNode_);
    noticeDetail_->setVisible(!tutorial);
    addIconButton("?","玩法参考",{1177,685},[this] { showHelp(); });
    addIconButton("Ⅱ","暂停",{1225,685},[this] { setPaused(true); });
    if (page_ == Page::Tutorial) {
        tutorialHighlight_ = DrawNode::create(); map_->addChild(tutorialHighlight_,90);
        auto* strip=uiPanel(this,{474,666},{720,64},"Panel_Inset");
        if (strip) strip->setLocalZOrder(40);
        tutorialLabel_=label("",20,{390,666},this,{84,55,35,255});
        tutorialLabel_->setLocalZOrder(41);
        tutorialHintLabel_=label("",16,{390,660},this,{139,91,57,255});
        tutorialHintLabel_->setLocalZOrder(41);
        auto* skipArt=ui::Scale9Sprite::create(Rect(12,8,72,16),uiRoot+"Button_Normal.png");
        skipArt->setContentSize({113,39}); skipArt->getTexture()->setAliasTexParameters();
        label("跳过教学",17,{56,19},skipArt);
        auto* skip=MenuItemSprite::create(skipArt,nullptr,[](Ref*) {
            Director::getInstance()->replaceScene(RestaurantScene::open(Page::Playing,1));
        });
        auto* skipMenu=Menu::create(skip,nullptr); skipMenu->setPosition({765,666}); addChild(skipMenu,42);
        refreshTutorial();
    }

    auto* mouse = EventListenerMouse::create();
    mouse->onMouseMove = [this](EventMouse* event) {
        if (!map_ || paused_) return;
        // 订单食材图标悬浮时显示菜谱要求的实际加工状态。
        const auto screen = event->getLocationInView();
        orderHoverTip_->setVisible(false);
        for (const auto& entry : orderCards_) {
            const auto& card = entry.second;
            const float top = ORDER_FIRST_TOP - static_cast<float>(card.slot) * ORDER_CARD_STEP;
            const auto& requirements = card.order.requirements;
            for (std::size_t j=0;j<requirements.size();++j) {
                const float x = 978.0F;
                const float y = top-orderRowOffset(requirements.size(),j);
                if (Rect(x-16,y-13,32,26).containsPoint(screen)) {
                    orderHoverLabel_->setString(requirements[j].requiredName);
                    // 提示放在订单栏左侧，不盖住菜名、时限和加工流程。
                    orderHoverTip_->setPosition({847.0F,screen.y});
                    orderHoverTip_->setVisible(true);
                }
            }
        }
        // Desktop GLView 已把鼠标坐标换算到设计分辨率的左下原点。
        const auto local = map_->convertToNodeSpace(event->getLocationInView());
        const auto* station = map_->hoveredAt(local);
        hoveredStationId_ = station ? station->id : 0;
        hoverTip_->setVisible(station != nullptr);
        if (station) {
            std::string name = station->name;
            const auto& state = bridge_->snapshot();
            auto found = std::find_if(state.stations.begin(),state.stations.end(),[station](const StationViewData& value){return value.stationId == station->id;});
            if (found != state.stations.end() && !found->item.empty()) name += " · " + found->item;
            hoverLabel_->setString(name);
            fitTip(hoverBackground_,hoverLabel_);
            hoverTip_->setPosition({station->bounds.getMidX(),station->bounds.getMaxY()+22});
        }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(mouse,this);
    updateHud(); updateTarget();
}
void RestaurantScene::buildPlayer(int index) {
    auto& runtime = players_[index];
    const auto visibleOrigin = Director::getInstance()->getVisibleOrigin();
    const auto visibleSize = Director::getInstance()->getVisibleSize();
    const float left = std::max(kitchenPanel.getMinX(),visibleOrigin.x);
    const float right = std::min(kitchenPanel.getMaxX(),visibleOrigin.x + visibleSize.width);
    const auto strip = cooperative_ ? cooperativeHotbar(left,right-left,index) : InventoryStrip{246,56,0,1};
    const float scale = strip.scale;
    constexpr float y = 41.0F;
    const float promptX = !cooperative_ ? 480.0F : index==0 ? 245.0F : 690.0F;
    runtime.actor = Node::create(); map_->addChild(runtime.actor,50);
    // 两关分别显示对应厨师熊头像。头像图片为 265×253，统一显示为约 48×46 地图像素。
    auto* avatar=Sprite::create((cooperative_ ? index==0 : level_==1) ? "assets/characters/bear_brown_head.png"
                                           : "assets/characters/bear_cream_head.png");
    if (avatar) {
        avatar->getTexture()->setAliasTexParameters();
        avatar->setScale(0.18F); avatar->setPosition({0,7});
        runtime.actor->addChild(avatar);
    }
    runtime.actor->setPosition(runtime.position);
    runtime.heldSprite = Sprite::create(itemIcon("RAW_TOMATO"));
    // Cocos Y 轴向上；负 Y 是屏幕下方的玩家侧。把盘中成品等手持物移到头像前方，
    // 与头像底边留出间距，不更改玩家坐标、碰撞或工位判定。
    runtime.heldSprite->setScale(0.32F); runtime.heldSprite->setPosition({0,-35}); runtime.heldSprite->setVisible(false);
    runtime.actor->addChild(runtime.heldSprite,2);
    runtime.heldLabel = label("",11,{0,-55},runtime.actor,{255,242,214,255});
    runtime.heldBadge = label("",13 * scale,{17,-25},runtime.actor);
    runtime.heldBadge->setLocalZOrder(3);
    runtime.heldBadge->enableOutline({255,248,228,255},2);
    // E 提示跟随交互点，悬浮名称仅在鼠标进入工位时显示。
    runtime.interactionTip = Node::create(); map_->addChild(runtime.interactionTip,70); runtime.interactionTip->setVisible(false);
    panel(runtime.interactionTip,{-11,-10},{11,10},{0.98F,0.94F,0.85F,0.58F});
    label(index==0 ? "E" : "J",14,{0,0},runtime.interactionTip);
    runtime.interactionTip->setCascadeOpacityEnabled(true);
    if (cooperative_) {
        auto* tag = label(index==0 ? "P1" : "P2",15,{0,35},runtime.actor,index==0 ? Color4B(255,216,104,255) : Color4B(169,221,255,255));
        tag->enableOutline({62,44,34,255},2);
        label(index==0 ? "P1" : "P2",17,{strip.tag,y},this,index==0 ? Color4B(156,76,23,255) : Color4B(49,104,155,255))->setLocalZOrder(32);
    }
    for (int i=0;i<9;++i) {
        const float x = strip.firstSlot + i * strip.pitch;
        runtime.slots[i] = Sprite::create(uiRoot+"Slot.png");
        runtime.slots[i]->setPosition({x,y});
        runtime.slots[i]->setScale(scale);
        runtime.slots[i]->getTexture()->setAliasTexParameters();
        addChild(runtime.slots[i],29);
        runtime.frames[i] = DrawNode::create(); addChild(runtime.frames[i],30);
        runtime.icons[i] = Sprite::create(itemIcon("RAW_TOMATO"));
        runtime.icons[i]->setScale(0.40F * scale); runtime.icons[i]->setPosition({x,y}); runtime.icons[i]->setVisible(false);
        addChild(runtime.icons[i],31);
        runtime.counts[i] = label("",13.0F,{x+16*scale,y-17*scale},this,{76,45,27,255});
        runtime.counts[i]->setLocalZOrder(32);
        runtime.badges[i] = label("",13 * scale,{x+14*scale,y+15*scale},this,{145,55,28,255});
        runtime.badges[i]->setLocalZOrder(32);
        runtime.badges[i]->enableOutline({255,248,228,255},2);
        const auto slotNumber = cooperative_ ? Vec2(x-16*scale,y+14*scale) : Vec2(x-17,y+17);
        label(std::to_string(i+1),cooperative_ ? 14.0F : 11.0F,slotNumber,this,{82,51,34,255})->setLocalZOrder(32);
    }

    runtime.feedback = label("",17,{promptX,87},this,{150,64,45,255});
    runtime.feedback->setLocalZOrder(35);
    runtime.feedback->setHorizontalAlignment(TextHAlignment::CENTER);
    runtime.feedback->enableOutline({255,242,214,255},1);
    runtime.prompt = label("",16,{promptX,110},this,{54,78,49,255});
    runtime.prompt->setLocalZOrder(34);
    runtime.prompt->enableOutline({255,248,228,255},2);
}
void RestaurantScene::buildResult() {
    menuBackground(this,true);
    const bool success = nextResult_.targetReached;
    const char* titles[] = {"明天再努力！","初露锋芒！","生意不错！","满星小厨！"};
    const char* subtitles[] = {"今天的厨房有些冷清呢","小小的进步，也是成长",
                               "离满星小厨又近了一步","今天也是大获成功的一天"};
    uiPanel(this,{640,360},{795,585});
    uiPanel(this,{640,554},{590,95},"Panel_Inset");
    label("打烊啦！",16,{640,585},this);
    label(titles[nextResult_.stars],36,{640,555},this,
        success ? Color4B(103,125,55,255) : Color4B(115,85,58,255));
    label(subtitles[nextResult_.stars],17,{640,523},this,{130,90,60,255});
    for (int i=0;i<3;++i) {
        const bool filled = i < nextResult_.stars;
        auto* star = label(filled ? "★" : "☆",37,{552.0F+i*88.0F,482},this,
                           filled ? Color4B(224,159,48,255) : Color4B(153,116,80,255));
        if (filled) {
            star->runAction(RepeatForever::create(Sequence::create(
                ScaleTo::create(0.55F,1.18F),ScaleTo::create(0.55F,1.0F),nullptr)));
        }
    }
    resultScoreLabel_ = label("最终分数 0 / " + std::to_string(nextResult_.target),29,{640,416},this);
    const int finalScore = nextResult_.score;
    const int targetScore = nextResult_.target;
    schedule([this,finalScore,targetScore](float dt) {
        resultCountTime_ += dt;
        const int shown = static_cast<int>(std::round(finalScore*std::min(1.0F,resultCountTime_/0.9F)));
        resultScoreLabel_->setString("最终分数 " + std::to_string(shown) + " / " + std::to_string(targetScore));
    },0.02F,"score-count");
    const auto& score = nextResult_;
    label(nextStarText(score),19,{640,382},this);
    label("完成订单  " + std::to_string(score.completed),21,{506,345},this);
    label("超时订单  " + std::to_string(score.expired),21,{774,345},this);
    label("烧焦次数  " + std::to_string(score.burned),21,{506,312},this);
    label("最高连击  " + std::to_string(score.maxCombo),21,{774,312},this);
    label("急单奖励 +" + std::to_string(score.totalRushBonus) + "  ·  连击奖励 +" +
          std::to_string(score.totalComboBonus),17,{640,273},this);
    const int currentLevel = level_;
    addButton("重新开始",{640,224},[this,currentLevel] { Director::getInstance()->replaceScene(open(Page::Playing,currentLevel,{},cooperative_,custom_)); });
    if (custom_) {
        addButton("返回编辑器",{640,156},[] { Director::getInstance()->popScene(); },23);
    } else {
        addButton("关卡选择",{490,156},[this] { Director::getInstance()->replaceScene(open(Page::Select,level_,{},cooperative_)); },23);
        addButton("主菜单",{790,156},[] { Director::getInstance()->replaceScene(RestaurantScene::open(Page::Menu)); },23);
    }
}
void RestaurantScene::showHelp() {
    if (!map_) return;
    if (!paused_) setPaused(true);
    if (!pauseOverlay_) return;
    pauseOverlay_->removeAllChildren();
    panel(pauseOverlay_,{0,0},{1280,720},{0.12F,0.09F,0.07F,0.70F});
    uiPanel(pauseOverlay_,{640,360},{655,545});
    label("玩法参考",43,{640,554},pauseOverlay_);
    if (level_ >= 3)
        label(level_ <= 4 ? "切好番茄 → 烘烤 → 7 秒内取走 → 装盘" :
            "烘烤后装盘 · 纸袋订单还需打包，再到外带口",17,{640,505},pauseOverlay_);
    if (level_ == 3 || level_ == 4) {
        orderIcon(pauseOverlay_,ovenArt,28,{417,505});
        orderIcon(pauseOverlay_,itemIcon("DISH_D08"),28,{863,505});
    } else if (level_ == 5) {
        orderIcon(pauseOverlay_,packingArt,28,{390,505});
        orderIcon(pauseOverlay_,takeawayArt,28,{890,505});
    }
    if (cooperative_) {
        label("P1  WASD 移动 · E 交互 · F 确认 · R 撤回",20,{640,461},pauseOverlay_);
        label("主键盘 1–9 选择 P1 物品格",18,{640,417},pauseOverlay_);
        label("P2  方向键移动 · J 交互 · K 确认 · L 撤回",20,{640,357},pauseOverlay_);
        label("右侧数字小键盘 1–9 选择 P2 物品格",18,{640,313},pauseOverlay_);
        label("建议开启 Num Lock",16,{640,282},pauseOverlay_);
        label("两人共用厨房和订单 · Esc 暂停",18,{640,248},pauseOverlay_);
        menuButton(pauseOverlay_,"button_return","返回",{640,173},[this] {
            setPaused(false);
        },22,{220,56});
        return;
    }
    const auto key=[](Node* parent,const char* name,Vec2 at) {
        auto* icon=Sprite::create(uiRoot+"key_"+name+".png");
        if (icon) { icon->getTexture()->setAliasTexParameters(); icon->setScale(1.8F); icon->setPosition(at); parent->addChild(icon); }
    };
    // 每条提示使用统一的起点和行距；键帽来自现有键盘素材包。
    auto* bullets=DrawNode::create(); pauseOverlay_->addChild(bullets);
    for (float y : {443.0F,398.0F,353.0F,308.0F,263.0F,218.0F})
        bullets->drawSolidCircle({379,y},4.0F,0,12,{0.55F,0.39F,0.24F,1.0F});
    key(pauseOverlay_,"W",{435,454});
    key(pauseOverlay_,"A",{412,430}); key(pauseOverlay_,"S",{435,430}); key(pauseOverlay_,"D",{458,430});
    auto leftLine=[this](const std::string& text,float y,float size=18.0F) {
        auto* line=label(text,size,{400,y},pauseOverlay_);
        line->setAnchorPoint({0.0F,0.5F});
    };
    auto* movement=label("移动",20,{489,443},pauseOverlay_);
    movement->setAnchorPoint({0.0F,0.5F});
    leftLine("1–9  选择物品格；同类每格最多 3 件",398,18);
    leftLine("E  拾取、放入、取回与交付；一次一件",353,17);
    leftLine("冷食：放入装盘台 → F 确认 → 取回交付",308,17);
    leftLine("热食：放入炉灶 → F 确认加热 → 取回交付",263,17);
    leftLine("R  撤回最后一件食材；焦菜请丢入垃圾桶",218,17);
    auto art=[](const char* suffix) {
        auto* sprite=ui::Scale9Sprite::create(Rect(12,8,72,16),uiRoot+suffix+".png");
        sprite->setContentSize({230,55}); sprite->getTexture()->setAliasTexParameters();
        label("返回游戏",24,{115,27},sprite);
        return sprite;
    };
    auto* item=MenuItemSprite::create(art("Button_Normal"),art("Button_Pressed"),
        [this](Ref*) { setPaused(false); });
    auto* menu=Menu::create(item,nullptr); menu->setPosition({640,160}); pauseOverlay_->addChild(menu);
}
void RestaurantScene::setPaused(bool paused) {
    if (!inKitchen() || !map_ || paused_ == paused) return;
    const bool escapeHeld = players_[0].keys.count(EventKeyboard::KeyCode::KEY_ESCAPE) != 0;
    paused_ = paused; clearInput();
    if (escapeHeld) players_[0].keys.insert(EventKeyboard::KeyCode::KEY_ESCAPE);
    if (paused_) bridge_->pause(); else bridge_->resume();
    AudioManager::instance().setGamePaused(paused_);
    if (pauseOverlay_) { pauseOverlay_->removeFromParent(); pauseOverlay_ = nullptr; }
    if (!paused_) return;
    for (int index=0; index<(cooperative_ ? 2 : 1); ++index) {
        auto& runtime = players_[index];
        runtime.interactionTip->stopAllActions();
        runtime.interactionTip->setVisible(false);
        runtime.tipVisible = false;
        runtime.prompt->setVisible(false);
    }
    hoverTip_->setVisible(false);
    pauseOverlay_ = Node::create(); addChild(pauseOverlay_,100);
    panel(pauseOverlay_,{0,0},{1280,720},{0.12F,0.09F,0.07F,0.70F});
    uiPanel(pauseOverlay_,{640,360},{555,520});
    label("已暂停",44,{640,537},pauseOverlay_);
    auto button = [this](const std::string& text, float y, std::function<void()> action) {
        auto state = [&text](const char* name) {
            auto* art=ui::Scale9Sprite::create(Rect(12,8,72,16),uiRoot+name+".png");
            art->setContentSize({240,58}); art->getTexture()->setAliasTexParameters();
            label(text,24,{120,29},art);
            return art;
        };
        auto* item=MenuItemSprite::create(state("Button_Normal"),state("Button_Hover"),state("Button_Pressed"),
            [action](Ref*) { AudioManager::instance().play(Sound::Click,true); action(); });
        auto* menu=Menu::create(item,nullptr); menu->setPosition({640,y}); pauseOverlay_->addChild(menu);
    };
    button("继续游戏",461,[this] { setPaused(false); });
    button("重新开始",388,[this] { Director::getInstance()->replaceScene(open(page_,level_,{},cooperative_,custom_)); });
    button("声音设置",315,[this] { showAudioSettings(); });
    if (custom_) {
        button("返回编辑器",242,[] { Director::getInstance()->popScene(); });
    } else {
        button("返回关卡选择",242,[this] { Director::getInstance()->replaceScene(open(Page::Select,level_,{},cooperative_)); });
        button("返回主菜单",169,[] { Director::getInstance()->replaceScene(RestaurantScene::open(Page::Menu)); });
    }
}
void RestaurantScene::showAudioSettings() {
    if (audioOverlay_) return;
    audioOverlay_ = Node::create();
    addChild(audioOverlay_,110);
    panel(audioOverlay_,{0,0},{1280,720},{0.12F,0.09F,0.07F,0.68F});
    uiPanel(audioOverlay_,{640,355},{570,470});
    label("声音设置",40,{640,539},audioOverlay_);
    auto* inputBlocker = EventListenerTouchOneByOne::create();
    inputBlocker->setSwallowTouches(true);
    inputBlocker->onTouchBegan = [](Touch*, Event*) { return true; };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(inputBlocker,audioOverlay_);
    auto& audio = AudioManager::instance();
    const auto slider = [this,&audio](const char* caption, float y, int AudioSettings::* field) {
        label(caption,20,{475,y},audioOverlay_);
        const int value = audio.settings().*field;
        auto* number = label(std::to_string(value) + "%",18,{812,y},audioOverlay_);
        auto* control = ui::Slider::create();
        control->setScale9Enabled(true);
        control->loadBarTexture(uiRoot + "Panel_Inset.png");
        control->setContentSize({225,20});
        control->loadSlidBallTextures(uiRoot + "Button_Round_Normal.png",uiRoot + "Button_Round_Pressed.png","");
        control->setPosition({650,y});
        control->setPercent(value);
        control->addEventListener([field,number](Ref* sender, ui::Slider::EventType type) {
            if (type != ui::Slider::EventType::ON_PERCENTAGE_CHANGED) return;
            auto& manager = AudioManager::instance();
            auto settings = manager.settings();
            settings.*field = static_cast<ui::Slider*>(sender)->getPercent();
            manager.setSettings(settings);
            number->setString(std::to_string(settings.*field) + "%");
        });
        audioOverlay_->addChild(control);
    };
    slider("主音量",462,&AudioSettings::master);
    slider("背景音乐",400,&AudioSettings::music);
    slider("音效",338,&AudioSettings::effects);
    auto* mute = Label::createWithTTF(audio.settings().muted ? "静音：开" : "静音：关",pixelFont,21);
    mute->setTextColor({72,43,29,255});
    auto* toggle = MenuItemLabel::create(mute,[mute](Ref*) {
        auto& manager = AudioManager::instance();
        auto settings = manager.settings();
        settings.muted = !settings.muted;
        manager.setSettings(settings);
        mute->setString(settings.muted ? "静音：开" : "静音：关");
        manager.play(Sound::Click,true);
    });
    auto* toggleMenu = Menu::create(toggle,nullptr);
    toggleMenu->setPosition({640,264});
    audioOverlay_->addChild(toggleMenu);
    menuButton(audioOverlay_,"button_return","返回",{640,177},[this] {
        audioOverlay_->removeFromParent();
        audioOverlay_ = nullptr;
    },22,{220,56});
}
void RestaurantScene::keyDown(EventKeyboard::KeyCode key) {
    using Key = EventKeyboard::KeyCode;
    if (audioOverlay_) return;
    const bool p2 = cooperative_ && (key == Key::KEY_UP_ARROW || key == Key::KEY_DOWN_ARROW ||
        key == Key::KEY_LEFT_ARROW || key == Key::KEY_RIGHT_ARROW || key == Key::KEY_J ||
        key == Key::KEY_K || key == Key::KEY_L);
    const int index = p2 ? 1 : 0;
    auto& runtime = players_[index];
    if (!runtime.keys.insert(key).second) return;
    if (key == Key::KEY_F12) {
        static int captureNumber = 0;
        char name[40]; std::snprintf(name,sizeof(name),"restaurant-shot-%02d.png",captureNumber++);
        utils::captureScreen(nullptr,name);
        return;
    }
    if (key == Key::KEY_ENTER && (page_ == Page::Menu || page_ == Page::Mode)) {
        Director::getInstance()->replaceScene(open(page_ == Page::Menu ? Page::Mode : Page::Select));
        return;
    }
    if (!inKitchen() || !bridge_ || !map_) return;
    if (key == Key::KEY_ESCAPE) { setPaused(!paused_); return; }
    if (paused_) return;

    if (key >= Key::KEY_1 && key <= Key::KEY_9) {
        const auto slot = static_cast<int>(key) - static_cast<int>(Key::KEY_1);
        if (cooperative_) {
            pendingCommands_.push_back({PresentationAction::Interact,0,1,false,game::core::InventorySelection{slot}});
        } else {
            bridge_->selectSlot(slot);
            if (page_ == Page::Tutorial) { tutorialUsedNumber_=true; refreshTutorial(); }
            updateHud();
        }
        return;
    }
    if (!cooperative_ && (key == Key::KEY_LEFT_ARROW || key == Key::KEY_RIGHT_ARROW)) {
        bridge_->selectSlot(bridge_->snapshot().selectedSlot + (key == Key::KEY_LEFT_ARROW ? -1 : 1));
        if (page_ == Page::Tutorial) refreshTutorial();
        updateHud();
        return;
    }
    if (key == Key::KEY_F3) {
        debug_ = !debug_;
        map_->debugNode()->setVisible(debug_);
        debugPlayer_->setVisible(debug_);
        return;
    }

    const bool interact = key == (p2 ? Key::KEY_J : Key::KEY_E);
    const bool confirm = key == (p2 ? Key::KEY_K : Key::KEY_F);
    if (!interact && !confirm && key != (p2 ? Key::KEY_L : Key::KEY_R)) return;
    updateTarget(index);
    if (!runtime.target) return;
    const auto& stations = bridge_->snapshot().stations;
    const auto targetId = runtime.target->id;
    const auto station = std::find_if(stations.begin(),stations.end(),[targetId](const StationViewData& view) {
        return view.stationId == targetId;
    });
    if (station == stations.end()) return;
    const auto type = station->type;
    const auto state = station->state;
    const auto action = interact ? std::optional{PresentationAction::Interact} : workshopAction(type,confirm);
    if (!action) return;
    if (cooperative_) {
        using game::core::StationState;
        const bool takeOnly = interact && (state == StationState::Ready || state == StationState::Burned ||
            state == StationState::DishReady || state == StationState::Processing);
        pendingCommands_.push_back({*action,targetId,index+1,takeOnly,{},runtime.target->layoutRevision});
        return;
    }
    const auto feedback = bridge_->submit(*action,targetId);
    handleFeedback(feedback,type,state);
    showFeedbackEvents();
    if (page_ == Page::Tutorial) tutorialAction(*action,targetId,feedback.applied);
    updateHud();
    updateNotice(0);
}

void RestaurantScene::handleFeedback(const PresentationFeedback& feedback, game::core::StationType type,
                                    game::core::StationState state) {
    using game::core::StationType;
    const int index = feedback.playerId - 1;
    auto& runtime = players_[index];
    const bool rejected = feedback.status == game::core::ActionStatus::Rejected;
    const bool repeated = rejected && runtime.rejectionCooldown > 0 &&
        feedback.stationId == runtime.lastRejectedStation && feedback.failureReason == runtime.lastRejection;
    auto& audio = AudioManager::instance();
    if (!repeated && feedback.show) setFeedback(feedback.message,index);
    else if (feedback.applied) runtime.feedback->setString("");
    if (rejected && !repeated) {
        runtime.lastRejectedStation = feedback.stationId;
        runtime.lastRejection = feedback.failureReason;
        runtime.rejectionCooldown = .65F;
        audio.play(Sound::Error);
    } else if (feedback.applied) {
        if (feedback.action == PresentationAction::ConfirmPlate) audio.play(Sound::Ready);
        else if (feedback.action == PresentationAction::ConfirmStove ||
        ((type == StationType::CuttingBoard || type == StationType::Oven || type == StationType::PackagingCounter) &&
         state == game::core::StationState::Idle))
            audio.play(Sound::Start);
        else if (type != StationType::ServingCounter && type != StationType::TakeawayServingCounter) audio.play(Sound::Pickup);
    }
}

void RestaurantScene::keyUp(EventKeyboard::KeyCode key) {
    for (auto& runtime : players_) runtime.keys.erase(key);
}

bool RestaurantScene::handleKeypadDigit(int digit,bool pressed) {
    if (!cooperative_ || page_ != Page::Playing) return false;
    if (!bridge_ || paused_ || audioOverlay_) return true;
    auto& down = keypadHeld_[digit-1];
    if (pressed && !down) pendingCommands_.push_back({PresentationAction::Interact,0,2,false,
        game::core::InventorySelection{digit-1}});
    down = pressed;
    return true;
}

void RestaurantScene::clearInput() {
    for (auto& runtime : players_) runtime.keys.clear();
    keypadHeld_.fill(false);
    pendingCommands_.clear();
}

void RestaurantScene::setFeedback(const std::string& text,int index) {
    auto& runtime = players_[index];
    if (!runtime.feedback) return;
    runtime.feedback->setString(cooperative_ ? "P" + std::to_string(index+1) + "：" + controlsForPlayer(text,index) : text);
    if (cooperative_) runtime.feedback->setScale(std::min(1.0F,410.0F / std::max(1.0F,runtime.feedback->getContentSize().width)));
    runtime.feedbackAge = 2.2F;
}
void RestaurantScene::showFeedbackEvents() {
    const auto events = bridge_->takeEvents();
    auto& audio = AudioManager::instance();
    bool expired = false;
    for (auto event = events.begin(); event != events.end(); ++event) {
        if (!notices_.acceptEvent(event->eventSeq)) continue;
        switch (event->type) {
        case PresentationEventType::OrderDelivered: {
            std::string detail = "基础 " + std::to_string(event->baseScore);
            if (event->isRush) detail += " · 急单 +" + std::to_string(event->rushAdjustedScore - event->baseScore);
            if (event->packageBonus > 0) detail += " · 外带 +" + std::to_string(event->packageBonus);
            if (event->comboBonus > 0) detail += " · 连击 +" + std::to_string(event->comboBonus);
            const auto message = cooperative_ ? "P" + std::to_string(event->playerId) + " · " + event->message : event->message;
            notices_.push({NoticeKind::Delivery,message,detail,1,event->scoreDelta});
            if (animationTime_ - scoreDeltaAt_ >= .80F) scoreDelta_ = 0;
            scoreDeltaAt_ = animationTime_;
            scoreDelta_ += event->scoreDelta;
            scoreDeltaLabel_->setString("+" + std::to_string(scoreDelta_));
            leaveOrderCard(*event);
            audio.play(Sound::Delivery);
            break;
        }
        case PresentationEventType::OrderExpired:
            notices_.push({NoticeKind::Expiry,event->message,{}});
            leaveOrderCard(*event);
            expired = true;
            break;
        case PresentationEventType::DishCookingFinished:
            if (std::none_of(event + 1, events.end(), [&](const PresentationEvent& later) {
                return later.type == PresentationEventType::DishBurned && later.stationId == event->stationId;
            })) {
                notices_.push({NoticeKind::Ready,event->message,{}});
                audio.play(Sound::Ready);
            }
            break;
        case PresentationEventType::PackagingFinished:
            notices_.push({NoticeKind::Ready,event->message,{}});
            audio.play(Sound::Ready);
            break;
        case PresentationEventType::ProcessingFinished:
            if (std::none_of(event + 1, events.end(), [&](const PresentationEvent& later) {
                return later.type == PresentationEventType::IngredientBurned && later.stationId == event->stationId;
            })) {
                if (event->itemId == "BAKED_TOMATO") notices_.push({NoticeKind::Ready,event->message,{}});
                audio.play(Sound::Ready);
            }
            break;
        case PresentationEventType::IngredientBurned:
        case PresentationEventType::DishBurned:
            notices_.push({NoticeKind::Burned,event->message,{}});
            audio.play(Sound::Burned);
            break;
        case PresentationEventType::LevelEnded: break;
        }
    }
    if (expired) {
        if (displayedCombo_ > 0 && bridge_->snapshot().combo == 0) setFeedback("订单超时 · 连击中断");
        audio.play(Sound::Expired);
    }
}
void RestaurantScene::tutorialAction(PresentationAction action, int stationId, bool applied) {
    if (!applied || page_ != Page::Tutorial) return;
    const bool use = action == PresentationAction::Interact;
    switch (tutorialStep_) {
    case TutorialStep::PickTomato:
        if (use && stationId == 101) { tutorialStartSlot_=bridge_->snapshot().selectedSlot; tutorialStep_=TutorialStep::SwitchSlot; }
        break;
    case TutorialStep::PutTomatoOnBoard:
        if (use && stationId == 201) tutorialStep_=TutorialStep::WaitTomato;
        break;
    case TutorialStep::TakeTomato:
        if (use && stationId == 201) tutorialStep_=TutorialStep::PlateTomato;
        break;
    case TutorialStep::PlateTomato:
        if (use && stationId == 203) tutorialStep_=TutorialStep::PickLettuce;
        break;
    case TutorialStep::PickLettuce:
        if (use && stationId == 102) tutorialStep_=TutorialStep::PutLettuceOnBoard;
        break;
    case TutorialStep::PutLettuceOnBoard:
        if (use && stationId == 201) tutorialStep_=TutorialStep::WaitLettuce;
        break;
    case TutorialStep::TakeLettuce:
        if (use && stationId == 201) tutorialStep_=TutorialStep::PlateLettuce;
        break;
    case TutorialStep::PlateLettuce:
        if (use && stationId == 203) tutorialStep_=TutorialStep::ConfirmCold;
        break;
    case TutorialStep::ConfirmCold:
        if (action == PresentationAction::ConfirmPlate && stationId == 203) tutorialStep_=TutorialStep::TakeCold;
        break;
    case TutorialStep::TakeCold:
        if (use && stationId == 203) tutorialStep_=TutorialStep::ServeCold;
        break;
    case TutorialStep::ServeCold:
        if (use && stationId == 301 && bridge_->snapshot().completed == 1)
            tutorialStep_=TutorialStep::PickEgg;
        break;
    case TutorialStep::PickEgg:
        if (use && stationId == 104) tutorialStep_=TutorialStep::SelectEgg;
        break;
    case TutorialStep::PutEggOnStove:
        if (use && stationId == 202) tutorialStep_=TutorialStep::ConfirmHot;
        break;
    case TutorialStep::ConfirmHot:
        if (action == PresentationAction::ConfirmStove && stationId == 202) tutorialStep_=TutorialStep::WaitHot;
        break;
    case TutorialStep::TakeHot:
        if (use && stationId == 202) tutorialStep_=TutorialStep::ServeHot;
        break;
    case TutorialStep::TakeBurned:
        if (use && stationId == 202) tutorialStep_=TutorialStep::TrashBurned;
        break;
    case TutorialStep::TrashBurned:
        if (use && stationId == 401) tutorialStep_=TutorialStep::PickEgg;
        break;
    case TutorialStep::ServeHot:
        if (use && stationId == 301 && bridge_->snapshot().completed == 2)
            tutorialStep_=TutorialStep::Done;
        break;
    default: break;
    }
    refreshTutorial();
}
void RestaurantScene::refreshTutorial() {
    if (page_ != Page::Tutorial || !bridge_ || !map_ || !tutorialLabel_) return;
    const auto& state=bridge_->snapshot();
    if (tutorialStep_ == TutorialStep::Move && players_[0].position.distance(tutorialStartPosition_) > 24)
        tutorialStep_=TutorialStep::PickTomato;
    if (tutorialStep_ == TutorialStep::SwitchSlot && tutorialUsedNumber_ &&
        state.selectedSlot != tutorialStartSlot_)
        tutorialStep_=TutorialStep::SelectTomato;
    if (tutorialStep_ == TutorialStep::SelectTomato &&
        state.inventory[state.selectedSlot].itemId == "RAW_TOMATO")
        tutorialStep_=TutorialStep::PutTomatoOnBoard;
    if (tutorialStep_ == TutorialStep::SelectEgg &&
        state.inventory[state.selectedSlot].itemId == "RAW_EGG")
        tutorialStep_=TutorialStep::PutEggOnStove;
    const auto stationReady=[&](int id) {
        const auto it=std::find_if(state.stations.begin(),state.stations.end(),
            [id](const StationViewData& value) { return value.stationId == id; });
        return it != state.stations.end() && it->ready;
    };
    if (tutorialStep_ == TutorialStep::WaitTomato && stationReady(201)) tutorialStep_=TutorialStep::TakeTomato;
    if (tutorialStep_ == TutorialStep::WaitLettuce && stationReady(201)) tutorialStep_=TutorialStep::TakeLettuce;
    if (tutorialStep_ == TutorialStep::WaitHot && stationReady(202)) tutorialStep_=TutorialStep::TakeHot;
    const auto stove=std::find_if(state.stations.begin(),state.stations.end(),
        [](const StationViewData& value) { return value.stationId == 202; });
    if ((tutorialStep_ == TutorialStep::WaitHot || tutorialStep_ == TutorialStep::TakeHot) &&
        stove != state.stations.end() && stove->burned)
        tutorialStep_=TutorialStep::TakeBurned;
    std::string message;
    std::string hint;
    int target=0;
    switch (tutorialStep_) {
    case TutorialStep::Move: message="WASD 移动到食材架"; target=101; break;
    case TutorialStep::PickTomato: message="到番茄架按 E 拾取番茄"; target=101; break;
    case TutorialStep::SwitchSlot: message="按数字键 1–9 切换一次物品格"; break;
    case TutorialStep::SelectTomato: message="选择装有番茄的物品格"; break;
    case TutorialStep::PutTomatoOnBoard: message="沙拉先切配：把番茄放到切菜板（E）"; target=201; break;
    case TutorialStep::WaitTomato: message="番茄切配中，留意切菜板进度条"; target=201; break;
    case TutorialStep::TakeTomato: message="切配完成，到切菜板按 E 取回"; target=201; break;
    case TutorialStep::PlateTomato: message="订单是盘子图标：到装盘台放入番茄（E）";
        hint="按 R 可以撤回最新装入的食材"; target=203; break;
    case TutorialStep::PickLettuce: message="到生菜架按 E 拾取生菜"; target=102; break;
    case TutorialStep::PutLettuceOnBoard: message="把生菜放到切菜板（E）"; target=201; break;
    case TutorialStep::WaitLettuce: message="生菜切配中，留意进度条"; target=201; break;
    case TutorialStep::TakeLettuce: message="按 E 取回切好的生菜"; target=201; break;
    case TutorialStep::PlateLettuce: message="到装盘台放入生菜（E）"; target=203; break;
    case TutorialStep::ConfirmCold: message="材料齐了，到装盘台按 F 确认"; target=203; break;
    case TutorialStep::TakeCold: message="沙拉已完成，按 E 取回成品"; target=203; break;
    case TutorialStep::ServeCold: message="带着沙拉到出餐口，按 E 交付"; target=301; break;
    case TutorialStep::PickEgg: message="下一单是热食：到鸡蛋架按 E 拾取"; target=104; break;
    case TutorialStep::SelectEgg: message="按数字键选中刚拾取的鸡蛋"; break;
    case TutorialStep::PutEggOnStove: message="订单是锅图标：到炉灶放入鸡蛋（E）";
        hint="按 R 可以撤回最新装入的食材"; target=202; break;
    case TutorialStep::ConfirmHot: message="到炉灶按 F 确认，开始加热"; target=202; break;
    case TutorialStep::WaitHot: message="留意炉灶进度条，熟了要及时取回"; target=202; break;
    case TutorialStep::TakeHot: message="煎蛋加热好了！到炉灶按 E 取走";
        hint="不及时取走会烧焦！"; target=202; break;
    case TutorialStep::TakeBurned: message="烧焦了！到炉灶按 E 取回"; target=202; break;
    case TutorialStep::TrashBurned: message="到垃圾桶按 E 丢弃，再煎一份"; target=401; break;
    case TutorialStep::ServeHot: message="带着一份煎蛋到出餐口，按 E 交付"; target=301; break;
    case TutorialStep::Done: message="教学完成，准备开张！"; break;
    }
    tutorialLabel_->setString(message);
    tutorialLabel_->setPositionY(hint.empty() ? 666.0F : 682.0F);
    tutorialHintLabel_->setString(hint);
    tutorialHintLabel_->setVisible(!hint.empty());
    tutorialLabel_->setScale(std::min(1.0F,530.0F/std::max(1.0F,tutorialLabel_->getContentSize().width)));
    tutorialHighlight_->clear();
    if (target) {
        const auto it=std::find_if(map_->stations().begin(),map_->stations().end(),
            [target](const FormalStation& station) { return station.id == target; });
        if (it != map_->stations().end()) {
            const auto bounds=it->bounds;
            tutorialHighlight_->drawRect({bounds.getMinX()-5,bounds.getMinY()-5},
                {bounds.getMaxX()+5,bounds.getMaxY()+5},{0.94F,0.76F,0.27F,1.0F});
        }
    }
}
void RestaurantScene::runTutorialSmoke() {
    // 验收驱动通过同一套按键入口提交真实控制器动作；只把玩家定位到目标工位旁，
    // 避免自动化测试依赖屏幕分辨率和逐帧键盘时序。
    const float initialTime=bridge_->snapshot().remaining;
    const std::string smokeView=std::getenv("RESTAURANT_SMOKE_VIEW") ?
        std::getenv("RESTAURANT_SMOKE_VIEW") : "";
    const bool burnRecovery=std::getenv("RESTAURANT_SMOKE_VIEW") &&
        std::string(std::getenv("RESTAURANT_SMOKE_VIEW")) == "tutorial_flow_burn";
    const auto checkpoint=[this,&smokeView](const char* name) {
        if (smokeView != name) return false;
        updateHud();
        scheduleOnce([smokeView](float) {
            utils::captureScreen([](bool success,const std::string& path) {
                smokeTrace(success ? "capture success" : "capture failed");
                smokeTrace(path.c_str()); Director::getInstance()->end();
            },"smoke-"+smokeView+".png");
        },0.2F,"tutorial-checkpoint-capture");
        return true;
    };
    auto press=[this](int id,EventKeyboard::KeyCode key) {
        const auto it=std::find_if(map_->stations().begin(),map_->stations().end(),
            [id](const FormalStation& station) { return station.id == id; });
        if (it == map_->stations().end()) return;
        players_[0].position=it->interaction;
        players_[0].actor->setPosition(players_[0].position);
        updateTarget();
        keyDown(key); keyUp(key);
    };
    players_[0].keys.insert(EventKeyboard::KeyCode::KEY_D);
    for (int i=0;i<5;++i) movePlayer(0.05F);
    players_[0].keys.clear(); refreshTutorial();
    press(101,EventKeyboard::KeyCode::KEY_E);
    keyDown(EventKeyboard::KeyCode::KEY_2); keyUp(EventKeyboard::KeyCode::KEY_2);
    keyDown(EventKeyboard::KeyCode::KEY_1); keyUp(EventKeyboard::KeyCode::KEY_1);
    press(201,EventKeyboard::KeyCode::KEY_E);
    bridge_->update(2.6F); refreshTutorial();
    press(201,EventKeyboard::KeyCode::KEY_E);
    const bool plateHintShown=tutorialStep_ == TutorialStep::PlateTomato &&
        tutorialHintLabel_->getString() == "按 R 可以撤回最新装入的食材";
    if (checkpoint("tutorial_plate_r")) return;
    press(203,EventKeyboard::KeyCode::KEY_E);
    press(102,EventKeyboard::KeyCode::KEY_E);
    press(201,EventKeyboard::KeyCode::KEY_E);
    bridge_->update(2.6F); refreshTutorial();
    press(201,EventKeyboard::KeyCode::KEY_E);
    press(203,EventKeyboard::KeyCode::KEY_E);
    press(203,EventKeyboard::KeyCode::KEY_F);
    press(203,EventKeyboard::KeyCode::KEY_E);
    if (checkpoint("tutorial_cold_take")) return;
    const bool coldStillPending=bridge_->snapshot().completed == 0 &&
        tutorialStep_ == TutorialStep::ServeCold;
    const bool coldDishOne=std::any_of(bridge_->snapshot().inventory.begin(),bridge_->snapshot().inventory.end(),
        [](const InventorySlotView& slot) { return slot.itemId == "DISH_D01" && slot.quantity == 1; });
    press(301,EventKeyboard::KeyCode::KEY_E);
    const bool coldNearServing=players_[0].target && players_[0].target->id == 301;
    const bool coldDelivered=bridge_->snapshot().completed == 1 &&
        tutorialStep_ == TutorialStep::PickEgg;
    const bool eggOrderOne=bridge_->snapshot().orders.size() == 1 &&
        bridge_->snapshot().orders.front().recipeId == "D03" &&
        bridge_->snapshot().orders.front().requirements.size() == 1 &&
        bridge_->snapshot().orders.front().requirements.front().quantity == 1;
    if (checkpoint("tutorial_cold_served")) return;
    press(104,EventKeyboard::KeyCode::KEY_E);
    for (int slot=0;slot<9;++slot) if (bridge_->snapshot().inventory[slot].itemId == "RAW_EGG") {
        const auto code=static_cast<EventKeyboard::KeyCode>(static_cast<int>(EventKeyboard::KeyCode::KEY_1)+slot);
        keyDown(code); keyUp(code); break;
    }
    const bool stoveHintShown=tutorialStep_ == TutorialStep::PutEggOnStove &&
        tutorialHintLabel_->getString() == "按 R 可以撤回最新装入的食材";
    if (checkpoint("tutorial_stove_r")) return;
    press(202,EventKeyboard::KeyCode::KEY_E);
    press(202,EventKeyboard::KeyCode::KEY_F);
    bridge_->update(burnRecovery ? 10.0F : 4.1F); refreshTutorial();
    if (checkpoint("tutorial_hot_ready")) return;
    if (burnRecovery) {
        press(202,EventKeyboard::KeyCode::KEY_E);
        press(401,EventKeyboard::KeyCode::KEY_E);
        press(104,EventKeyboard::KeyCode::KEY_E);
        press(202,EventKeyboard::KeyCode::KEY_E);
        press(202,EventKeyboard::KeyCode::KEY_F);
        bridge_->update(4.1F); refreshTutorial();
    }
    press(202,EventKeyboard::KeyCode::KEY_E);
    const bool hotDishOne=std::any_of(bridge_->snapshot().inventory.begin(),bridge_->snapshot().inventory.end(),
        [](const InventorySlotView& slot) { return slot.itemId == "DISH_D03" && slot.quantity == 1; });
    if (checkpoint("tutorial_hot_take")) return;
    press(301,EventKeyboard::KeyCode::KEY_E);
    refreshTutorial();
    const auto& state=bridge_->snapshot();
    const bool okay=plateHintShown && stoveHintShown && coldStillPending && coldDishOne &&
        coldNearServing && coldDelivered && eggOrderOne && hotDishOne &&
        tutorialStep_ == TutorialStep::Done && state.completed == 2 &&
        state.remaining == initialTime && state.expired == 0;
    std::ofstream(burnRecovery ? "tutorial-burn-trace.txt" : "tutorial-flow-trace.txt")
        << (okay ? "PASS" : "FAIL")
        << " completed=" << state.completed << " remaining=" << state.remaining
        << " initial=" << initialTime << " expired=" << state.expired
        << " coldPending=" << coldStillPending << " coldDelivered=" << coldDelivered
        << " coldDishOne=" << coldDishOne << " nearServing=" << coldNearServing
        << " eggOrderOne=" << eggOrderOne << " hotDishOne=" << hotDishOne
        << " plateHint=" << plateHintShown << " stoveHint=" << stoveHintShown
        << " step=" << static_cast<int>(tutorialStep_) << '\n';
    if (smokeView == "tutorial_hot_served") return; // 下一帧按正式逻辑进入第一关并截图。
    Director::getInstance()->end();
}
void RestaurantScene::runB2Smoke(const std::string& view) {
    if (view == "b2_audio_sfx") {
        for (const auto sound : {Sound::Click, Sound::Delivery, Sound::Error, Sound::Ready, Sound::Expired,
                                Sound::BurnWarning, Sound::Burned, Sound::Rush, Sound::Pickup, Sound::Start,
                                Sound::Win, Sound::Lose}) AudioManager::instance().play(sound);
        return;
    }
    if (view == "b2_audio_route" || view == "b2_audio_expansion_route") {
        auto& audio = AudioManager::instance();
        if (inKitchen()) {
            setPaused(true);
            setPaused(false);
        }
        smokeTrace(audio.hasActiveAudio() ?
            "BGM route voices PASS" : "BGM route voices FAIL");
        Scene* next = nullptr;
        if (page_ == Page::Menu) next = open(Page::Select);
        else if (page_ == Page::Select) next = open(Page::Tutorial);
        else if (page_ == Page::Tutorial) next = open(Page::Playing,1);
        else if (page_ == Page::Playing) {
            if (level_ == 1) next = open(Page::Playing,2);
            else if (view == "b2_audio_expansion_route" && level_ == 2) next = open(Page::Playing,3);
            else if (view == "b2_audio_expansion_route" && level_ == 3) next = open(Page::Playing,5,{},true);
            else next = open(Page::Result,level_);
        }
        if (next) Director::getInstance()->replaceScene(next);
        return;
    }
    if (view.rfind("b2_audio",0) == 0) {
        auto& audio = AudioManager::instance();
        if (view == "b2_audio_save" && std::getenv("RESTAURANT_SMOKE_WRITABLE")) {
            audio.setSettings({60,35,20,false});
            audio.setSettings({60,35,20,true});
        } else if (view == "b2_audio_load") {
            const auto settings = audio.settings();
            smokeTrace(settings.master == 60 && settings.music == 35 && settings.effects == 20 &&
                settings.muted && !audio.hasActiveAudio() ?
                "B2 audio settings PASS" : "B2 audio settings FAIL");
        } else {
            smokeTrace(audio.hasActiveAudio() ? "B2 audio engine active" : "B2 audio playback unconfirmed");
        }
        showAudioSettings();
        return;
    }
    if (!map_) return;
    if (view == "b2_small" || view == "b2_wide") {
        bridge_->update(view == "b2_small" ? 65.0F : 43.0F);
    } else if (view == "b2_rush") {
        std::vector<StationSpec> specs;
        for (const auto& station : map_->stations()) specs.push_back({station.id,station.type,station.ingredient});
        bool generated = false;
        for (int round = 0; round < 12 && !generated; ++round) {
            bridge_->startLevel(2,specs);
            bridge_->update(55);
            bridge_->takeEvents();
            generated = !newRushOrders(bridge_->snapshot().orders,{}).empty();
        }
        smokeTrace(generated ? "B2 rush PASS" : "B2 rush not generated");
        // 仅截图入口重开了桥接轮次，正式单局的序号仍由场景生命周期隔离。
        activeOrderIds_.clear();
    } else if (view == "b2_chopped") {
        for (int shelf : {101,102,103}) {
            const auto pickup = bridge_->submit(PresentationAction::Interact,shelf);
            bridge_->selectSlot(pickup.receivedSlot.value());
            bridge_->submit(PresentationAction::Interact,201);
            bridge_->update(2.6F);
            bridge_->submit(PresentationAction::Interact,201);
        }
        bridge_->submit(PresentationAction::Interact,202);
        const auto pickup = bridge_->submit(PresentationAction::Interact,103);
        bridge_->selectSlot(pickup.receivedSlot.value());
        bridge_->submit(PresentationAction::Interact,201);
        bridge_->update(2.6F);
        bridge_->submit(PresentationAction::Interact,201);
    } else if (view == "b2_warning" || view == "b2_burned") {
        using Key = EventKeyboard::KeyCode;
        const auto press = [this](int id, Key key) {
            const auto station = std::find_if(map_->stations().begin(),map_->stations().end(),[id](const FormalStation& candidate) {
                return candidate.id == id;
            });
            players_[0].position = station->interaction;
            players_[0].actor->setPosition(players_[0].position);
            keyDown(key);
            keyUp(key);
        };
        press(104,Key::KEY_E);
        press(202,Key::KEY_E);
        press(202,Key::KEY_R);
        const auto& withdrawn = bridge_->snapshot();
        const bool eggReturned = withdrawn.inventory[withdrawn.selectedSlot].itemId == "RAW_EGG";
        press(202,Key::KEY_E);
        press(202,Key::KEY_F);
        const auto& stations = bridge_->snapshot().stations;
        const auto stove = std::find_if(stations.begin(),stations.end(),[](const StationViewData& station) {
            return station.stationId == 202;
        });
        smokeTrace(eggReturned && stove->processing ? "B2.1 E/F/R PASS" : "B2.1 E/F/R FAIL");
        bridge_->update(view == "b2_warning" ? 7.25F : 9.0F);
    }
#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
    if (view == "b2_focus") {
        keyDown(EventKeyboard::KeyCode::KEY_D);
        const auto before = players_[0].position;
        _eventDispatcher->dispatchCustomEvent(GLViewImpl::EVENT_WINDOW_UNFOCUSED);
        _eventDispatcher->dispatchCustomEvent(GLViewImpl::EVENT_WINDOW_FOCUSED);
        movePlayer(.05F);
        smokeTrace(players_[0].keys.empty() && players_[0].position == before && !paused_ ?
            "B2 focus PASS" : "B2 focus FAIL");
    }
#endif
    updateTarget();
    showFeedbackEvents();
    updateHud();
    updateNotice(0);
}
void RestaurantScene::runCoopSmoke(const std::string& view) {
    using Key = EventKeyboard::KeyCode;
    if (view == "b4_roundtrip") {
        static bool restarted = false;
        if (page_ == Page::Playing && cooperative_) {
            if (!restarted) {
                bridge_->updateFrame(0,{{PresentationAction::Interact,104,1},{PresentationAction::Interact,104,2}});
                restarted = true;
                setPaused(true);
                Director::getInstance()->replaceScene(open(Page::Playing,level_,{},true));
            } else {
                const auto& state = bridge_->snapshot();
                const bool empty = state.players.size() == 2 && std::all_of(state.players.begin(),state.players.end(),[](const PlayerViewData& player) {
                    return player.selectedSlot == 0 && std::all_of(player.inventory.begin(),player.inventory.end(),
                        [](const InventorySlotView& slot) { return slot.quantity == 0; });
                });
                smokeTrace(empty && state.score == 0 ? "B4 restart PASS" : "B4 restart FAIL");
                Director::getInstance()->replaceScene(open(Page::Menu));
            }
        } else if (page_ == Page::Menu || page_ == Page::Mode) {
            keyDown(Key::KEY_ENTER);
        } else if (page_ == Page::Select) {
            Director::getInstance()->replaceScene(open(Page::Playing,2,{},cooperative_));
        } else {
            keyDown(Key::KEY_3); keyUp(Key::KEY_3);
            const bool mainRow = bridge_->snapshot().selectedSlot == 2;
            keyDown(Key::KEY_LEFT_ARROW); keyUp(Key::KEY_LEFT_ARROW);
            smokeTrace(!cooperative_ && bridge_->snapshot().players.size() == 1 && !players_[1].actor &&
                mainRow && bridge_->snapshot().selectedSlot == 1 ?
                "B4 single round-trip PASS" : "B4 single round-trip FAIL");
        }
        return;
    }
    if (!map_ || !bridge_ || !cooperative_) { smokeTrace("B4 coop FAIL"); return; }
    const auto initial1 = players_[0].position;
    const auto initial2 = players_[1].position;
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    const auto hwnd = glfwGetWin32Window(static_cast<GLViewImpl*>(Director::getInstance()->getOpenGLView())->getWindow());
    const auto nativeKey = [hwnd](WPARAM key,unsigned scan,bool down) {
        const unsigned flags = 1u | scan << 16 | (down ? 0u : 0xc0000000u);
        SendMessageW(hwnd,down ? WM_KEYDOWN : WM_KEYUP,key,static_cast<LPARAM>(flags));
    };
    const unsigned keypadScans[] = {0x4f,0x50,0x51,0x4b,0x4c,0x4d,0x47,0x48,0x49};
    const WPARAM offKeys[] = {VK_END,VK_DOWN,VK_NEXT,VK_LEFT,VK_CLEAR,VK_RIGHT,VK_HOME,VK_UP,VK_PRIOR};
    bool bothForms = true;
    for (int form : {0,1}) {
        for (int slot=0; slot<9; ++slot) {
            const int p1Slot = 8-slot;
            const int p2Before = bridge_->snapshot().players[1].selectedSlot;
            nativeKey('1'+p1Slot,static_cast<unsigned>(p1Slot+2),true);
            update(0);
            bothForms = bothForms && bridge_->snapshot().players[0].selectedSlot == p1Slot &&
                bridge_->snapshot().players[1].selectedSlot == p2Before;
            const auto key = form ? offKeys[slot] : static_cast<WPARAM>(VK_NUMPAD1+slot);
            nativeKey(key,keypadScans[slot],true);
            update(0);
            bothForms = bothForms && bridge_->snapshot().players[0].selectedSlot == p1Slot &&
                bridge_->snapshot().players[1].selectedSlot == slot && players_[1].keys.empty();
            nativeKey(key,keypadScans[slot],false);
            nativeKey('1'+p1Slot,static_cast<unsigned>(p1Slot+2),false);
        }
    }
    smokeTrace(bothForms ? "B41 Win32 keypad forms PASS" : "B41 Win32 keypad forms FAIL");
#else
    const bool bothForms = true;
#endif
    keyDown(Key::KEY_D);
    keyDown(Key::KEY_LEFT_ARROW);
    keyDown(Key::KEY_2);
    handleKeypadDigit(8,true);
    update(.025F);
    const bool movement = players_[0].position != initial1 && players_[1].position != initial2 &&
        initial1 != initial2 && map_->canOccupy(initial1,9) && map_->canOccupy(initial2,9);
    clearInput();
    keyDown(Key::KEY_U); keyUp(Key::KEY_U);
    keyDown(Key::KEY_O); keyUp(Key::KEY_O);
    update(0);
    const auto& bags = bridge_->snapshot().players;
    const bool selected = bags[0].selectedSlot == 1 && bags[1].selectedSlot == 7;
    keyDown(Key::KEY_1); keyUp(Key::KEY_1);
    handleKeypadDigit(1,true); handleKeypadDigit(1,false);
    update(0);
    const auto beforePause = bridge_->snapshot().remaining;
    keyDown(Key::KEY_ESCAPE);
    update(3);
    const bool frozen = paused_ && bridge_->snapshot().remaining == beforePause;
    keyUp(Key::KEY_ESCAPE);
    keyDown(Key::KEY_ESCAPE); keyUp(Key::KEY_ESCAPE);
    keyDown(Key::KEY_D);
    handleKeypadDigit(9,true);
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    _eventDispatcher->dispatchCustomEvent(GLViewImpl::EVENT_WINDOW_UNFOCUSED);
#else
    clearInput();
#endif
    const bool inputCleared = players_[0].keys.empty() && players_[1].keys.empty() && pendingCommands_.empty() &&
        std::none_of(keypadHeld_.begin(),keypadHeld_.end(),[](bool held) { return held; });

    const auto place = [this](int index,int id) {
        const auto station = std::find_if(map_->stations().begin(),map_->stations().end(),[id](const FormalStation& value) {
            return value.id == id;
        });
        auto& player = players_[index];
        player.position = station->interaction;
        player.actor->setPosition(player.position);
    };
    const auto press = [this,&place](int index,int id,Key key) {
        place(index,id);
        keyDown(key);
        keyUp(key);
        update(0);
    };
    const auto& orders = bridge_->snapshot().orders;
    const auto multi = std::find_if(orders.begin(),orders.end(),[](const OrderViewData& order) { return order.requirements.size() > 1; });
    if (multi == orders.end()) { smokeTrace("B4 coop FAIL no recipe"); return; }
    const auto order = *multi;
    const bool hot = order.finishStation == game::core::StationType::CookingStove;
    const int finish = hot ? 202 : 203;
    const std::unordered_map<std::string,int> shelves{{"RAW_TOMATO",101},{"RAW_LETTUCE",102},{"RAW_MUSHROOM",103},
        {"RAW_EGG",104},{"MILK",105},{"BREAD",106},{"CHEESE",107}};
    for (std::size_t i=0; i<order.requirements.size(); ++i) {
        const int index = static_cast<int>(i%2);
        const auto action = index==0 ? Key::KEY_E : Key::KEY_J;
        const auto& ingredient = order.requirements[i];
        press(index,shelves.at(ingredient.itemId),action);
        if (std::find(ingredient.steps.begin(),ingredient.steps.end(),"cut") != ingredient.steps.end()) {
            press(index,201,action);
            update(2.6F);
            press(index,201,action);
        }
        press(index,finish,action);
    }
    press(1,finish,Key::KEY_K);
    if (hot) update(6);
    press(0,finish,Key::KEY_E);
    press(0,301,Key::KEY_E);
    const auto& result = bridge_->snapshot();
    const bool served = result.completed == 1 && result.score == order.reward && result.combo == 1;
    bool combinedInputs = false;
    if (served) {
        place(0,101); place(1,102);
        const auto beforeP1 = players_[0].position;
        const auto beforeP2 = players_[1].position;
        keyDown(Key::KEY_1);
        handleKeypadDigit(1,true);
        keyDown(Key::KEY_D); keyDown(Key::KEY_RIGHT_ARROW);
        keyDown(Key::KEY_E); keyDown(Key::KEY_J);
        update(.015F);
        const auto& after = bridge_->snapshot().players;
        combinedInputs = players_[0].position != beforeP1 && players_[1].position != beforeP2 &&
            after[0].selectedSlot == 0 && after[1].selectedSlot == 0 &&
            after[0].inventory[0].itemId == "RAW_TOMATO" && after[1].inventory[0].itemId == "RAW_LETTUCE";
        clearInput();
        press(0,101,Key::KEY_E);
        press(1,102,Key::KEY_J);
        handleKeypadDigit(4,true); handleKeypadDigit(4,false);
        update(0);
    }
    smokeTrace(movement && selected && bothForms && frozen && inputCleared && combinedInputs && !paused_ && served ?
        "B4 coop PASS" : "B4 coop FAIL");
}
void RestaurantScene::movePlayer(float dt,int index) {
    using Key = EventKeyboard::KeyCode;
    auto& runtime = players_[index];
    const auto down = [&runtime](Key key) { return runtime.keys.count(key) ? 1.0F : 0.0F; };
    Vec2 direction(down(index==0 ? Key::KEY_D : Key::KEY_RIGHT_ARROW) - down(index==0 ? Key::KEY_A : Key::KEY_LEFT_ARROW),
                   down(index==0 ? Key::KEY_W : Key::KEY_UP_ARROW) - down(index==0 ? Key::KEY_S : Key::KEY_DOWN_ARROW));
    if (direction.isZero()) return;
    direction.normalize();
    const Vec2 delta = direction * (PLAYER_SPEED * std::min(dt,.05F));
    const auto horizontal = runtime.position + Vec2(delta.x,0);
    if (map_->canOccupy(horizontal,9)) runtime.position = horizontal;
    const auto vertical = runtime.position + Vec2(0,delta.y);
    if (map_->canOccupy(vertical,9)) runtime.position = vertical;
    runtime.actor->setPosition(runtime.position);
}
void RestaurantScene::updateTarget(int index) {
    auto& runtime = players_[index];
    runtime.target = map_->targetAt(runtime.position);
    const bool show = runtime.target && !paused_;
    if (show) {
        const auto approach = map_->approachFor(*runtime.target,runtime.position);
        if (approach) runtime.interactionTip->setPosition(*approach + Vec2(cooperative_ ? (index==0 ? -12.0F : 12.0F) : 0.0F,20));
    }
    if (show != runtime.tipVisible) {
        runtime.tipVisible = show;
        runtime.interactionTip->stopAllActions();
        if (show) {
            runtime.interactionTip->setVisible(true);
            runtime.interactionTip->setOpacity(0);
            runtime.interactionTip->runAction(FadeTo::create(.12F,170));
        } else {
            runtime.interactionTip->runAction(Sequence::create(FadeTo::create(.16F,0),Hide::create(),nullptr));
        }
    }
    if (index == 0) {
        if (selectedDebugLabel_) selectedDebugLabel_->setString(runtime.target ?
            "目标 " + std::to_string(runtime.target->id) : "目标 无");
        debugPlayer_->clear();
        if (debug_) debugPlayer_->drawCircle(runtime.position,9,0,24,false,Color4F::BLUE);
    }
}
void RestaurantScene::updateTargetPrompt(int index) {
    auto& runtime = players_[index];
    const auto& snapshot = bridge_->snapshot();
    const auto& view = snapshot.players[index];
    const auto& selected = view.inventory[view.selectedSlot];
    std::string prompt = itemStateBadge(selected.itemId) == "焦" ? "手持焦菜 · 送到垃圾桶" : "";
    if (runtime.target) {
        const auto id = runtime.target->id;
        const auto station = std::find_if(snapshot.stations.begin(),snapshot.stations.end(),[id](const StationViewData& station) {
            return station.stationId == id;
        });
        if (station != snapshot.stations.end()) {
            prompt = stationPrompt(*station,selected);
            if (itemStateBadge(selected.itemId) == "焦" && station->type != game::core::StationType::TrashBin)
                prompt += " · 手持焦菜请丢弃";
        }
    }
    runtime.prompt->setString(cooperative_ && !prompt.empty() ?
        "P" + std::to_string(index+1) + " · " + controlsForPlayer(prompt,index) : prompt);
    if (cooperative_) runtime.prompt->setScale(std::min(1.0F,410.0F / std::max(1.0F,runtime.prompt->getContentSize().width)));
    runtime.prompt->setVisible(!paused_ && !prompt.empty());
}
void RestaurantScene::updatePlayerHud(int index) {
    auto& runtime = players_[index];
    const auto& view = bridge_->snapshot().players[index];
    const auto& held = view.inventory[view.selectedSlot];
    runtime.heldLabel->setString(held.name);
    updateItemBadge(runtime.heldBadge,held.itemId);
    if (runtime.heldShown != held.itemId) { setIcon(runtime.heldSprite,held.itemId); runtime.heldShown = held.itemId; }
    for (int i=0;i<9;++i) {
        const auto& slot = view.inventory[i];
        const auto& center = runtime.slots[i]->getPosition();
        const float x = center.x, y = center.y;
        const float scale = runtime.slots[i]->getScale();
        auto* border = runtime.frames[i]; border->clear();
        runtime.slots[i]->setTexture(uiRoot + (i == view.selectedSlot && index==0 ? "Slot_Selected.png" : "Slot.png"));
        runtime.slots[i]->getTexture()->setAliasTexParameters();
        if (slot.itemId.rfind("DISH_",0) == 0 || slot.itemId.rfind("PACKED_DISH_",0) == 0) {
            border->drawRect({x-24*scale,y-23*scale},{x+24*scale,y+23*scale},{0.96F,0.76F,0.24F,1});
            border->drawRect({x-21*scale,y-20*scale},{x+21*scale,y+20*scale},{0.85F,0.57F,0.12F,1});
        }
        if (i == view.selectedSlot) {
            const auto color = index==0 ? Color4F(.95F,.55F,.14F,1) : Color4F(.23F,.56F,.87F,1);
            border->drawRect({x-25*scale,y-24*scale},{x+25*scale,y+24*scale},color);
            if (cooperative_) border->drawRect({x-23*scale,y-22*scale},{x+23*scale,y+22*scale},color);
        }
        if (runtime.shown[i] != slot.itemId) { setIcon(runtime.icons[i],slot.itemId); runtime.shown[i] = slot.itemId; }
        runtime.counts[i]->setString(slot.quantity > 1 ? std::to_string(slot.quantity) : "");
        updateItemBadge(runtime.badges[i],slot.itemId);
    }
    updateTargetPrompt(index);
}
bool RestaurantScene::pressStationForSmoke(int player, int id, EventKeyboard::KeyCode key) {
    const auto station = std::find_if(map_->stations().begin(),map_->stations().end(),
        [id](const auto& value) { return value.id == id; });
    if (station == map_->stations().end()) return false;
    auto& runtime = players_[player];
    runtime.position = station->interaction;
    runtime.actor->setPosition(runtime.position);
    const auto* target = map_->targetAt(runtime.position);
    if (!target || target->id != id || !map_->canOccupy(runtime.position,9)) return false;
    keyDown(key);
    keyUp(key);
    update(0);
    return true;
}
void RestaurantScene::runCustomSmoke(const std::string& view) {
    using Key = EventKeyboard::KeyCode;
    using game::core::FulfillmentType;
    const auto stationId = [this](const std::string& type,const std::string& ingredient = "") {
        const auto found = std::find_if(map_->stations().begin(),map_->stations().end(),[&](const auto& station) {
            return station.type == type && station.ingredient == ingredient;
        });
        return found == map_->stations().end() ? 0 : found->id;
    };
    const auto start = players_[0].position;
    keyDown(Key::KEY_D);
    update(.1F);
    keyUp(Key::KEY_D);
    if (players_[0].position.x <= start.x || map_->canOccupy({16,16},9)) {
        smokeTrace("B8 FAIL custom movement/collision"); return;
    }
    const bool baked = view == "b8_baking", packed = view == "b8_takeaway";
    const auto hasOrder = [&] {
        const auto& orders = bridge_->snapshot().orders;
        return std::any_of(orders.begin(),orders.end(),[&](const auto& order) {
            return order.recipeId == (baked ? "D07" : "D03") &&
                order.fulfillment == (packed ? FulfillmentType::Takeaway : FulfillmentType::DineIn);
        });
    };
    if (!hasOrder()) {
        const auto rules = game::editor::levelRules(*custom_);
        std::vector<StationSpec> specs;
        for (const auto& station : map_->stations()) specs.push_back({station.id,station.type,station.ingredient});
        auto& live = static_cast<LivePresentationBridge&>(*bridge_);
        for (int attempt=0; attempt<80 && !hasOrder(); ++attempt)
            live.startLevel("custom",rules,specs,custom_->playerCount);
        for (const auto& entry : orderCards_) entry.second.content->removeFromParent();
        orderCards_.clear();
        activeOrderIds_.clear();
    }
    if (!hasOrder()) { smokeTrace("B8 FAIL no matching order"); return; }
    const auto take = [this](int id) { return pressStationForSmoke(0,id,Key::KEY_E); };
    const int plate = stationId("PlatingCounter"), oven = stationId("Oven"), board = stationId("CuttingBoard");
    const int stove = stationId("CookingStove"), pack = stationId("PackagingCounter");
    const int receiver = cooperative_ ? 1 : 0;
    const auto collect = [this,receiver](int id) {
        return pressStationForSmoke(receiver,id,receiver ? Key::KEY_J : Key::KEY_E);
    };
    if (baked) {
        if (!take(stationId("IngredientShelf","TOMATO")) || !take(board)) { smokeTrace("B8 FAIL cut"); return; }
        update(2.5F);
        if (!take(board) || !take(oven)) { smokeTrace("B8 FAIL bake load"); return; }
        update(5);
        if (!take(oven) || !take(plate) || !pressStationForSmoke(0,plate,Key::KEY_F) || !take(plate)) {
            smokeTrace("B8 FAIL baked plate"); return;
        }
    } else {
        if (!take(stationId("IngredientShelf","EGG")) || !take(stove) ||
            !pressStationForSmoke(0,stove,Key::KEY_F)) { smokeTrace("B8 FAIL stove setup"); return; }
        const auto clock = bridge_->snapshot().remaining;
        setPaused(true);
        update(10);
        const bool frozen = bridge_->snapshot().remaining == clock;
        setPaused(false);
        update(4);
        if (!frozen || !collect(stove)) { smokeTrace("B8 FAIL pause or cooked item"); return; }
    }
    if (packed) {
        if (!take(pack)) { smokeTrace("B8 FAIL packing setup"); return; }
        update(2.5F);
        if (!take(pack)) { smokeTrace("B8 FAIL collecting package"); return; }
    }
    if (!collect(stationId(packed ? "TakeawayServingCounter" : "ServingCounter"))) {
        smokeTrace("B8 FAIL serving"); return;
    }
    const auto& result = bridge_->snapshot();
    if (result.completed != 1 || result.score < (baked ? 125 : packed ? 125 : 100) || result.stars != 3) {
        smokeTrace("B8 FAIL real score/stars"); return;
    }
    const auto message = "B8 " + std::string(baked ? "baked" : packed ? "takeaway" : cooperative_ ? "co-op" : "solo") +
        " delivered; score=" + std::to_string(result.score) + "; stars=3 PASS";
    smokeTrace(message.c_str());
    if (view == "b8_return") update(result.remaining);
}

void RestaurantScene::runMovingKitchenSmoke(const std::string& view) {
    using Key = EventKeyboard::KeyCode;
    const auto check = [](bool success, const char* message) { smokeTrace(success ? message : "B7 FAIL"); };
    if (view == "b7_a") return;
    const auto goTo = [this](int target) {
        for (int attempts=0; attempts<6 && dynamicLayout_->position()!=target; ++attempts)
            update(game::gameplay::DynamicLayout::cycleSeconds);
        return dynamicLayout_->position() == target;
    };
    if (view == "b7_b" || view == "b7_c") {
        check(goTo(view == "b7_b" ? 1 : 2),"B7 landing PASS");
        return;
    }
    if (view == "b7_warning") {
        update(20);
        check(dynamicLayout_->target() >= 0,"B7 warning PASS");
        return;
    }
    if (view == "b7_safety") {
        const auto findStove = [this] {
            const auto& stations = bridge_->snapshot().stations;
            return *std::find_if(stations.begin(),stations.end(),[](const auto& s) { return s.stationId == 202; });
        };
        const auto place = [this](int player,Vec2 point) {
            players_[player].position = point;
            players_[player].actor->setPosition(point);
        };
        const auto stovePoint = [this] {
            const auto& rect = map_->movingFootprint(dynamicLayout_->position());
            return Vec2(rect.getMidX(),rect.getMinY()-32);
        };
        update(18);
        if (!pressStationForSmoke(0,104,Key::KEY_E) || !pressStationForSmoke(0,202,Key::KEY_E) ||
            !pressStationForSmoke(0,202,Key::KEY_F)) { smokeTrace("B7 FAIL safety cooking setup"); return; }
        update(2);
        const auto target = dynamicLayout_->target();
        const auto& bounds = map_->movingFootprint(target);
        place(1,{bounds.getMidX(),bounds.getMidY()});
        setPaused(true);
        update(20);
        const bool pauseFrozen = dynamicLayout_->target() == target && findStove().processing;
        setPaused(false);
        update(4);
        check(pauseFrozen && dynamicLayout_->phase() == game::gameplay::DynamicLayout::Phase::Waiting &&
            dynamicLayout_->position() == 0 && findStove().ready,"B7 target occupied by P2, pause and ready PASS");

        place(1,*map_->cooperativeSpawn());
        place(0,stovePoint());
        keyDown(Key::KEY_E);
        keyUp(Key::KEY_E);
        update(.125F);
        const auto after = bridge_->snapshot();
        const bool bagsEmpty = std::all_of(after.players.begin(),after.players.end(),[](const auto& player) {
            return std::all_of(player.inventory.begin(),player.inventory.end(),[](const auto& slot) { return slot.quantity == 0; });
        });
        check(dynamicLayout_->position() == target && findStove().ready && bagsEmpty &&
            findStove().secondsUntilBurned && std::abs(*findStove().secondsUntilBurned-2.875F)<.01F,
            "B7 ready moved, stale command rejected, inventory unchanged PASS");
        update(24);
        check(dynamicLayout_->position() != target && findStove().burned &&
            pressStationForSmoke(1,202,Key::KEY_J),"B7 burned moved and retrievable by P2 PASS");
        return;
    }
    std::vector<StationSpec> specs;
    for (const auto& station : map_->stations())
        specs.push_back({station.id,station.type,station.ingredient});
    const auto hasOrders = [this] {
        const auto& orders = bridge_->snapshot().orders;
        const auto has = [&](const char* id) {
            return std::any_of(orders.begin(),orders.end(),[id](const auto& order) { return order.recipeId == id; });
        };
        return has("D03") && has("D07");
    };
    for (int attempt=0; attempt<100 && !hasOrders(); ++attempt)
        bridge_->startLevel(level_,specs,cooperative_ ? 2 : 1);
    if (!hasOrders()) { smokeTrace("B7 FAIL orders"); return; }

    const auto press = [this](int id) { return pressStationForSmoke(0,id,EventKeyboard::KeyCode::KEY_E); };
    const auto stove = [this] {
        const auto& stations = bridge_->snapshot().stations;
        return *std::find_if(stations.begin(),stations.end(),[](const auto& s) { return s.stationId == 202; });
    };
    const auto center = [](const Rect& rect) { return Vec2(rect.getMidX(),rect.getMidY()); };
    update(21);
    if (!press(104) || !press(202) || !pressStationForSmoke(0,202,Key::KEY_F)) { smokeTrace("B7 FAIL stove actions"); return; }
    update(3);
    check(dynamicLayout_->position()!=0 && map_->canOccupy(center(map_->movingFootprint(0)),9) &&
        !map_->canOccupy(center(map_->movingFootprint(dynamicLayout_->position())),9) && stove().processing,
        "B7 moved while cooking, collision transferred PASS");
    update(3);
    if (!stove().ready || !press(202) || !press(301)) { smokeTrace("B7 FAIL hot delivery"); return; }
    check(bridge_->snapshot().completed == 1,"B7 D03 delivered PASS");
    if (!press(101) || !press(201)) { smokeTrace("B7 FAIL cutting"); return; }
    update(2.5F);
    if (!press(201) || !press(204)) { smokeTrace("B7 FAIL oven"); return; }
    update(5);
    const int baker = cooperative_ ? 1 : 0;
    const Key take = cooperative_ ? Key::KEY_J : Key::KEY_E;
    const Key confirm = cooperative_ ? Key::KEY_K : Key::KEY_F;
    const auto bake = [this,baker](int id,Key key) { return pressStationForSmoke(baker,id,key); };
    check(bake(204,take) && bake(203,take) && bake(203,confirm) && bake(203,take) && bake(301,take) &&
        bridge_->snapshot().completed == 2 && bridge_->snapshot().score >= 225,"B7 D07 delivered PASS");
}

void RestaurantScene::runBakerySmoke(const std::string& view) {
    using Key = EventKeyboard::KeyCode;
    if (!map_ || !bridge_) { smokeTrace("B5 FAIL map"); return; }
    if (view == "b5_toast_help") { showHelp(); return; }
    const bool toast = view == "b5_toast_ready" || view == "b5_toast_held";
    const auto hasToastOrder = [this] {
        const auto& orders = bridge_->snapshot().orders;
        return std::any_of(orders.begin(),orders.end(),[](const auto& order) { return order.recipeId == "D08"; });
    };
    if (toast && !hasToastOrder()) {
        std::vector<StationSpec> specs;
        for (const auto& station : map_->stations())
            specs.push_back({station.id,station.type,station.ingredient});
        for (int attempt=0; attempt<20 && !hasToastOrder(); ++attempt)
            bridge_->startLevel(level_,specs);
        for (const auto& entry : orderCards_) entry.second.content->removeFromParent();
        orderCards_.clear();
        activeOrderIds_.clear();
    }
    const auto press = [this](int station) { return pressStationForSmoke(0,station,Key::KEY_E); };
    if (!press(101) || !press(201)) { smokeTrace("B5 FAIL prep target"); return; }
    update(2.5F);
    if (!press(201) || !press(204)) { smokeTrace("B5 FAIL oven target"); return; }
    update(view == "b5_burn" ? 12.0F : 5.0F);
    if (view == "b5_burn") {
        const auto& stations = bridge_->snapshot().stations;
        const auto oven = std::find_if(stations.begin(),stations.end(),[](const auto& station) { return station.stationId == 204; });
        smokeTrace(oven != stations.end() && oven->itemId == "BURNT_TOMATO" && oven->burned ? "B5 burn PASS" : "B5 burn FAIL");
        return;
    }
    const int player = cooperative_ ? 1 : 0;
    const auto interact = cooperative_ ? Key::KEY_J : Key::KEY_E;
    const auto confirm = cooperative_ ? Key::KEY_K : Key::KEY_F;
    const auto selected = [this,player] {
        const auto& bag = bridge_->snapshot().players[player];
        return bag.inventory[bag.selectedSlot].itemId;
    };
    const bool plated = pressStationForSmoke(player,204,interact) && selected() == "BAKED_TOMATO" &&
        pressStationForSmoke(player,203,interact);
    if (toast) {
        const bool finished = plated && hasToastOrder() &&
            press(106) && selected() == "BREAD" && press(203) &&
            press(107) && selected() == "CHEESE" && press(203) &&
            pressStationForSmoke(player,203,confirm);
        const auto& stations = bridge_->snapshot().stations;
        const bool ready = finished && std::any_of(stations.begin(),stations.end(),[](const auto& station) {
            return station.stationId == 203 && station.state == game::core::StationState::DishReady &&
                station.itemId == "DISH_D08";
        });
        const bool shown = ready && (view == "b5_toast_ready" || (press(203) && selected() == "DISH_D08"));
        smokeTrace(shown ? "D08 display PASS" : "D08 display FAIL");
        return;
    }
    const bool made = plated && pressStationForSmoke(player,203,confirm) &&
        pressStationForSmoke(player,203,interact) && selected() == "DISH_D07";
    smokeTrace(made ? "B5 bake PASS" : "B5 bake FAIL");
}
void RestaurantScene::runTakeawaySmoke(const std::string& view) {
    using Key = EventKeyboard::KeyCode;
    using game::core::FulfillmentType;
    if (!map_ || !bridge_) { smokeTrace("B6 FAIL map"); return; }
    const bool requested = view.rfind("b81_",0) == 0;
    const auto fulfillment = view.rfind("b81_dine",0) == 0 ? FulfillmentType::DineIn : FulfillmentType::Takeaway;
    const auto matches = [&](const auto& order) {
        return order.fulfillment == fulfillment && (!requested || order.recipeId.back() == view.back());
    };
    if (requested) {
        std::vector<StationSpec> specs;
        for (const auto& station : map_->stations()) specs.push_back({station.id,station.type,station.ingredient});
        const auto has = [&] {
            const auto& orders = bridge_->snapshot().orders;
            return std::any_of(orders.begin(),orders.end(),matches);
        };
        for (int attempt=0; attempt<160 && !has(); ++attempt)
            bridge_->startLevel(level_,specs,cooperative_ ? 2 : 1);
        for (const auto& card : orderCards_) card.second.content->removeFromParent();
        orderCards_.clear();
        activeOrderIds_.clear();
    }
    const auto& orders = bridge_->snapshot().orders;
    const auto takeaway = std::find_if(orders.begin(),orders.end(),matches);
    if (takeaway == orders.end()) { smokeTrace("B6 FAIL initial orders"); return; }
    const auto order = *takeaway;
    const bool hot = order.finishStation == game::core::StationType::CookingStove;
    const int finish = hot ? 202 : 203;
    const std::unordered_map<std::string,int> shelves{{"RAW_TOMATO",101},{"RAW_LETTUCE",102},{"RAW_MUSHROOM",103},
        {"RAW_EGG",104},{"MILK",105},{"BREAD",106},{"CHEESE",107}};
    const int chef = requested && cooperative_ ? 1 : 0;
    const auto act = [&](int station) { return pressStationForSmoke(chef,station,chef ? Key::KEY_J : Key::KEY_E); };
    for (const auto& ingredient : order.requirements) {
        const bool bake = std::find(ingredient.steps.begin(),ingredient.steps.end(),"bake") != ingredient.steps.end();
        const int prep = bake ? 0 : chef;
        const auto prepAct = [&](int station) { return pressStationForSmoke(prep,station,prep ? Key::KEY_J : Key::KEY_E); };
        if (!prepAct(shelves.at(ingredient.itemId))) { smokeTrace("B6 FAIL shelf"); return; }
        for (const auto& step : ingredient.steps) {
            const int station = step == "cut" ? 201 : 204;
            if (!prepAct(station)) { smokeTrace("B6 FAIL prep"); return; }
            update(step == "cut" ? 2.5F : 5.0F);
            if (!(step == "cut" ? prepAct(station) : act(station))) { smokeTrace("B6 FAIL take prep"); return; }
        }
        if (!act(finish)) { smokeTrace("B6 FAIL plate"); return; }
    }
    pressStationForSmoke(chef,finish,chef ? Key::KEY_K : Key::KEY_F);
    if (hot) update(6);
    act(finish);
    const auto held = [this](int player) {
        const auto& bag = bridge_->snapshot().players[player];
        return bag.inventory[bag.selectedSlot].itemId;
    };
    const bool rejectedUnpacked = act(302) &&
        held(chef) == "DISH_" + order.recipeId && bridge_->snapshot().completed == 0;
    if (fulfillment == FulfillmentType::DineIn) {
        const bool served = act(301) && held(chef).empty() &&
            bridge_->snapshot().completed == 1 && bridge_->snapshot().score == order.reward;
        smokeTrace(rejectedUnpacked && served ? "B81 baked dine-in PASS" : "B81 FAIL baked dine-in");
        return;
    }
    const bool started = act(205) && held(chef).empty();
    const auto packingState = [this] {
        const auto& stations = bridge_->snapshot().stations;
        return std::find_if(stations.begin(),stations.end(),[](const auto& station) { return station.stationId == 205; })->state;
    };
    if (view == "b62_processing") {
        smokeTrace(started && packingState() == game::core::StationState::Processing ?
            "B62 processing PASS" : "B62 processing FAIL");
        return;
    }
    update(2.5F);
    if (view == "b62_ready") {
        smokeTrace(started && packingState() == game::core::StationState::Ready ?
            "B62 ready PASS" : "B62 ready FAIL");
        return;
    }
    const int courier = cooperative_ && !requested ? 1 : 0;
    const auto key = courier ? Key::KEY_J : Key::KEY_E;
    const bool packed = pressStationForSmoke(courier,205,key) && held(courier) == "PACKED_DISH_" + order.recipeId;
    const bool rejectedPacked = pressStationForSmoke(courier,301,key) &&
        held(courier) == "PACKED_DISH_" + order.recipeId && bridge_->snapshot().completed == 0;
    if (view == "b6_packed") {
        smokeTrace(started && packed && rejectedUnpacked && rejectedPacked &&
            packingState() == game::core::StationState::Idle ? "B6 packed PASS" : "B6 packed FAIL");
        return;
    }
    const bool served = pressStationForSmoke(courier,302,key) && held(courier).empty() &&
        bridge_->snapshot().completed == 1 && bridge_->snapshot().score == order.reward;
    smokeTrace(started && packed && rejectedUnpacked && rejectedPacked && served ? "B6 takeaway PASS" : "B6 takeaway FAIL");
}
void RestaurantScene::updateHud() {
    const auto& state = bridge_->snapshot();
    for (int i=0; i<(cooperative_ ? 2 : 1); ++i) updatePlayerHud(i);
    for (auto& visual : stationVisuals_) {
        const auto it = std::find_if(state.stations.begin(),state.stations.end(),[&visual](const StationViewData& value) { return value.stationId == visual.id; });
        if (it == state.stations.end()) continue;
        if (visual.displayedId != it->itemId) { setIcon(visual.item,it->itemId); visual.displayedId = it->itemId; }
        visual.status->setVisible(!it->item.empty());
        updateItemBadge(visual.badge,it->itemId);
        const bool warning = it->secondsUntilBurned && *it->secondsUntilBurned <= 2;
        visual.status->setTextColor(warning || it->burned ? Color4B(255,173,137,255) : Color4B(255,238,204,255));
        using game::core::StationType;
        const bool stove = it->type == StationType::CookingStove;
        const bool oven = it->type == StationType::Oven;
        if (it->processing) visual.status->setString(std::string(it->type == StationType::CuttingBoard ? "切配 " :
            oven ? "烘烤 " : it->type == StationType::PackagingCounter ? "打包 " : "加热 ") +
            std::to_string(countdownSeconds(it->remainingProcessingSeconds)) + " 秒");
        else if (it->burned) visual.status->setString(cooperative_ ? "已烧焦 · 取走丢弃" : "已烧焦 · E 取走丢弃");
        else if (it->secondsUntilBurned) {
            char time[20];
            std::snprintf(time,sizeof(time),"%.1f",std::ceil(*it->secondsUntilBurned * 10.0F) / 10.0F);
            visual.status->setString(std::string(warning ? "即将烧焦 · " : "可取 · ") + time + " 秒");
        } else if (it->ready) visual.status->setString(cooperative_ ? "已完成 · 可取走" : "已完成 · E 取走");
        else visual.status->setString(it->item);
        if (enteringBurnWarning(visual.previousBurnTime,it->secondsUntilBurned)) {
            notices_.push({NoticeKind::BurnWarning,"即将烧焦 · " + it->item,
                cooperative_ ? "请尽快取走" : "请尽快按 E 取走"});
            AudioManager::instance().play(Sound::BurnWarning);
        }
        visual.previousBurnTime = it->secondsUntilBurned;

        // 加工条与烧焦风险条分别绘制；进度直接读取核心逻辑快照。
        visual.bar->clear();
        const float x = visual.center.x;
        const float y = visual.center.y + 23;
        if (it->processing) {
            visual.bar->drawSolidRect({x-38,y},{x+38,y+12},{0.17F,0.14F,0.11F,1});
            visual.bar->drawSolidRect({x-35,y+3},{x-35+70*it->progress,y+9},{0.35F,0.82F,0.42F,1});
            visual.bar->drawRect({x-38,y},{x+38,y+12},Color4F::WHITE);
        }
        if (it->secondsUntilBurned) {
            const float risk = it->burnProgress;
            visual.bar->drawSolidRect({x-38,y+14},{x+38,y+26},{0.17F,0.14F,0.11F,1});
            visual.bar->drawSolidRect({x-35,y+17},{x-35+70*risk,y+23},risk < 0.6F ? Color4F(0.97F,0.65F,0.19F,1) : Color4F(0.90F,0.19F,0.12F,1));
            visual.bar->drawRect({x-38,y+14},{x+38,y+26},Color4F::WHITE);
        }
        const char* effect = it->burned ? "burnt_smoke" : it->processing && stove ?
            (it->itemId.find("MUSHROOM") != std::string::npos ? "pot_boiling" : "pan_sizzle") :
            it->processing && it->type != StationType::PackagingCounter ? "steam" :
            it->ready && page_ == Page::Tutorial ? "sparkle" : nullptr;
        visual.effect->setVisible(effect != nullptr);
        visual.flame->setVisible(it->processing && (stove || oven));
        if (visual.flame->isVisible()) {
            char flamePath[100];
            std::snprintf(flamePath,sizeof(flamePath),"assets/slopbot-cooking/anim_4x/stove_flame_%02d.png",static_cast<int>(animationTime_*8)%4);
            visual.flame->setTexture(flamePath);
            visual.flame->getTexture()->setAliasTexParameters();
        }
        if (effect) {
            char path[100];
            std::snprintf(path,sizeof(path),"assets/slopbot-cooking/anim_4x/%s_%02d.png",effect,static_cast<int>(animationTime_*7)%4);
            visual.effect->setTexture(path);
            visual.effect->getTexture()->setAliasTexParameters();
        }
    }
    if (std::none_of(state.stations.begin(),state.stations.end(),[](const StationViewData& station) {
        return station.secondsUntilBurned && *station.secondsUntilBurned <= 2;
    })) notices_.cancel(NoticeKind::BurnWarning);
    if (hoveredStationId_ && hoverTip_->isVisible()) {
        const auto station = std::find_if(map_->stations().begin(),map_->stations().end(),[this](const FormalStation& value){return value.id == hoveredStationId_;});
        if (station != map_->stations().end()) {
            std::string name = station->name;
            auto stateIt = std::find_if(state.stations.begin(),state.stations.end(),[this](const StationViewData& value){return value.stationId == hoveredStationId_;});
            if (stateIt != state.stations.end() && !stateIt->item.empty()) name += " · " + stateIt->item;
            hoverLabel_->setString(name);
            fitTip(hoverBackground_,hoverLabel_);
        }
    }
    if (page_ == Page::Playing && !state.finished && state.remaining <= 20 && !lowTimeAnnounced_) {
        notices_.push({NoticeKind::TimeLow,"营业时间不足 20 秒",{}});
        lowTimeAnnounced_ = true;
    }
    timeLabel_->setString(page_ == Page::Tutorial ? "教学中 · 时间暂停" : "剩余 " + seconds(state.remaining));
    timeLabel_->setTextColor(state.remaining <= 20 ? Color4B(185,46,35,255) : Color4B(72,43,29,255));
    scoreLabel_->setString(page_ == Page::Tutorial ? "完成订单 " + std::to_string(state.completed) + " / 2" :
        "得分 " + std::to_string(state.score) + " / 目标 " + std::to_string(state.target));
    displayedCombo_ = state.combo;
    if (page_ == Page::Playing) {
        starProgressLabel_->setString(std::to_string(state.stars) + "/3 星 · " + nextStarText(state));
        comboBar_->clear();
        comboLabel_->setPositionX(state.combo ? 1035.0F : 1080.0F);
        comboLabel_->setString(!state.combo ? "订单" : "连击 ×" + std::to_string(state.combo) +
            (state.comboRemaining > 0 ? " · " + std::to_string(countdownSeconds(state.comboRemaining)) + " 秒" : " · 最后机会"));
        if (state.combo && state.comboWindow > 0) {
            const auto width = 103.0F * state.comboRemaining / state.comboWindow;
            comboBar_->drawSolidRect({1122,536},{1225,544},{.69F,.55F,.41F,1});
            comboBar_->drawSolidRect({1122,536},{1122+width,544},state.comboRemaining <= 3.0F ?
                Color4F(.83F,.43F,.16F,1) : Color4F(.34F,.61F,.34F,1));
        }
    }
    updateOrderCards();
}
void RestaurantScene::updateNotice(float dt) {
    const float scoreAge = animationTime_ - scoreDeltaAt_;
    scoreDeltaLabel_->setVisible(scoreAge < .80F);
    if (scoreAge < .80F) {
        scoreDeltaLabel_->setPositionY(580 + 19 * scoreAge);
        scoreDeltaLabel_->setOpacity(static_cast<GLubyte>(255 * std::min(1.0F,(.80F - scoreAge) / .25F)));
    }
    notices_.advance(dt);
    using Phase = game::gameplay::DynamicLayout::Phase;
    if (dynamicLayout_ && dynamicLayout_->phase() != Phase::Stable) {
        noticeNode_->setVisible(true);
        noticeNode_->setOpacity(255);
        noticeMark_->clear();
        noticeTitle_->setPositionY(0);
        noticeTitle_->setTextColor({130,76,22,255});
        noticeTitle_->setString(dynamicLayout_->phase() == Phase::Warning ? "炉灶将在4秒后移动" : "请让开炉灶移动区域");
        noticeDetail_->setString("");
        return;
    }
    const auto& notice = notices_.active();
    noticeNode_->setVisible(notice.has_value());
    noticeMark_->clear();
    if (!notice) return;
    auto title = notice->title;
    if (notice->count > 1) {
        if (notice->kind == NoticeKind::Delivery)
            title = "交付 " + std::to_string(notice->count) + " 单 +" + std::to_string(notice->points) + " 分";
        else title += "（共 " + std::to_string(notice->count) + " 项）";
    }
    const bool success = notice->kind == NoticeKind::Delivery || notice->kind == NoticeKind::Ready;
    const bool danger = notice->kind == NoticeKind::Burned || notice->kind == NoticeKind::Expiry;
    noticeTitle_->setTextColor(success ? Color4B(35,100,65,255) :
        danger ? Color4B(145,48,37,255) : Color4B(130,76,22,255));
    noticeTitle_->setString(title);
    noticeDetail_->setString(notice->count == 1 ? notice->detail : "");
    noticeTitle_->setPositionY(page_ == Page::Tutorial || noticeDetail_->getString().empty() ? 0.0F : 8.0F);
    if (notice->kind == NoticeKind::Delivery) {
        const float x = -noticeTitle_->getContentSize().width / 2 - 19;
        const float y = noticeTitle_->getPositionY();
        const Color4F green(.14F,.39F,.26F,notices_.opacity());
        noticeMark_->drawSegment({x,y},{x+4,y-4},1.4F,green);
        noticeMark_->drawSegment({x+4,y-4},{x+11,y+5},1.4F,green);
    }
    noticeNode_->setOpacity(static_cast<GLubyte>(255 * notices_.opacity()));
}
void RestaurantScene::leaveOrderCard(const PresentationEvent& event) {
    const auto found = orderCards_.find(event.orderId);
    if (found == orderCards_.end()) return;
    const auto& card = found->second;
    int slot = card.slot;
    const auto inUse = [this](int candidate) {
        return std::any_of(departingOrders_.begin(),departingOrders_.end(),[candidate](const DepartingOrder& ghost) {
            return ghost.slot == candidate;
        });
    };
    if (inUse(slot)) {
        for (slot = 0; slot < 3 && inUse(slot); ++slot) {}
        if (slot == 3) {
            slot = departingOrders_.front().slot;
            departingOrders_.front().node->removeFromParent();
            departingOrders_.erase(departingOrders_.begin());
        }
    }
    auto* ghost = Node::create();
    ghost->setCascadeOpacityEnabled(true);
    ghost->setPosition({825,ORDER_FIRST_TOP - static_cast<float>(slot) * ORDER_CARD_STEP - 30});
    addChild(ghost,36);
    uiPanel(ghost,{0,0},{186,51},"Panel_Inset");
    orderIcon(ghost,itemIcon("DISH_" + card.order.recipeId),31,{-70,0});
    if (card.order.fulfillment == game::core::FulfillmentType::Takeaway)
        orderIcon(ghost,bagArt,15,{-53,-9});
    label(card.order.dish,14,{12,9},ghost);
    const bool delivered = event.type == PresentationEventType::OrderDelivered;
    label(delivered ? "已完成" : "已超时",14,{12,-11},ghost,
          delivered ? Color4B(46,111,63,255) : Color4B(145,49,37,255));
    departingOrders_.push_back({ghost,slot,animationTime_});
}
void RestaurantScene::updateOrderCards() {
    constexpr float headerLeft = 1002;
    constexpr float timerLeft = 1159;
    constexpr float timerRight = 1228;
    constexpr float iconGap = 5;
    constexpr float bagSize = 18;
    constexpr float boltWidth = 10;
    const auto& state = bridge_->snapshot();
    const auto rushOrders = newRushOrders(state.orders,activeOrderIds_);
    for (const auto* order : rushOrders)
        notices_.push({NoticeKind::Rush,std::string(order->fulfillment == game::core::FulfillmentType::Takeaway ?
            "外带急单 ×1.5 · " : "急单 ×1.5 · ") + order->dish,{}});
    if (!rushOrders.empty()) AudioManager::instance().play(Sound::Rush);
    activeOrderIds_.clear();
    std::vector<const OrderViewData*> visibleOrders;
    for (const auto& order : state.orders) {
        activeOrderIds_.push_back(order.orderId);
        if (page_ == Page::Tutorial) {
            const bool hot = tutorialStep_ >= TutorialStep::PickEgg;
            if (order.recipeId != (hot ? "D03" : "D01")) continue;
        }
        visibleOrders.push_back(&order);
    }
    for (auto it = orderCards_.begin(); it != orderCards_.end();) {
        if (std::none_of(visibleOrders.begin(),visibleOrders.end(),[&](const OrderViewData* order) {
            return order->orderId == it->first;
        })) {
            it->second.content->removeFromParent();
            it = orderCards_.erase(it);
        } else ++it;
    }
    for (std::size_t i=0;i<visibleOrders.size();++i) {
        const auto& order = *visibleOrders[i];
        auto [entry, added] = orderCards_.try_emplace(order.orderId);
        auto& card = entry->second;
        const float top = ORDER_FIRST_TOP;
        if (added) {
            const bool takeaway = order.fulfillment == game::core::FulfillmentType::Takeaway;
            card.content = Node::create();
            card.content->setCascadeOpacityEnabled(true);
            addChild(card.content,11);
            card.age = animationTime_;
            card.order = order;
            card.timer = label("",14,{(timerLeft + timerRight)/2,top-23},card.content,{91,55,35,255});
            card.decoration = DrawNode::create();
            card.content->addChild(card.decoration);
            // 菜品图、食材图与加工图按真实菜谱要求生成；订单更新时才重建节点。
            orderIcon(card.content,itemIcon("DISH_" + order.recipeId),48,{971,top-24});
            const float contentRight = timerLeft - iconGap;
            const float titleRight = contentRight - (takeaway ? bagSize + iconGap : 0);
            const auto fitLeft = [&](Label* text, float x, float right) {
                text->setAnchorPoint({0,.5F});
                text->setPositionX(x);
                text->setScale(std::min(1.0F,(right-x)/std::max(1.0F,text->getContentSize().width)));
            };
            fitLeft(label(order.dish,16,{headerLeft,top-20},card.content),headerLeft,titleRight);
            if (takeaway) orderIcon(card.content,bagArt,bagSize,{contentRight-bagSize/2,top-20});
            if (order.isRush) {
                auto* lightning = DrawNode::create();
                lightning->setPosition({headerLeft,top-43});
                const Vec2 bolt[] = {{5,7},{0,-1},{4,-1},{2,-8},{boltWidth,2},{6,2}};
                lightning->drawSolidPoly(bolt,6,{0.70F,0.34F,0.11F,1});
                card.content->addChild(lightning);
            }
            const float rewardLeft = headerLeft + (order.isRush ? boltWidth + iconGap : 0);
            auto* reward = label((order.isRush ? "急单 ×1.5 · " : "") + std::to_string(order.reward) + " 分",13,
                {rewardLeft,top-43},card.content,order.isRush ? Color4B(150,68,10,255) : Color4B(151,87,42,255));
            fitLeft(reward,rewardLeft,contentRight);
            // 每种食材占独立一行，步骤严格按菜谱顺序从左到右排列。
            // 第三行和最终装盘行仍留出图标间距，避免切配与加热图标压在一起。
            for (std::size_t j=0;j<order.requirements.size() && j<3;++j) {
                const auto& need = order.requirements[j];
                const float y = top-orderRowOffset(order.requirements.size(),j);
                orderIcon(card.content,itemIcon(need.itemId),34,{978,y});
                label("×" + std::to_string(need.quantity),12,{1008,y},card.content);
                float cursor = 1030.0F;
                for (const auto& step : need.steps) {
                    label("→",14,{cursor,y},card.content);
                    cursor += 34.0F;
                    orderIcon(card.content,step == "bake" ? ovenArt :
                        step == "cut" ? "assets/selected/style_test/cutting_board.png" :
                        "assets/selected/style_test/stove.png",29,{cursor,y});
                    cursor += 35.0F;
                }
            }
            const float mergeY = top-orderMergeOffset(order.requirements.size());
            const bool hot = order.finishStation == game::core::StationType::CookingStove;
            if (takeaway) {
                label(hot ? "加热" : "装盘",12,{980,mergeY},card.content);
                label("→",14,{1020,mergeY},card.content);
                orderIcon(card.content,packingArt,24,{1050,mergeY});
                label("打包",12,{1080,mergeY},card.content);
                label("→",14,{1110,mergeY},card.content);
                orderIcon(card.content,takeawayArt,24,{1140,mergeY});
                label("外带口",12,{1182,mergeY},card.content);
            } else {
                label(hot ? (order.requirements.size()==1 ? "入锅" : "汇合入锅") : "汇合入盘",
                      12,{1020,mergeY},card.content);
                label("→",14,{1075,mergeY},card.content);
                orderIcon(card.content,hot ? "assets/selected/style_test/stove.png" :
                    "assets/selected/style_test/plating.png",23,{1115,mergeY});
                label("→",14,{1150,mergeY},card.content);
                orderIcon(card.content,"assets/selected/style_test/serving.png",23,{1190,mergeY});
            }
        }
        card.slot = static_cast<int>(i);
        card.content->setPositionY(-static_cast<float>(i) * ORDER_CARD_STEP);
        const float fade = std::clamp((animationTime_ - card.age) / .15F,0.0F,1.0F);
        card.content->setOpacity(static_cast<GLubyte>(125 + 130 * fade));
        const float ratio = std::clamp(order.remaining / std::max(1.0F,order.duration),0.0F,1.0F);
        card.timer->setString((ratio < .2F ? "! " : "") + seconds(order.remaining));
        const Color4B timeColor = ratio < .2F ? Color4B(178,45,36,255) :
            ratio <= .5F ? Color4B(153,76,23,255) : Color4B(73,98,62,255);
        card.timer->setTextColor(timeColor);
        auto* draw = card.decoration;
        draw->clear();
        if (order.isRush) {
            draw->drawRect({944,top-155},{1240,top-4},{0.81F,0.44F,0.12F,1});
            draw->drawRect({946,top-153},{1238,top-6},{0.91F,0.58F,0.20F,1});
        }
        draw->drawSolidRect({timerLeft,top-39},{timerRight,top-35},{0.56F,0.42F,0.28F,.45F});
        draw->drawSolidRect({timerLeft,top-39},{timerLeft+(timerRight-timerLeft)*ratio,top-35},Color4F(timeColor));
    }
    for (auto it = departingOrders_.begin(); it != departingOrders_.end();) {
        const float elapsed = animationTime_ - it->age;
        if (elapsed >= FeedbackTiming::departingCard) {
            it->node->removeFromParent();
            it = departingOrders_.erase(it);
        } else {
            const float progress = std::max(0.0F,elapsed - FeedbackTiming::departingCardHold) /
                (FeedbackTiming::departingCard - FeedbackTiming::departingCardHold);
            it->node->setScale(1 - .17F * progress);
            it->node->setOpacity(static_cast<GLubyte>(255 * (1 - progress)));
            ++it;
        }
    }
}
void RestaurantScene::processCoopFrame(float dt) {
    if (pendingCommands_.empty()) { bridge_->update(dt); return; }
    const auto stations = bridge_->snapshot().stations;
    std::vector<PresentationCommand> accepted;
    for (const auto& command : pendingCommands_) {
        const auto index = command.playerId - 1;
        const auto* target = players_[index].target;
        if (command.selection || (target && target->id == command.stationId &&
            target->layoutRevision == command.layoutRevision)) accepted.push_back(command);
        else setFeedback("已离开该工位的操作范围",index);
    }
    pendingCommands_.clear();
    const auto feedbacks = bridge_->updateFrame(dt,accepted);
    for (const auto& feedback : feedbacks) {
        if (!feedback.stationId) continue;
        const auto station = std::find_if(stations.begin(),stations.end(),[&feedback](const StationViewData& view) {
            return view.stationId == feedback.stationId;
        });
        if (station != stations.end()) handleFeedback(feedback,station->type,station->state);
    }
}
void RestaurantScene::updateDynamicLayout(float dt) {
    if (!dynamicLayout_) return;
    using Event = game::gameplay::DynamicLayout::Event;
    const auto tryMove = [this](int candidate) {
        std::vector<Vec2> positions{players_[0].position};
        if (cooperative_) positions.push_back(players_[1].position);
        if (!map_->moveStation(candidate,positions)) return false;

        const auto& bounds = map_->movingFootprint(candidate);
        const auto* station = map_->hoveredAt({bounds.getMidX(),bounds.getMidY()});
        for (auto& visual : stationVisuals_) {
            if (visual.id != station->id) continue;
            const Vec2 center(bounds.getMidX(),bounds.getMidY());
            const auto delta = center - visual.center;
            visual.center = center;
            for (auto* node : std::array<Node*,5>{visual.status,visual.item,visual.badge,visual.effect,visual.flame})
                node->setPosition(node->getPosition() + delta);
        }
        if (hoveredStationId_ == station->id) {
            hoveredStationId_ = 0;
            hoverTip_->setVisible(false);
        }
        return true;
    };
    dynamicLayout_->advance(dt, tryMove, [this](Event event) {
        landingMarker_->clear();
        const auto target = dynamicLayout_->target();
        if (target >= 0) {
            const auto& bounds = map_->movingFootprint(target);
            const Color4F ink(.98F,.82F,.49F,.95F);
            const Vec2 center(bounds.getMidX(),bounds.getMidY());
            for (float x : {bounds.getMinX(),bounds.getMaxX()}) {
                for (float y : {bounds.getMinY(),bounds.getMaxY()}) {
                    landingMarker_->drawSegment({x,y},{x + (x < center.x ? 12 : -12),y},1.1F,ink);
                    landingMarker_->drawSegment({x,y},{x,y + (y < center.y ? 12 : -12)},1.1F,ink);
                }
            }
            landingMarker_->drawSegment(center + Vec2(0,13),center - Vec2(0,10),2,ink);
            landingMarker_->drawTriangle(center - Vec2(9,5),center + Vec2(9,-5),center - Vec2(0,16),ink);
        } else {
            notices_.cancel(NoticeKind::LayoutChanged);
            notices_.push({NoticeKind::LayoutChanged,event == Event::Moved ? "炉灶已移动" : "本次移动取消",""});
        }
    });
}

void RestaurantScene::update(float dt) {
    if (!map_ || !bridge_ || paused_) return;
    animationTime_ += dt;
    updateNotice(dt);
    for (int i=0; i<(cooperative_ ? 2 : 1); ++i) {
        auto& runtime = players_[i];
        runtime.rejectionCooldown -= dt;
        if (runtime.feedbackAge > 0) {
            runtime.feedbackAge -= dt;
            if (runtime.feedbackAge <= 0) runtime.feedback->setString("");
        }
        movePlayer(dt,i);
    }
    updateDynamicLayout(std::min(dt,bridge_->snapshot().remaining));
    for (int i=0; i<(cooperative_ ? 2 : 1); ++i) updateTarget(i);
    if (cooperative_) processCoopFrame(dt);
    else bridge_->update(dt);
    showFeedbackEvents();
    if (page_ == Page::Tutorial) refreshTutorial();
    updateHud();
    updateNotice(0);
    if (page_ == Page::Tutorial && tutorialStep_ == TutorialStep::Done)
        Director::getInstance()->replaceScene(open(Page::Playing,1));
    else if (bridge_->snapshot().finished)
        Director::getInstance()->replaceScene(open(Page::Result,level_,bridge_->snapshot(),cooperative_,custom_));
}
} // namespace restaurant::presentation
