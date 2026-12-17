#pragma once

#include <optional>
#include <array>
#include <string>
#include <variant>
#include <vector>

namespace game::core {

using StationId = int;
using OrderId = int;
using RecipeId = std::string;
using LevelId = std::string;

enum class IngredientType { Tomato, Lettuce, Mushroom, Egg, Milk, Bread, Cheese };
enum class IngredientState { Raw, Chopped, Cooked, Burned, Baked };
enum class StationType {
    IngredientShelf, CuttingBoard, CookingStove, PlatingCounter, ServingCounter, TrashBin, Oven,
    PackagingCounter, TakeawayServingCounter
};
enum class StationState { Idle, Processing, Ready, Burned, Plating, DishReady };
enum class GamePhase { Playing, Paused, Result };

enum class OrderStatus { Active, Expired, Completed };
enum class FulfillmentType { DineIn, Takeaway };
enum class PackagingState { Unpacked, Packed };
enum class ActionType { Interact, ConfirmPlate, ConfirmStove, WithdrawIngredient };
enum class ActionStatus { Applied, Rejected, NoEffect };
enum class FailureReason {
    None, HandNotEmpty, InventoryFull, StationBusy, ItemNotReady, InvalidIngredientForStation,
    NeedsChopping, AlreadyCooked, InvalidPlateCombination, PlateFull, IncompleteRecipe,
    DishReadyTakeFirst, InvalidItemForServing, NoMatchingOrder, EggCannotBeChopped,
    BurnedItem, ExpiredMatchingOrder, AlreadyChopped, IngredientDoesNotNeedChopping,
    InvalidPlayer, StaleInteraction, AlreadyBaked, NeedsBaking,
    InvalidItemForPackaging, AlreadyPacked, NeedsPackaging, NeedsTakeawayCounter
};

struct Ingredient {
    IngredientType type;
    IngredientState state;
};

struct Dish {
    RecipeId recipeId;
    PackagingState packaging = PackagingState::Unpacked;
};

struct BurnedDish {
    RecipeId recipeId;
};

using Item = std::variant<Ingredient, Dish, BurnedDish>;

// 同一食材的加工状态对应不同 itemId；成品菜按原有菜谱 ID 区分。
inline std::string itemId(const Item& item)
{
    if (const auto* dish = std::get_if<Dish>(&item))
        return (dish->packaging == PackagingState::Packed ? "PACKED_DISH_" : "DISH_") + dish->recipeId;
    if (const auto* burned = std::get_if<BurnedDish>(&item)) return "BURNT_DISH_" + burned->recipeId;
    const auto& ingredient = std::get<Ingredient>(item);
    const char* state = "";
    switch (ingredient.state) {
    case IngredientState::Raw: state = "RAW_"; break;
    case IngredientState::Chopped: state = "CHOPPED_"; break;
    case IngredientState::Cooked: state = "COOKED_"; break;
    case IngredientState::Burned: state = "BURNT_"; break;
    case IngredientState::Baked: state = "BAKED_"; break;
    }
    const char* type = ingredient.type == IngredientType::Tomato ? "TOMATO" :
        ingredient.type == IngredientType::Lettuce ? "LETTUCE" :
        ingredient.type == IngredientType::Mushroom ? "MUSHROOM" :
        ingredient.type == IngredientType::Egg ? "EGG" :
        ingredient.type == IngredientType::Milk ? "MILK" :
        ingredient.type == IngredientType::Bread ? "BREAD" : "CHEESE";
    if (ingredient.state == IngredientState::Raw &&
        (ingredient.type == IngredientType::Milk || ingredient.type == IngredientType::Bread ||
         ingredient.type == IngredientType::Cheese))
        return type;
    return std::string(state) + type;
}

struct InventorySlot {
    std::optional<Item> item;
    int quantity = 0;
};

inline constexpr std::size_t inventorySlotCount = 9;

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
    StationType finishStation = StationType::PlatingCounter;
};

struct StationDefinition {
    StationId stationId;
    StationType type;
    std::optional<IngredientType> ingredientType;
};

// 整局规则配置，不含运行状态或地图坐标；时间均为游戏秒。
struct LevelRules {
    float durationSeconds;
    int targetScore;
    int initialOrders;
    int maxActiveOrders;
    float normalOrderSeconds;
    float orderCooldownSeconds;
    std::vector<RecipeDefinition> enabledRecipes;
    std::vector<double> recipeWeights{};
    double rushProbability = 0;
    float rushOrderSeconds = 35;
    std::optional<unsigned int> randomSeed{};
    double takeawayProbability = 0;
    float takeawayExtraSeconds = 0;
    float rushTakeawayExtraSeconds = 0;
    int packageBonus = 0;
};

using PlayerId = int;

struct InventorySelection {
    int slot;
    bool relative = false;
};

struct InteractAction {
    StationId stationId;
    ActionType actionType;
    PlayerId playerId = 1;
    bool takeOnly = false;
    std::optional<InventorySelection> selection{};
};

struct ActionResult {
    ActionStatus status = ActionStatus::NoEffect;
    FailureReason failureReason = FailureReason::None;
    std::optional<RecipeId> candidateRecipeId;
    std::vector<IngredientAmount> missingIngredients;
    StationId stationId{};
    ActionType actionType{};
    std::optional<Item> item{};
    std::optional<int> receivedSlot{};
    bool noActiveOrderForRecipe = false;
    float remainingProcessingSeconds = 0;
    PlayerId playerId = 1;
};

}
