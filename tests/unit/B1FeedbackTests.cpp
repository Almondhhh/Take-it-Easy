#include "core/BaselineLevels.h"
#include "core/Stations.h"
#include "gameplay/GameController.h"
#include "presentation/logic/PresentationBridge.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {

using namespace game::core;
using game::gameplay::GameController;
using game::gameplay::makeGameController;
using namespace restaurant::presentation;

void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

const std::vector<StationDefinition> kitchen{
    {101, StationType::IngredientShelf, IngredientType::Tomato},
    {102, StationType::IngredientShelf, IngredientType::Lettuce},
    {103, StationType::IngredientShelf, IngredientType::Mushroom},
    {104, StationType::IngredientShelf, IngredientType::Egg},
    {105, StationType::IngredientShelf, IngredientType::Milk},
    {106, StationType::IngredientShelf, IngredientType::Bread},
    {107, StationType::IngredientShelf, IngredientType::Cheese},
    {201, StationType::CuttingBoard, {}}, {202, StationType::CookingStove, {}},
    {203, StationType::PlatingCounter, {}}, {301, StationType::ServingCounter, {}},
    {401, StationType::TrashBin, {}}
};

LevelRules rulesFor(std::initializer_list<RecipeId> recipes)
{
    auto rules = *baselineLevelRules(lunchRushId);
    auto& enabled = rules.enabledRecipes;
    enabled.erase(std::remove_if(enabled.begin(), enabled.end(), [&](const RecipeDefinition& recipe) {
        return std::find(recipes.begin(), recipes.end(), recipe.recipeId) == recipes.end();
    }), enabled.end());
    rules.recipeWeights.assign(enabled.size(), 1);
    rules.randomSeed = 17;
    rules.initialOrders = rules.maxActiveOrders = static_cast<int>(enabled.size());
    rules.durationSeconds = 180;
    rules.normalOrderSeconds = 12;
    rules.rushProbability = 0;
    return rules;
}

ActionResult press(GameController& game, StationId id, ActionType action = ActionType::Interact)
{
    return game.update(0, {{id, action}}).at(0);
}

void apply(GameController& game, StationId id, ActionType action = ActionType::Interact)
{
    require(press(game, id, action).status == ActionStatus::Applied, "Expected applied action");
}

StationSnapshot station(const GameController& game, StationId id)
{
    const auto snapshot = game.getSnapshot();
    return *std::find_if(snapshot.stations.begin(), snapshot.stations.end(),
        [id](const StationSnapshot& view) { return view.station.stationId == id; });
}

void checkMissing(const ActionResult& result, const char* recipe, const char* ingredient)
{
    require(result.status == ActionStatus::Rejected && result.failureReason == FailureReason::IncompleteRecipe &&
        result.candidateRecipeId == recipe && result.missingIngredients.size() == 1 &&
        result.missingIngredients[0].quantity == 1 &&
        itemId(result.missingIngredients[0].ingredient) == ingredient, "Wrong missing ingredient feedback");
}

