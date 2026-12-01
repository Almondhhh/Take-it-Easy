#pragma once

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace game::core {

using StationId = int;
using OrderId = int;
using RecipeId = std::string;
using LevelId = std::string;

enum class IngredientType { Tomato, Lettuce, Mushroom, Egg };
enum class IngredientState { Raw, Chopped, Cooked, Burned };
enum class StationType { IngredientShelf, CuttingBoard, CookingStove, PlatingCounter, ServingCounter, TrashBin };
enum class StationState { Idle, Processing, Ready, Burned, Plating, DishReady };
enum class GamePhase { Playing, Paused, Result };

enum class InteractAction { Interact, Confirm, Undo };
enum class InteractStatus { Applied, Rejected, NoEffect };
enum class InteractFailureReason {
    None, HandsFull, StationOccupied, StillProcessing, InvalidIngredient,
    NeedsChopping, AlreadyCooked, InvalidCombination, IncompleteRecipe,
    DishWaiting, DishRequired, NoMatchingOrder
};

struct Ingredient {
    IngredientType type;
    IngredientState state;
};

struct Dish {
    RecipeId recipeId;
};

using Item = std::variant<Ingredient, Dish>;

struct IngredientAmount {
    Ingredient ingredient;
    int quantity;
};

struct RecipeRequirement {
    IngredientAmount required;
    std::vector<StationType> processingSteps;
};

struct RecipeDefinition {
    RecipeId recipeId;
    std::vector<RecipeRequirement> requirements;
    int baseScore;
};

struct StationDefinition {
    StationId stationId;
    StationType type;
    std::optional<IngredientType> ingredientType;
};

struct LevelRules {
    float durationSeconds;
    int targetScore;
    int initialOrders;
    int maxActiveOrders;
    float normalOrderSeconds;
    float orderCooldownSeconds;
    std::vector<RecipeDefinition> enabledRecipes;
};

struct Interaction {
    StationId stationId;
    InteractAction action;
};

struct InteractResult {
    InteractStatus status = InteractStatus::NoEffect;
    InteractFailureReason failureReason = InteractFailureReason::None;
    std::optional<RecipeId> candidateRecipeId;
    std::vector<IngredientAmount> missingIngredients;
};

}
