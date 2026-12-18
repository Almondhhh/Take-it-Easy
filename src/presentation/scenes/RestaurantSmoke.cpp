#include "presentation/scenes/RestaurantScene.h"
#include "presentation/map/FormalMapView.h"
#include <algorithm>
#include "presentation/audio/AudioManager.h"
#include "core/BaselineLevels.h"
#include "base/ccUtils.h"
#include <cstdlib>
#include <fstream>
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
#include "platform/CCGL.h"
#endif

using namespace cocos2d;
namespace restaurant::presentation {
namespace {
void smokeTrace(const char* message) {
    if (std::getenv("RESTAURANT_SMOKE_VIEW")) std::ofstream("smoke-trace.txt",std::ios::app) << message << '\n';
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
    if (smokeView == "tutorial_mushroom") {
        // 先按同一格再用方向键，不能误判完成数字键切换练习。
        using Key = EventKeyboard::KeyCode;
        keyDown(Key::KEY_1); keyUp(Key::KEY_1);
        keyDown(Key::KEY_RIGHT_ARROW); keyUp(Key::KEY_RIGHT_ARROW);
        const bool stillLearning = tutorialStep_ == TutorialStep::SwitchSlot;
        keyDown(Key::KEY_1); keyUp(Key::KEY_1);
        keyDown(Key::KEY_2); keyUp(Key::KEY_2);
        press(103,Key::KEY_E);
        press(201,Key::KEY_E);
        const bool cutting = tutorialLabel_->getString().find("蘑菇") != std::string::npos;
        bridge_->update(2.6F); refreshTutorial();
        const bool ready = tutorialLabel_->getString().find("蘑菇") != std::string::npos;
        smokeTrace(stillLearning && cutting && ready ? "tutorial mushroom PASS" : "tutorial mushroom FAIL");
        if (checkpoint("tutorial_mushroom")) return;
    }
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
    // 通过真实按键测试连续撤回和重新放入，验证提示与库存同步。
    if (smokeView.rfind("tutorial_undo",0) == 0) {
        using Key = EventKeyboard::KeyCode;
        press(203,Key::KEY_R);
        const bool lettuce = tutorialStep_ == TutorialStep::PlateLettuce;
        if (checkpoint("tutorial_undo_lettuce")) return;
        press(203,Key::KEY_R);
        const bool tomato = tutorialStep_ == TutorialStep::PlateTomato;
        if (checkpoint("tutorial_undo_tomato")) return;
        press(203,Key::KEY_E);
        for (int i=0;i<9;++i) if (bridge_->snapshot().inventory[i].itemId == "CHOPPED_LETTUCE") {
            auto key = static_cast<Key>(static_cast<int>(Key::KEY_1)+i);
            keyDown(key); keyUp(key); break;
        }
        press(203,Key::KEY_E);
        smokeTrace(lettuce && tomato && tutorialStep_ == TutorialStep::ConfirmCold ?
            "undo plate PASS" : "undo plate FAIL");
    }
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
    if (smokeView.rfind("tutorial_undo",0) == 0) {
        press(202,EventKeyboard::KeyCode::KEY_R);
        const bool egg = tutorialStep_ == TutorialStep::PutEggOnStove;
        if (checkpoint("tutorial_undo_egg")) return;
        press(202,EventKeyboard::KeyCode::KEY_E);
        smokeTrace(egg && tutorialStep_ == TutorialStep::ConfirmHot ? "undo stove PASS" : "undo stove FAIL");
    }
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
    if (view == "b6_trash") {
        // 用第五关正式出生布局和交互点实测取料、丢弃，并保留反馈供验收。
        const bool ok = pressStationForSmoke(0,104,Key::KEY_E) &&
            bridge_->snapshot().inventory[0].itemId == "RAW_EGG" &&
            pressStationForSmoke(0,401,Key::KEY_E) && bridge_->snapshot().inventory[0].quantity == 0;
        smokeTrace(ok ? "B6 trash PASS" : "B6 trash FAIL");
        return;
    }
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

} // namespace restaurant::presentation