void workstations()
{
    const auto rules = rulesFor({"D01", "D02", "D03", "D04"});
    PlayerInventory bag;
    RecipeBook recipes(rules.enabledRecipes);
    OrderBook orders(rules);
    std::vector<GameEvent> events;
    RoundStats stats;
    ScoreManager score;
    InteractionContext context{bag, recipes, orders, events, stats, score};
    auto stove = makeStation({202, StationType::CookingStove, {}});
    auto plate = makeStation({203, StationType::PlatingCounter, {}});

    const Ingredient rawMushroom{IngredientType::Mushroom, IngredientState::Raw};
    const Ingredient mushroom{IngredientType::Mushroom, IngredientState::Chopped};
    const Ingredient milk{IngredientType::Milk, IngredientState::Raw};
    bag.tryHold(rawMushroom, true);
    require(stove->interact(ActionType::Interact, context).failureReason == FailureReason::NeedsChopping &&
        itemId(*bag.heldItem()) == "RAW_MUSHROOM", "Raw mushroom was not retained");
    bag.tryHold(mushroom, true);
    require(stove->interact(ActionType::Interact, context).status == ActionStatus::Applied, "Add mushroom");
    checkMissing(stove->interact(ActionType::ConfirmStove, context), "D02", "MILK"); // R08
    require(stove->snapshot().plateContents.size() == 1, "Incomplete confirm changed pot");
    bag.tryHold(milk, true);
    require(stove->interact(ActionType::Interact, context).status == ActionStatus::Applied, "Add milk");
    stove->advance(20, context);
    require(events.empty() && stove->snapshot().state == StationState::Plating, "Heated without F"); // R09
    require(stove->interact(ActionType::WithdrawIngredient, context).status == ActionStatus::Applied &&
        itemId(*bag.heldItem()) == "MILK", "Stove withdrawal did not select last ingredient");
    stove->interact(ActionType::Interact, context);
    stove->interact(ActionType::ConfirmStove, context);
    auto wait = stove->interact(ActionType::Interact, context);
    require(wait.failureReason == FailureReason::ItemNotReady && wait.remainingProcessingSeconds == 6,
        "Cooking must return remaining time");
    stove->advance(6, context);
    require(stove->snapshot().state == StationState::Ready && stove->snapshot().secondsUntilBurned == 5 &&
        events.size() == 1 && std::get<DishCookingFinished>(events[0]).recipeId == "D02",
        "Soup exact ready boundary"); // R10
    stove->advance(5, context);
    stove->advance(10, context);
    require(stove->snapshot().state == StationState::Burned && stats.burnedItems == 1 &&
        events.size() == 2 && std::get<DishBurned>(events[1]).recipeId == "D02", "Soup exact burn boundary");

    const Ingredient tomato{IngredientType::Tomato, IngredientState::Chopped};
    const Ingredient bread{IngredientType::Bread, IngredientState::Raw};
    bag.tryHold(tomato, true);
    bag.tryHold(tomato, true);
    require(plate->interact(ActionType::Interact, context).status == ActionStatus::Applied, "Add tomato"); // R14
    checkMissing(plate->interact(ActionType::ConfirmPlate, context), "D01", "CHOPPED_LETTUCE");
    require(plate->interact(ActionType::Interact, context).failureReason == FailureReason::InvalidPlateCombination &&
        plate->snapshot().plateContents.size() == 1 && itemId(*bag.heldItem()) == "CHOPPED_TOMATO" &&
        bag.slots()[bag.selectedSlot()].quantity == 1, "Duplicate tomato changed inventory or plate"); // R15
    bag.tryHold(bread, true);
    require(plate->interact(ActionType::Interact, context).status == ActionStatus::Applied, "Raw bread rejected");
    checkMissing(plate->interact(ActionType::ConfirmPlate, context), "D04", "CHOPPED_LETTUCE");
    for (std::size_t i = 0; i < inventorySlotCount; ++i)
        bag.tryHold(Dish{"test-" + std::to_string(i)});
    const int selectedBefore = bag.selectedSlot();
    require(plate->interact(ActionType::WithdrawIngredient, context).failureReason == FailureReason::InventoryFull &&
        bag.selectedSlot() == selectedBefore && plate->snapshot().plateContents.size() == 2 &&
        plate->snapshot().plateContents.back().type == IngredientType::Bread, "Full withdrawal mutated state"); // R16
    bag.selectSlot(8);
    bag.clear();
    require(plate->interact(ActionType::WithdrawIngredient, context).status == ActionStatus::Applied &&
        bag.selectedSlot() == 8 && itemId(*bag.heldItem()) == "BREAD" &&
        plate->snapshot().plateContents.size() == 1, "Withdrawal must return and select last item");

    for (const StationType type : {StationType::CuttingBoard, StationType::CookingStove,
                                  StationType::PlatingCounter, StationType::ServingCounter}) {
        auto target = makeStation({999, type, {}});
        PlayerInventory burntBag;
        burntBag.tryHold(Ingredient{IngredientType::Tomato, IngredientState::Burned});
        InteractionContext burnt{burntBag, recipes, orders, events, stats, score};
        require(target->interact(ActionType::Interact, burnt).failureReason == FailureReason::BurnedItem &&
            burntBag.slots()[0].quantity == 1, "Burned ingredient must be retained at every input");
    }
}

void makeEgg(GameController& game, bool burn = false)
{
    const auto pickup = press(game, 104);
    game.selectInventorySlot(pickup.receivedSlot.value());
    apply(game, 202);
    apply(game, 202, ActionType::ConfirmStove);
    game.update(burn ? 9.0F : 4.0F, {}, true);
    apply(game, 202);
}

