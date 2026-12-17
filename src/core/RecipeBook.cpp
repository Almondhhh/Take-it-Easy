#include "core/RecipeBook.h"

#include <algorithm>
#include <utility>

namespace game::core {
namespace {

bool sameIngredient(const Ingredient& first, const Ingredient& second)
{
    return first.type == second.type && first.state == second.state;
}

std::optional<RecipeMatch> matchRecipe(const RecipeDefinition& recipe,
                                      const std::vector<Ingredient>& plate)
{
    // 只在副本中消费已匹配配料，支持重复配料；多余配料使候选无效。
    auto remaining = plate;
    RecipeMatch match{recipe.recipeId, {}};
    for (const auto& requirement : recipe.requirements) {
        const auto& required = requirement.required;
        int missing = required.quantity;
        while (missing > 0) {
            const auto found = std::find_if(remaining.begin(), remaining.end(),
                [&required](const Ingredient& ingredient) {
                    return sameIngredient(ingredient, required.ingredient);
                });
            if (found == remaining.end()) {
                break;
            }
            remaining.erase(found);
            --missing;
        }
        if (missing > 0) {
            match.missingIngredients.push_back({required.ingredient, missing});
        }
    }

    if (!remaining.empty()) {
        return std::nullopt;
    }
    return match;
}

int missingQuantity(const RecipeMatch& match)
{
    int missing = 0;
    for (const auto& ingredient : match.missingIngredients) {
        missing += ingredient.quantity;
    }
    return missing;
}

} // namespace

RecipeBook::RecipeBook(const std::vector<RecipeDefinition>& recipes)
    : recipes_(recipes)
{
}

std::optional<RecipeMatch> RecipeBook::bestMatch(const std::vector<Ingredient>& plate, StationType finishStation) const
{
    std::optional<RecipeMatch> best;
    for (const auto& recipe : recipes_) {
        if (recipe.finishStation != finishStation) continue;
        auto candidate = matchRecipe(recipe, plate);
        if (!candidate) {
            continue;
        }

        if (!best || missingQuantity(*candidate) < missingQuantity(*best) ||
            (missingQuantity(*candidate) == missingQuantity(*best) && candidate->recipeId < best->recipeId)) {
            best = std::move(candidate);
        }
    }
    return best;
}

} // namespace game::core
