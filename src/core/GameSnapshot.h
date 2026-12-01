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
};

struct OrderSnapshot {
    OrderId orderId;
    RecipeId recipeId;
    float remainingSeconds;
    float initialSeconds;
    std::vector<RecipeRequirement> requirements;
    bool isRush = false;
};

struct RoundStats {
    int completedOrders = 0;
    int expiredOrders = 0;
    int burnedItems = 0;
};

struct GameSnapshot {
    GamePhase phase = GamePhase::Playing;
    float remainingSeconds = 0.0f;
    int score = 0;
    int targetScore = 0;
    std::optional<Item> heldItem;
    std::vector<OrderSnapshot> activeOrders;
    std::vector<StationSnapshot> stations;
    RoundStats stats;
    std::optional<bool> targetReached;
    std::optional<int> combo;
    std::optional<int> stars;
};

}