void eggEventsAndBurnedItems()
{
    auto game = makeGameController();
    for (bool combined : {false, true}) {
        game->startLevel(lunchRushId, rulesFor({"D03"}), kitchen);
        apply(*game, 104);
        apply(*game, 202);
        apply(*game, 202, ActionType::ConfirmStove);
        if (combined) {
            game->update(9, {});
        } else {
            game->update(4, {});
            require(station(*game, 202).state == StationState::Ready, "Egg exact ready boundary");
            game->update(5, {});
        }
        require(station(*game, 202).state == StationState::Burned &&
            game->getSnapshot().stats.burnedItems == 1, "Egg exact burn boundary"); // R10–R11
        const auto events = game->consumeEvents();
        require(events.size() == 2 && std::get<DishCookingFinished>(events[0]).stationId == 202 &&
            std::get<DishBurned>(events[1]).recipeId == "D03" && game->consumeEvents().empty(),
            "Heat lifecycle events lost or repeated");
    }
    apply(*game, 202);
    for (StationId id : {201, 202, 203, 301}) {
        require(press(*game, id).failureReason == FailureReason::BurnedItem &&
            itemId(*game->getSnapshot().heldItem) == "BURNT_DISH_D03", "Burned dish rejection"); // R12
    }
    require(station(*game, 201).state == StationState::Idle && station(*game, 202).state == StationState::Idle &&
        station(*game, 203).state == StationState::Idle && game->getSnapshot().score == 0,
        "Burned rejection mutated state");
    makeEgg(*game, true);
    const auto before = game->getSnapshot();
    require(before.inventorySlots[before.selectedSlot].quantity == 2, "Burned stack setup failed");
    apply(*game, 401);
    const auto after = game->getSnapshot();
    require(after.heldItem && after.inventorySlots[after.selectedSlot].quantity == 1 &&
        after.stats.burnedItems == 2 && after.score == 0, "Trash must discard one with no scoring"); // R13

    const auto pickup = press(*game, 104);
    game->selectInventorySlot(pickup.receivedSlot.value());
    apply(*game, 202);
    apply(*game, 202, ActionType::ConfirmStove);
    game->update(4, {}, true);
    game->selectInventorySlot(after.selectedSlot);
    apply(*game, 202);
    require(itemId(*game->getSnapshot().heldItem) == "DISH_D03", "Ready E must retrieve despite selected burnt dish");
}

void orderLifecycle()
{
    auto game = makeGameController();
    auto rules = rulesFor({"D03"});
    game->startLevel(lunchRushId, rules, kitchen);
    apply(*game, 104);
    require(press(*game, 301).failureReason == FailureReason::InvalidItemForServing &&
        itemId(*game->getSnapshot().heldItem) == "RAW_EGG", "Serving raw ingredient mutated inventory"); // R18
    apply(*game, 202);
    apply(*game, 202, ActionType::ConfirmStove);
    game->update(4, {}, true);
    apply(*game, 202);
    makeEgg(*game);
    game->consumeEvents();
    const auto late = game->update(12, {{301, ActionType::Interact}}).at(0);
    const auto refilled = game->getSnapshot();
    require(late.failureReason == FailureReason::ExpiredMatchingOrder &&
        refilled.stats.expiredOrders == 1 && refilled.score == 0 &&
        refilled.inventorySlots[refilled.selectedSlot].quantity == 2 &&
        refilled.activeOrders.at(0).orderId == 2, "Expiry must precede input and refill follows it"); // R19, R22
    apply(*game, 301);
    const auto delivered = game->getSnapshot();
    require(game->getSnapshot().score == delivered.score, "Repeated snapshot changed state"); // R25
    const auto events = game->consumeEvents();
    require(events.size() == 2 && std::get<OrderExpired>(events[0]).orderId == 1 &&
        std::get<OrderDelivered>(events[1]).orderId == 2 &&
        std::get<OrderDelivered>(events[1]).scoreTotalAfter == 100 &&
        delivered.inventorySlots[delivered.selectedSlot].quantity == 1 &&
        delivered.score == 100 && delivered.stats.completedOrders == 1, "New order takes precedence"); // R20

    rules = rulesFor({"D01", "D03"});
    game->startLevel(lunchRushId, rules, kitchen);
    makeEgg(*game);
    apply(*game, 301);
    require(game->getSnapshot().combo == 1, "Combo setup failed");
    game->consumeEvents();
    game->update(12, {});
    const auto both = game->getSnapshot();
    const auto sameFrame = game->consumeEvents();
    require(both.stats.expiredOrders == 2 && both.combo == 0 && both.activeOrders.size() == 2 &&
        sameFrame.size() == 2 && std::get<OrderExpired>(sameFrame[0]).orderId !=
        std::get<OrderExpired>(sameFrame[1]).orderId, "Each expired order must be reported"); // R23
    game->update(168, {{104, ActionType::Interact}});
    require(game->getSnapshot().phase == GamePhase::Result && game->getSnapshot().stats.expiredOrders == 2 &&
        !game->getSnapshot().heldItem, "Level end takes precedence over orders and input"); // R24
    game->update(12, {});
    const auto finish = game->consumeEvents();
    require(finish.size() == 1 && std::holds_alternative<LevelEnded>(finish[0]), "Level end must occur once");

    OrderBook history(rules);
    RoundStats stats;
    std::vector<GameEvent> expired;
    history.advance(42, expired, stats);
    require(history.recentlyExpired("D03"), "Expiry hint must use the true expiry time at 30 seconds");
    history.advance(0.5F, expired, stats);
    require(!history.recentlyExpired("D03"), "Expiry hint lasted beyond 30 seconds");
}

