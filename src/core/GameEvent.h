#pragma once

#include "core/GameTypes.h"

namespace game::core {

struct ProcessingFinished {
    StationId stationId;
    Ingredient ingredient;
};

struct IngredientBurned {
    StationId stationId;
    IngredientType ingredientType;
};

struct DishCookingFinished {
    StationId stationId;
    RecipeId recipeId;
};

struct DishBurned {
    StationId stationId;
    RecipeId recipeId;
};

struct PackagingFinished {
    StationId stationId;
    Dish dish;
};

struct OrderExpired {
    OrderId orderId;
    RecipeId recipeId;
    bool isRush = false;
    float initialSeconds = 0;
    FulfillmentType fulfillment = FulfillmentType::DineIn;
};

struct OrderDelivered {
    OrderId orderId;
    RecipeId recipeId;
    int scoreDelta;
    int comboBonus = 0;
    int baseScore = 0;
    int rushAdjustedScore = 0;
    int scoreTotalAfter = 0;
    int comboCount = 0;
    bool isRush = false;
    float initialSeconds = 0;
    StationId stationId = 0;
    PlayerId playerId = 1;
    FulfillmentType fulfillment = FulfillmentType::DineIn;
    int packageBonus = 0;
};

struct LevelEnded {};

// 值事件描述已发生的变化，表现层消费它们来触发一次性反馈。
using GameEvent = std::variant<ProcessingFinished, IngredientBurned, DishCookingFinished,
                               DishBurned, PackagingFinished, OrderExpired, OrderDelivered, LevelEnded>;

}
