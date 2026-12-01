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

struct OrderExpired {
    OrderId orderId;
    RecipeId recipeId;
};

struct OrderDelivered {
    OrderId orderId;
    RecipeId recipeId;
    int scoreDelta;
};

struct LevelEnded {};

using GameEvent = std::variant<ProcessingFinished, IngredientBurned, OrderExpired,
                               OrderDelivered, LevelEnded>;

}