void advancePreparation()
{
    auto game = makeGameController();
    auto rules = rulesFor({"D01", "D03"});
    rules.initialOrders = rules.maxActiveOrders = 0;
    game->startLevel(lunchRushId, rules, kitchen);
    apply(*game, 104);
    apply(*game, 202);
    const auto heat = press(*game, 202, ActionType::ConfirmStove);
    require(heat.status == ActionStatus::Applied && heat.noActiveOrderForRecipe &&
        heat.candidateRecipeId == "D03", "No order cannot block cooking"); // R21
    game->update(4, {});
    apply(*game, 202);
    require(press(*game, 301).failureReason == FailureReason::NoMatchingOrder &&
        game->getSnapshot().score == 0 && itemId(*game->getSnapshot().heldItem) == "DISH_D03",
        "Wrong/unordered dish was consumed or scored"); // R18
    for (const int shelf : {101, 102}) {
        const auto pickup = press(*game, shelf);
        game->selectInventorySlot(pickup.receivedSlot.value());
        require(press(*game, 203).failureReason == FailureReason::NeedsChopping, "Raw salad ingredient");
        apply(*game, 201);
        game->update(2.5F, {});
        apply(*game, 201);
        apply(*game, 203);
    }
    const auto cold = press(*game, 203, ActionType::ConfirmPlate);
    require(cold.status == ActionStatus::Applied && cold.noActiveOrderForRecipe &&
        cold.candidateRecipeId == "D01" && station(*game, 203).readyDish, "No order cannot block plating");

    rules.initialOrders = rules.maxActiveOrders = 1;
    rules.recipeWeights = {1, 0};
    game->startLevel(lunchRushId, rules, kitchen);
    makeEgg(*game);
    const auto wrong = press(*game, 301);
    const auto snapshot = game->getSnapshot();
    require(wrong.failureReason == FailureReason::NoMatchingOrder && snapshot.activeOrders.at(0).recipeId == "D01" &&
        snapshot.score == 0 && itemId(*snapshot.heldItem) == "DISH_D03", "Wrong dish affected another active order");
}

