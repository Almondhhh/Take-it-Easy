#include "presentation/logic/KitchenFeedback.h"
#include <iostream>
#include <stdexcept>

namespace {
using namespace restaurant::presentation;
using game::core::StationState;
using game::core::StationType;

void check(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

void testNotices()
{
    KitchenFeedback bar;
    check(bar.acceptEvent(1) && !bar.acceptEvent(1) && bar.acceptEvent(3) && !bar.acceptEvent(2),
          "Event sequences must play once per scene");
    bar.push({NoticeKind::Ready,"ready",{}});
    bar.advance(0);
    check(bar.active()->kind == NoticeKind::Ready && bar.opacity() == 0, "Starts fading in");
    bar.advance(.15F);
    check(bar.opacity() == 1, "Visible after fade-in");
    for (int i = 0; i < 50; ++i) bar.push({NoticeKind::Rush,"rush",{}});
    bar.push({NoticeKind::Expiry,"expiry",{}});
    bar.push({NoticeKind::Delivery,"served",{},1,130});
    bar.push({NoticeKind::Delivery,"served",{},1,100});
    bar.push({NoticeKind::BurnWarning,"warning",{}});
    bar.cancel(NoticeKind::BurnWarning);
    bar.advance(1.0F);
    check(bar.active()->kind == NoticeKind::Ready && bar.opacity() < 1, "Fade-out, no replacement mid-message");
    bar.advance(.2F);
    check(bar.active()->kind == NoticeKind::Delivery && bar.active()->points == 230 &&
          bar.active()->count == 2,"Delivery total must survive burst and cancelled warning");
    bar.advance(2.30F);
    check(bar.active()->kind == NoticeKind::Delivery && bar.opacity() < 1,"Delivery lasts 2.5 seconds, including fade");
    bar.advance(.21F);
    check(bar.active()->kind == NoticeKind::Expiry,"Expiry must survive high-priority deliveries");
    bar.advance(2.80F);
    check(bar.active()->kind == NoticeKind::Expiry && bar.opacity() < 1,"Expiry lasts 3 seconds, including fade");
    bar.advance(.21F);
    check(bar.active()->kind == NoticeKind::Rush && bar.active()->count == 50,"Rushes merge in a bounded slot");
    bar.advance(1.30F);
    check(!bar.active(),"Merged entries must not replay");
}

void testViews()
{
    check(countdownSeconds(.01F) == 1 && countdownSeconds(1.01F) == 2 &&
          countdownSeconds(0) == 0 && countdownSeconds(-1) == 0,"Active countdown must round upward");
    check(!enteringBurnWarning(5.0F,2.01F) && enteringBurnWarning(3.0F,2.0F) &&
          !enteringBurnWarning(2.0F,1.0F) && !enteringBurnWarning(1.0F,0.0F) &&
          !enteringBurnWarning(1.0F,{}) && enteringBurnWarning({},1.0F),
          "Warn once at the threshold, not after burning, and reset for next cook");
    std::vector<OrderViewData> orders(3);
    orders[0].orderId = 9;
    orders[0].isRush = true;
    orders[1].orderId = 2;
    orders[1].isRush = true;
    orders[2].orderId = 8;
    const auto fresh = newRushOrders(orders,{2,1});
    check(fresh.size() == 1 && fresh.front()->orderId == 9,"New rush is identified by stable order ID");
    check(newRushOrders(orders,{9,8,2}).empty(),"Reordering or pause cannot replay an existing rush");
    check(itemStateBadge("CHOPPED_MUSHROOM") == "切" && itemStateBadge("BURNT_DISH_D03") == "焦" &&
          itemStateBadge("RAW_MUSHROOM").empty(),"State badges must distinguish raw, chopped and burned");

    StationViewData station;
    station.type = StationType::CookingStove;
    station.state = StationState::Plating;
    station.missingLabel = "缺牛奶×1";
    check(stationPrompt(station,{"MILK",{},1}).find("缺牛奶") != std::string::npos,
          "Unfinished recipe should expose missing item without invoking interaction");
    station.canConfirm = true;
    check(stationPrompt(station,{}).find("F 确认烹饪") != std::string::npos &&
          workshopAction(station.type,true) == PresentationAction::ConfirmStove &&
          workshopAction(StationType::PlatingCounter,false) == PresentationAction::UndoPlate &&
          !workshopAction(StationType::ServingCounter,true),"F/R and prompts must use actual station type");
    station.state = StationState::Ready;
    check(stationPrompt(station,{"BURNT_DISH_D03",{},1}) == "E 取出成品",
          "Taking a ready dish takes precedence over held burnt dish");
    for (const auto stationType : {StationType::CuttingBoard,StationType::Oven}) {
        station.type = stationType;
        check(stationPrompt(station,{}) == "E 取回食材","Intermediate ingredients are not finished dishes");
    }
}

void testCooperativeLayout()
{
    for (const float available : {680.0F, 900.0F, 1280.0F}) {
        constexpr float left = 20;
        const auto p1 = cooperativeHotbar(left,available,0);
        const auto p2 = cooperativeHotbar(left,available,1);
        const float halfSlot = 25 * p1.scale;
        check(p1.pitch == p2.pitch && p1.scale == p2.scale && halfSlot * 2 < p1.pitch,
            "Identical groups with non-overlapping slots");
        check(p1.tag > left && p1.tag < p1.firstSlot - halfSlot &&
            p1.firstSlot + p1.pitch * 8 + halfSlot < p2.tag &&
            p2.firstSlot + p2.pitch * 8 + halfSlot < left + available,
            "Both groups and labels fit kitchen width with a central break");
    }
}
}

int main()
{
    try {
        testNotices();
        testViews();
        testCooperativeLayout();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
