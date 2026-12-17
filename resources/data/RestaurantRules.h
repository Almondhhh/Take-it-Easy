#pragma once

#include "core/BaselineLevels.h"

namespace game::core::data {

inline const RecipeRequirement tomato{{{IngredientType::Tomato, IngredientState::Chopped}, 1},
                                      {StationType::CuttingBoard}};
inline const RecipeRequirement lettuce{{{IngredientType::Lettuce, IngredientState::Chopped}, 1},
                                       {StationType::CuttingBoard}};
inline const RecipeRequirement mushroom{{{IngredientType::Mushroom, IngredientState::Chopped}, 1}, {StationType::CuttingBoard}};
inline const RecipeRequirement egg{{{IngredientType::Egg, IngredientState::Raw}, 1}, {}};
inline const RecipeRequirement milk{{{IngredientType::Milk, IngredientState::Raw}, 1}, {}};
inline const RecipeRequirement bread{{{IngredientType::Bread, IngredientState::Raw}, 1}, {}};
inline const RecipeRequirement cheese{{{IngredientType::Cheese, IngredientState::Raw}, 1}, {}};

inline const std::vector<RecipeDefinition> menu{
    {"D01", {tomato, lettuce}, 130},
    {"D02", {mushroom, milk}, 160, StationType::CookingStove},
    {"D03", {egg}, 100, StationType::CookingStove},
    {"D04", {bread, tomato, lettuce}, 200},
    {"D05", {bread, mushroom, cheese}, 240, StationType::CookingStove},
    {"D06", {mushroom, egg, cheese}, 260, StationType::CookingStove}};

// 权重顺序与上方菜谱一一对应。
inline const LevelRules openingDay{150, 500, 2, 2, 65, 14,
    {menu[0], menu[1], menu[2], menu[3]}, {30, 25, 25, 20}, 0};
inline const LevelRules lunchRush{180, 800, 3, 3, 55, 11, menu, {18, 17, 17, 17, 16, 15}, 0.2};

inline const RecipeRequirement bakedTomato{{{IngredientType::Tomato, IngredientState::Baked}, 1},
    {StationType::CuttingBoard, StationType::Oven}};
inline const LevelRules bakery{180, 650, 3, 3, 60, 0,
    {menu[0], menu[1], menu[2], menu[3], menu[4], menu[5],
     {"D07", {bakedTomato}, 125}, {"D08", {bakedTomato, bread, cheese}, 210}},
    {12, 12, 10, 12, 10, 10, 17, 17}, 0.1, 40};
inline const auto movingKitchen = [] {
    auto rules = bakery;
    rules.targetScore = 750;
    return rules;
}();
inline const auto takeaway = [] {
    auto rules = lunchRush;
    rules.enabledRecipes = bakery.enabledRecipes;
    rules.recipeWeights.insert(rules.recipeWeights.end(),{16,16});
    rules.targetScore = 750;
    rules.takeawayProbability = 0.35;
    rules.takeawayExtraSeconds = 8;
    rules.rushTakeawayExtraSeconds = 5;
    rules.packageBonus = 25;
    return rules;
}();

} // namespace game::core::data