void bridgeEvents()
{
    const std::vector<StationSpec> stations{
        {101,"IngredientShelf","TOMATO"}, {102,"IngredientShelf","LETTUCE"},
        {103,"IngredientShelf","MUSHROOM"}, {104,"IngredientShelf","EGG"},
        {105,"IngredientShelf","MILK"}, {106,"IngredientShelf","BREAD"},
        {107,"IngredientShelf","CHEESE"}, {201,"CuttingBoard",""}, {202,"CookingStove",""},
        {203,"PlatingCounter",""}, {301,"ServingCounter",""}, {401,"TrashBin",""}
    };
    LivePresentationBridge bridge;
    bridge.startTutorial(stations);
    for (const int shelf : {101, 102}) {
        const auto pickup = bridge.submit(PresentationAction::Interact, shelf);
        if (shelf == 102) require(bridge.snapshot().inventory[pickup.receivedSlot.value()].name == "生菜" &&
            pickup.message.find("生生菜") == std::string::npos, "Raw lettuce display name");
        bridge.selectSlot(pickup.receivedSlot.value());
        bridge.submit(PresentationAction::Interact, 201);
        bridge.update(2.5F);
        bridge.submit(PresentationAction::Interact, 201);
        bridge.submit(PresentationAction::Interact, 203);
        if (shelf == 101) {
            const auto missing = bridge.submit(PresentationAction::ConfirmPlate, 203);
            require(!missing.applied && missing.show && missing.stationId == 203 &&
                missing.status == ActionStatus::Rejected && missing.failureReason == FailureReason::IncompleteRecipe &&
                missing.candidateRecipeId == "D01" && missing.missingIngredients.at(0).itemId == "CHOPPED_LETTUCE" &&
                missing.message.find("生菜×1") != std::string::npos, "Structured bridge rejection lost");
        }
    }
    bridge.submit(PresentationAction::ConfirmPlate, 203);
    bridge.submit(PresentationAction::Interact, 203);
    const auto served = bridge.submit(PresentationAction::Interact, 301);
    require(served.applied && !served.show, "Delivery notice must only come from its event");
    bridge.snapshot();
    bridge.snapshot();
    const auto batch = bridge.takeEvents();
    require(batch.size() == 3 && batch[0].eventSeq == 1 && batch[0].itemId == "CHOPPED_TOMATO" &&
        batch[1].eventSeq == 2 && batch[1].itemId == "CHOPPED_LETTUCE" &&
        batch[2].eventSeq == 3 && batch[2].type == PresentationEventType::OrderDelivered &&
        batch[2].recipeId == "D01" && batch[2].baseScore == 130 && batch[2].scoreDelta == 130 &&
        batch[2].scoreTotalAfter == 130 && bridge.takeEvents().empty(), "Bridge lost events across updates and submits"); // R25
    bridge.startLevel(1, stations);
    bridge.update(65);
    require(bridge.snapshot().expired == 2, "Bridge did not map simultaneous expiry stats");
    bridge.startLevel(1, stations);
    require(bridge.takeEvents().empty(), "Old events leaked into new round");
    bridge.update(65);
    const auto expiries = bridge.takeEvents();
    require(expiries.size() == 2 && expiries[0].type == PresentationEventType::OrderExpired &&
        expiries[0].eventSeq == 1 && expiries[1].eventSeq == 2, "Expiry events or per-round sequence lost");
    bridge.startTutorial(stations);
    bridge.submit(PresentationAction::Interact, 104);
    bridge.submit(PresentationAction::Interact, 202);
    bridge.submit(PresentationAction::ConfirmStove, 202);
    bridge.update(9);
    const auto heat = bridge.takeEvents();
    require(heat.size() == 2 && heat[0].type == PresentationEventType::DishCookingFinished &&
        heat[1].type == PresentationEventType::DishBurned && heat[1].itemId == "BURNT_DISH_D03",
        "Bridge lost heating transition events");
}

}

void scoreController()
{
    auto game = makeGameController();
    auto rules = rulesFor({"D01", "D03"});
    rules.rushProbability = 1.0;
    game->startLevel(lunchRushId, rules, kitchen);
    makeEgg(*game);
    apply(*game,301);
    require(game->getSnapshot().comboRemaining == 12 && game->getSnapshot().maxCombo == 1, "Live combo");
    game->pause();
    game->update(100,{});
    require(game->getSnapshot().comboRemaining == 12, "Paused combo must not advance");
    game->resume();
    makeEgg(*game);
    game->update(12,{{301,ActionType::Interact}});
    auto state = game->getSnapshot();
    require(state.stats.expiredOrders == 1 && state.score == 250 && state.combo == 1
            && state.totalRushBonus == 50 && state.totalComboBonus == 0, "Expiry is processed before rush delivery");
    apply(*game,104);
    require(press(*game,301).status == ActionStatus::Rejected && game->getSnapshot().score == 250 &&
            game->getSnapshot().combo == 1, "Failed serve does not score or alter combo");
    game->restartLevel();
    state = game->getSnapshot();
    require(state.score == 0 && state.maxCombo == 0 && state.comboRemaining == 0 &&
            state.totalRushBonus == 0 && game->consumeEvents().empty(), "Restart clears scoring");
}

int main()
{
    try {
        workstations();
        eggEventsAndBurnedItems();
        orderLifecycle();
        scoreController();
        advancePreparation();
        bridgeEvents();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
