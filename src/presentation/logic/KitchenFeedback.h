#pragma once

#include "presentation/logic/PresentationBridge.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace restaurant::presentation {

enum class NoticeKind { Burned, BurnWarning, Delivery, Expiry, Rush, Ready, TimeLow, LayoutChanged, Count };

namespace FeedbackTiming {
inline constexpr float defaultNotice = 1.30F;
inline constexpr float deliveryNotice = 2.50F;
inline constexpr float expiryNotice = 3.00F;
inline constexpr float fadeIn = .15F;
inline constexpr float fadeOut = .32F;
inline constexpr float departingCard = .90F;
inline constexpr float departingCardHold = .58F;

inline constexpr float noticeDuration(NoticeKind kind)
{
    switch (kind) {
    case NoticeKind::Delivery: return deliveryNotice;
    case NoticeKind::Expiry: return expiryNotice;
    default: return defaultNotice;
    }
}
}

struct KitchenNotice {
    NoticeKind kind;
    std::string title;
    std::string detail;
    int count = 1;
    int points = 0;
};

class KitchenFeedback {
public:
    void push(KitchenNotice notice)
    {
        auto& pending = pending_[static_cast<std::size_t>(notice.kind)];
        if (pending) {
            pending->count += notice.count;
            pending->points += notice.points;
        } else {
            pending = std::move(notice);
        }
    }
    void advance(float dt)
    {
        if (active_) {
            age_ += dt;
            if (age_ < FeedbackTiming::noticeDuration(active_->kind)) return;
            active_.reset();
        }
        for (auto& pending : pending_) {
            if (!pending) continue;
            active_ = std::move(pending);
            pending.reset();
            age_ = 0;
            break;
        }
    }
    const std::optional<KitchenNotice>& active() const { return active_; }
    void cancel(NoticeKind kind)
    {
        pending_[static_cast<std::size_t>(kind)].reset();
        if (active_ && active_->kind == kind) active_.reset();
    }
    float opacity() const
    {
        if (!active_) return 0;
        const float remaining = FeedbackTiming::noticeDuration(active_->kind) - age_;
        return std::clamp(std::min(age_ / FeedbackTiming::fadeIn, remaining / FeedbackTiming::fadeOut), 0.0F, 1.0F);
    }
    bool acceptEvent(std::size_t seq)
    {
        if (seq <= lastSeq_) return false;
        lastSeq_ = seq;
        return true;
    }
private:
    std::array<std::optional<KitchenNotice>, static_cast<std::size_t>(NoticeKind::Count)> pending_{};
    std::optional<KitchenNotice> active_;
    float age_ = 0;
    std::size_t lastSeq_ = 0;
};

inline int countdownSeconds(float remaining)
{
    return static_cast<int>(std::ceil(std::max(0.0F, remaining)));
}

struct InventoryStrip {
    float firstSlot;
    float pitch;
    float tag;
    float scale;
};

inline InventoryStrip cooperativeHotbar(float left, float width, int index)
{
    const float margin = width * .02F;
    const float gap = width * .032F;
    const float groupWidth = (width - 2 * margin - gap) / 2;
    const float tagWidth = groupWidth * .08F;
    const float pitch = (groupWidth - tagWidth) / 9;
    const float groupLeft = left + margin + (groupWidth + gap) * static_cast<float>(index);
    return {groupLeft + tagWidth + pitch / 2, pitch, groupLeft + tagWidth / 2,
            std::min(.82F,pitch * .90F / 50)};
}

inline bool enteringBurnWarning(std::optional<float> before, std::optional<float> now)
{
    return now && *now > 0 && *now <= 2 && (!before || *before > 2);
}

inline std::vector<const OrderViewData*> newRushOrders(const std::vector<OrderViewData>& orders,
                                                       const std::vector<int>& previousIds)
{
    std::vector<const OrderViewData*> result;
    for (const auto& order : orders) {
        if (order.isRush && std::find(previousIds.begin(), previousIds.end(), order.orderId) == previousIds.end())
            result.push_back(&order);
    }
    return result;
}

