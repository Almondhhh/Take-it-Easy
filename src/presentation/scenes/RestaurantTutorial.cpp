#include "presentation/scenes/RestaurantScene.h"
#include "presentation/map/FormalMapView.h"
#include <algorithm>

using namespace cocos2d;
namespace restaurant::presentation {
void RestaurantScene::refreshTutorial() {
    if (page_ != Page::Tutorial || !bridge_ || !map_ || !tutorialLabel_) return;
    const auto& state = bridge_->snapshot();
    const auto has = [&](const char* id) {
        return std::any_of(state.inventory.begin(),state.inventory.end(),
            [id](const auto& slot) { return slot.quantity > 0 && slot.itemId == id; });
    };
    const auto station = [&](int id) -> const StationViewData* {
        const auto it = std::find_if(state.stations.begin(),state.stations.end(),
            [id](const auto& entry) { return entry.stationId == id; });
        return it == state.stations.end() ? nullptr : &*it;
    };
    const auto* plate = station(203);
    const auto* stove = station(202);
    const auto* board = station(201);
    if (!plate || !stove || !board) return;
    const auto& held = state.inventory[state.selectedSlot].itemId;
    using Step = TutorialStep;
    // 只有移动和数字键练习需要记住操作历史。后续步骤完全取决于实际订单、
    // 工位和背包，连续撤回、换格或丢弃后均能回到可执行的步骤。
    if (tutorialStep_ == Step::Move && players_[0].position.distance(tutorialStartPosition_) > 24)
        tutorialStep_ = Step::PickTomato;
    if (tutorialStep_ == Step::PickTomato && has("RAW_TOMATO") && !tutorialSwitched_) {
        tutorialStartSlot_ = state.selectedSlot;
        tutorialStep_ = Step::SwitchSlot;
    }
    const auto pending = [&](const char* id) {
        return std::any_of(state.orders.begin(),state.orders.end(),
            [id](const auto& order) { return order.recipeId == id; });
    };
    const auto nextAction = [&]() -> Step {
        if (state.completed == 2) return Step::Done;
        if (pending("D01")) {
            if (has("DISH_D01")) return Step::ServeCold;
            if (plate->state == game::core::StationState::DishReady) return Step::TakeCold;
            if (plate->canConfirm) return Step::ConfirmCold;
            const auto onPlate = [&](const char* id) {
                return std::find(plate->ingredientIds.begin(),plate->ingredientIds.end(),id) != plate->ingredientIds.end();
            };
            // 允许先切其他食材，用真实工位快照显示名称，避免误把蘑菇当成生菜。
            if (board->ready) return Step::TakeCut;
            if (board->processing) return Step::WaitCut;
            // 优先放回刚撤下的材料，兼容反向装盘和连续按两次 R。
            if (held == "CHOPPED_LETTUCE" && !onPlate("CHOPPED_LETTUCE")) return Step::PlateLettuce;
            if (!onPlate("CHOPPED_TOMATO")) {
                if (has("CHOPPED_TOMATO")) return Step::PlateTomato;
                if (!has("RAW_TOMATO")) return Step::PickTomato;
                return held == "RAW_TOMATO" ? Step::PutTomatoOnBoard : Step::SelectTomato;
            }
            if (has("CHOPPED_LETTUCE")) return Step::PlateLettuce;
            return has("RAW_LETTUCE") ? Step::PutLettuceOnBoard : Step::PickLettuce;
        }
        if (has("DISH_D03")) return Step::ServeHot;
        if (stove->burned) return Step::TakeBurned;
        if (stove->ready) return Step::TakeHot;
        if (stove->processing) return Step::WaitHot;
        if (stove->canConfirm) return Step::ConfirmHot;
        if (has("BURNT_DISH_D03")) return Step::TrashBurned;
        if (!has("RAW_EGG")) return Step::PickEgg;
        return held == "RAW_EGG" ? Step::PutEggOnStove : Step::SelectEgg;
    };
    if (tutorialSwitched_ || state.completed == 2) tutorialStep_ = nextAction();
    std::string message;
    std::string hint;
    int target=0;
    switch (tutorialStep_) {
    case TutorialStep::Move: message="WASD 移动到食材架"; target=101; break;
    case TutorialStep::PickTomato: message="到番茄架按 E 拾取番茄"; target=101; break;
    case TutorialStep::SwitchSlot: message="按数字键 1–9 切换一次物品格"; break;
    case TutorialStep::SelectTomato: message="选择装有番茄的物品格"; break;
    case TutorialStep::PutTomatoOnBoard: message="沙拉先切配：把番茄放到切菜板（E）"; target=201; break;
    case TutorialStep::WaitCut: message="正在切配" + board->item + "，留意进度条"; target=201; break;
    case TutorialStep::TakeCut: message="到切菜板按 E 取回" + board->item; target=201; break;
    case TutorialStep::PlateTomato: message="订单是盘子图标：到装盘台放入番茄（E）";
        hint="按 R 可以撤回最新装入的食材"; target=203; break;
    case TutorialStep::PickLettuce: message="到生菜架按 E 拾取生菜"; target=102; break;
    case TutorialStep::PutLettuceOnBoard: message="把生菜放到切菜板（E）"; target=201; break;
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
    // 发生换格时明确指出要选回哪一格，避免提示玩家对空格反复按 E。
    const char* required = nullptr;
    switch (tutorialStep_) {
    case Step::SelectTomato: required = "RAW_TOMATO"; break;
    case Step::SelectEgg: required = "RAW_EGG"; break;
    case Step::PlateTomato: required = "CHOPPED_TOMATO"; break;
    case Step::PlateLettuce: required = "CHOPPED_LETTUCE"; break;
    case Step::PutLettuceOnBoard: required = "RAW_LETTUCE"; break;
    case Step::ServeCold: required = "DISH_D01"; break;
    case Step::ServeHot: required = "DISH_D03"; break;
    case Step::TrashBurned: required = "BURNT_DISH_D03"; break;
    default: break;
    }
    if (required && held != required) {
        for (std::size_t i = 0; i < state.inventory.size(); ++i) {
            const auto& slot = state.inventory[i];
            if (slot.itemId != required) continue;
            message = "按 " + std::to_string(i+1) + " 选中" + slot.name;
            hint.clear();
            target = 0;
            break;
        }
    }
    tutorialLabel_->setString(message);
    tutorialLabel_->setPositionY(hint.empty() ? 678.0F : 692.0F);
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

} // namespace restaurant::presentation
