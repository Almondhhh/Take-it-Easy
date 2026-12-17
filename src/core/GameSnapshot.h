#pragma once

#include "core/GameTypes.h"

namespace game::core {

struct StationSnapshot {
    StationDefinition station;
    std::optional<StationState> state;
    std::optional<Ingredient> processingItem;
    std::optional<float> progress;
    std::optional<float> secondsUntilBurned;
    std::vector<Ingredient> plateContents;
    std::optional<Dish> readyDish;
    std::optional<BurnedDish> burnedDish;
    float remainingProcessingSeconds = 0;
    float burnWindowSeconds = 0;
    std::optional<Dish> processingDish;
};

enum class OrderUrgency { Normal, Urgent, Critical };

struct OrderSnapshot {
    OrderId orderId;
    RecipeId recipeId;
    float remainingSeconds;
    float initialSeconds;
    std::vector<RecipeRequirement> requirements;
    bool isRush = false;
    OrderStatus status = OrderStatus::Active;
    FulfillmentType fulfillment = FulfillmentType::DineIn;
    int reward = 0;

    OrderUrgency urgency() const
    {
        if (remainingSeconds < initialSeconds * 0.2f) return OrderUrgency::Critical;
        if (remainingSeconds <= initialSeconds * 0.5f) return OrderUrgency::Urgent;
        return OrderUrgency::Normal;
    }
};

struct RoundStats {
    int completedOrders = 0;
    int expiredOrders = 0;
    int burnedItems = 0;
};

struct PlayerSnapshot {
    PlayerId id;
    std::array<InventorySlot, inventorySlotCount> inventory;
    int selectedSlot;
};

// 独立值快照，不消耗事件；兼容单人字段镜像 P1，双人使用 players。
struct GameSnapshot {
    GamePhase phase = GamePhase::Playing;
    float remainingSeconds = 0.0f;
    int score = 0;
    int targetScore = 0;
    std::optional<Item> heldItem;
    std::array<InventorySlot, inventorySlotCount> inventorySlots{};
    int selectedSlot = 0;
    std::vector<OrderSnapshot> activeOrders;
    std::vector<StationSnapshot> stations;
    RoundStats stats;
    std::optional<bool> targetReached;
    std::optional<int> combo;
    std::optional<int> stars;
    int pointsToNextStar = 0;
    int maxCombo = 0;
    float comboRemaining = 0;
    float comboWindow = 0;
    int totalComboBonus = 0;
    int totalRushBonus = 0;
    std::vector<PlayerSnapshot> players;
};

}