inline std::string_view itemStateBadge(std::string_view id)
{
    if (id.rfind("CHOPPED_", 0) == 0) return "切";
    if (id.rfind("COOKED_", 0) == 0) return "熟";
    if (id.rfind("BAKED_", 0) == 0) return "烤";
    if (id.rfind("PACKED_DISH_", 0) == 0) return "包";
    if (id.rfind("BURNT_", 0) == 0) return "焦";
    return {};
}

inline std::optional<PresentationAction> workshopAction(game::core::StationType type, bool confirm)
{
    using game::core::StationType;
    if (type == StationType::CookingStove)
        return confirm ? PresentationAction::ConfirmStove : PresentationAction::UndoStove;
    if (type == StationType::PlatingCounter)
        return confirm ? PresentationAction::ConfirmPlate : PresentationAction::UndoPlate;
    return {};
}

inline std::string stationPrompt(const StationViewData& station, const InventorySlotView& held)
{
    using game::core::StationState;
    using game::core::StationType;
    if (station.state == StationState::Burned) return "已烧焦，按 E 取走后丢弃";
    if (station.state == StationState::Processing) return "加工中";
    // 切配和烘烤产出中间食材，需要继续操作，不能提示为可交付的成品。
    if (station.state == StationState::Ready &&
        (station.type == StationType::CuttingBoard || station.type == StationType::Oven))
        return "E 取回食材";
    if (station.state == StationState::Ready || station.state == StationState::DishReady)
        return "E 取出成品";
    if (station.type == StationType::IngredientShelf) return "E 取料";
    if (station.type == StationType::TrashBin) return held.itemId.empty() ? "选中要丢弃的物品" : "E 丢弃一份";
    if (itemStateBadge(held.itemId) == "焦" && station.state != StationState::Plating)
        return "请把烧焦的食物丢进垃圾桶";
    const bool unpacked = held.itemId.rfind("DISH_", 0) == 0;
    const bool packed = held.itemId.rfind("PACKED_DISH_", 0) == 0;
    if (station.type == StationType::ServingCounter) {
        if (packed) return "请到外带口交付";
        return unpacked ? "E 尝试交付" : "请选择成品菜";
    }
    if (station.type == StationType::TakeawayServingCounter) {
        if (unpacked) return "请先到打包台";
        return packed ? "E 交付外带" : "请选择已打包的成品菜";
    }
    if (station.type == StationType::PackagingCounter) {
        if (packed) return "请到外带口交付";
        return unpacked ? "按 E 放入成品并打包" : "请选择未打包的成品菜";
    }
    if (station.type == StationType::Oven) {
        if (held.itemId == "RAW_TOMATO") return "番茄需先切配";
        if (held.itemId == "BAKED_TOMATO") return "已烤好，请装盘";
        return held.itemId == "CHOPPED_TOMATO" ? "按 E 放入切好的番茄开始烘烤" : "请选择切好的番茄";
    }
    const bool hasIngredient = held.itemId.rfind("RAW_", 0) == 0 || held.itemId.rfind("CHOPPED_", 0) == 0 ||
        held.itemId == "BREAD" || held.itemId == "MILK" || held.itemId == "CHEESE" ||
        held.itemId == "BAKED_TOMATO";
    if (station.type == StationType::CuttingBoard && itemStateBadge(held.itemId) == "切")
        return "请选择未切配的食材";
    const std::string put = hasIngredient ? "E 放入食材" : "选择食材后按 E 放入";
    if (station.state != StationState::Plating) return put;
    if (station.canConfirm) {
        return std::string(station.type == StationType::CookingStove ? "F 确认烹饪" : "F 确认装盘") +
               "，R 撤回食材";
    }
    return station.missingLabel + "，" + put + "，R 撤回";
}

}
