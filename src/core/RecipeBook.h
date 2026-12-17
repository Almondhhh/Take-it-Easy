#pragma once

#include "core/GameTypes.h"

namespace game::core {

struct RecipeMatch {
    RecipeId recipeId;
    std::vector<IngredientAmount> missingIngredients;
};

// 借用当前局菜谱表，按食材、数量和加工状态匹配，不修改工位或订单。
class RecipeBook {
public:
    explicit RecipeBook(const std::vector<RecipeDefinition>& recipes);

    // 仅考虑指定收尾工位，优先缺料最少的兼容菜谱，同量按菜谱 ID，无候选时返回空。
    std::optional<RecipeMatch> bestMatch(const std::vector<Ingredient>& plate,
        StationType finishStation = StationType::PlatingCounter) const;

private:
    const std::vector<RecipeDefinition>& recipes_;
};

} // namespace game::core
