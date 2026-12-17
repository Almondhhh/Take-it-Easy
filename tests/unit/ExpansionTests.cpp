#include "core/BaselineLevels.h"
#include "core/Stations.h"
#include "gameplay/GameController.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {
using namespace game::core;
using game::gameplay::makeGameController;

const std::vector<StationDefinition> bakeryStations{
    {101, StationType::IngredientShelf, IngredientType::Tomato},
    {102, StationType::IngredientShelf, IngredientType::Lettuce},
    {103, StationType::IngredientShelf, IngredientType::Mushroom},
    {104, StationType::IngredientShelf, IngredientType::Egg},
    {105, StationType::IngredientShelf, IngredientType::Milk},
    {106, StationType::IngredientShelf, IngredientType::Bread},
    {107, StationType::IngredientShelf, IngredientType::Cheese},
    {201, StationType::CuttingBoard, {}}, {202, StationType::CookingStove, {}},
    {203, StationType::PlatingCounter, {}}, {301, StationType::ServingCounter, {}},
    {401, StationType::TrashBin, {}}, {204, StationType::Oven, {}}
};

void check(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

struct Kitchen {
    std::unique_ptr<game::gameplay::GameController> game = makeGameController();
    ActionResult act(int station, ActionType action = ActionType::Interact, int player = 1)
    {
        return game->update(0, {{station, action, player}}).front();
    }
    void select(const std::string& id, int player = 1)
    {
        const auto snapshot = game->getSnapshot();
        const auto& bag = snapshot.players.at(player - 1).inventory;
        const auto found = std::find_if(bag.begin(), bag.end(), [&](const auto& slot) {
            return slot.item && itemId(*slot.item) == id;
        });
        check(found != bag.end(), "Expected item missing from bag");
        game->update(0, {{0, ActionType::Interact, player, false,
            InventorySelection{static_cast<int>(found - bag.begin())}}});
    }
    StationSnapshot station(int id) const
    {
        const auto state = game->getSnapshot();
        return *std::find_if(state.stations.begin(), state.stations.end(),
            [id](const auto& station) { return station.station.stationId == id; });
    }
    void put(int station, int player = 1)
    {
        check(act(station, ActionType::Interact, player).status == ActionStatus::Applied, "Interaction rejected");
    }
};

void testOven()
{
    auto rules = *baselineLevelRules(bakeryId);
    Kitchen kitchen;
    auto noOven = bakeryStations;
    noOven.pop_back();
    bool rejected = false;
    try { kitchen.game->startLevel(bakeryId, rules, noOven); }
    catch (const std::invalid_argument&) { rejected = true; }
    check(rejected, "Missing oven must reject level configuration");
    kitchen.game->startLevel(bakeryId, rules, bakeryStations, 2);
    kitchen.put(101);
    check(kitchen.act(204).failureReason == FailureReason::NeedsChopping, "Raw tomato must be cut");
    kitchen.put(201);
    kitchen.game->update(2.5f, {});
    kitchen.put(201);
    kitchen.put(204);
    kitchen.game->pause();
    kitchen.game->update(12, {});
    check(kitchen.station(204).progress == 0, "Pause advanced oven");
    kitchen.game->resume();
    kitchen.game->update(4.75f, {});
    check(kitchen.act(204).failureReason == FailureReason::ItemNotReady, "Oven took less than five seconds");
    kitchen.game->update(.25f, {});
    check(kitchen.station(204).secondsUntilBurned == 7, "Safety window must start at five seconds");
    const auto taken = kitchen.game->update(0, {{204, ActionType::Interact, 2, true}, {204, ActionType::Interact, 1, true}});
    check(taken[0].item && itemId(*taken[0].item) == "BAKED_TOMATO" &&
          taken[1].failureReason == FailureReason::StaleInteraction, "Only one player can take baked tomato");
    check(kitchen.act(204, ActionType::Interact, 2).failureReason == FailureReason::AlreadyBaked, "Cannot bake twice");
    kitchen.put(401, 2);
    kitchen.put(101);
    kitchen.select("RAW_TOMATO");
    kitchen.put(201);
    kitchen.game->update(2.5f, {});
    kitchen.put(201);
    kitchen.put(204);
    for (int i = 0; i < 27; ++i) kitchen.act(104, ActionType::Interact, 2);
    kitchen.game->consumeEvents();
    kitchen.game->update(5, {});
    check(kitchen.act(204, ActionType::Interact, 2).failureReason == FailureReason::InventoryFull &&
          kitchen.station(204).state == StationState::Ready, "Full bag must not remove oven item");
    kitchen.game->update(7, {});
    auto events = kitchen.game->consumeEvents();
    check(events.size() == 2 && std::holds_alternative<ProcessingFinished>(events.front()) &&
          std::holds_alternative<IngredientBurned>(events.back()), "Expected completion then burn events");
    kitchen.put(204);
    check(kitchen.act(203).failureReason == FailureReason::BurnedItem, "Burned tomato is not a recipe ingredient");
    kitchen.put(401);
    kitchen.put(101);
    kitchen.select("RAW_TOMATO");
    kitchen.put(201);
    kitchen.game->update(2.5f, {});
    kitchen.put(201);
    kitchen.put(204);
    kitchen.game->consumeEvents();
    kitchen.game->update(12, {});
    check(kitchen.station(204).state == StationState::Burned && kitchen.game->consumeEvents().size() == 2,
          "Large time step must cross both oven transitions");
    kitchen.game->startLevel(bakeryId, rules, bakeryStations, 2);
    check(kitchen.station(204).state == StationState::Idle && kitchen.game->getSnapshot().stats.burnedItems == 0,
          "Restart did not reset oven");
    PlayerInventory bag;
    bag.tryHold(Ingredient{IngredientType::Tomato, IngredientState::Chopped});
    bag.tryHold(Ingredient{IngredientType::Tomato, IngredientState::Baked});
    check(bag.slots()[0].quantity == 1 && bag.slots()[1].quantity == 1, "Baked and chopped stacks must differ");
}

void testBakeryRecipes()
{
    const auto bakery = *baselineLevelRules(bakeryId);
    auto old = *baselineLevelRules(lunchRushId);
    check(old.enabledRecipes.size() == 6 && bakery.enabledRecipes.size() == 8, "New recipes must be confined to bakery");
    RecipeBook oldRecipes(old.enabledRecipes);
    check(!oldRecipes.bestMatch({Ingredient{IngredientType::Tomato, IngredientState::Baked}}),
          "Old recipes must not accept baked tomato");
    for (const auto& recipe : bakery.enabledRecipes) {
        auto rules = bakery;
        rules.recipeWeights.assign(rules.enabledRecipes.size(), 0);
        rules.recipeWeights[&recipe - bakery.enabledRecipes.data()] = 1;
        Kitchen kitchen;
        kitchen.game->startLevel(bakeryId, rules, bakeryStations);
        const int finish = recipe.finishStation == StationType::CookingStove ? 202 : 203;
        for (auto it = recipe.requirements.rbegin(); it != recipe.requirements.rend(); ++it) {
            const Ingredient raw{it->required.ingredient.type, IngredientState::Raw};
            kitchen.put(101 + static_cast<int>(raw.type));
            kitchen.select(itemId(raw));
            for (const auto step : it->processingSteps) {
                const int station = step == StationType::Oven ? 204 : 201;
                kitchen.put(station);
                kitchen.game->update(step == StationType::Oven ? 5.0f : 2.5f, {});
                kitchen.put(station);
            }
            kitchen.put(finish);
        }
        check(kitchen.act(finish, finish == 202 ? ActionType::ConfirmStove : ActionType::ConfirmPlate).status ==
              ActionStatus::Applied, "Bakery recipe could not be confirmed");
        if (finish == 202) kitchen.game->update(6, {});
        kitchen.put(finish);
        kitchen.put(301);
        check(kitchen.game->getSnapshot().score == recipe.baseScore, "Bakery recipe incorrect score");
    }
    Kitchen missingCheese;
    missingCheese.game->startLevel(bakeryId, bakery, bakeryStations);
    missingCheese.put(101);
    missingCheese.put(201);
    missingCheese.game->update(2.5f, {});
    missingCheese.put(201);
    missingCheese.put(204);
    missingCheese.game->update(5, {});
    missingCheese.put(204);
    missingCheese.put(203);
    missingCheese.put(106);
    missingCheese.select("BREAD");
    missingCheese.put(203);
    const auto incomplete = missingCheese.act(203, ActionType::ConfirmPlate);
    check(incomplete.failureReason == FailureReason::IncompleteRecipe && incomplete.candidateRecipeId == "D08" &&
          incomplete.missingIngredients.size() == 1 &&
          incomplete.missingIngredients.front().ingredient.type == IngredientType::Cheese,
          "D08 must identify missing cheese when baked tomato and bread are present");
}

std::vector<StationDefinition> takeawayStations()
{
    auto result = bakeryStations;
    result.push_back({205, StationType::PackagingCounter, {}});
    result.push_back({302, StationType::TakeawayServingCounter, {}});
    return result;
}

LevelRules singleRecipeTakeaway(std::size_t recipe)
{
    auto rules = *baselineLevelRules(takeawayId);
    rules.recipeWeights.assign(rules.enabledRecipes.size(), 0);
    rules.recipeWeights.at(recipe) = 1;
    rules.randomSeed = 42;
    return rules;
}

void testTakeawayOrders()
{
    const auto rules = singleRecipeTakeaway(1);
    OrderBook orders(rules);
    auto active = orders.snapshot();
    check(active.size() == 2 && active[0].recipeId == active[1].recipeId &&
          active[0].fulfillment == FulfillmentType::DineIn && active[0].initialSeconds == 55 &&
          active[1].fulfillment == FulfillmentType::Takeaway && active[1].initialSeconds == 63 &&
          !active[0].isRush && !active[1].isRush, "Initial orders must be distinct by recipe and fulfillment");
    const auto delivery = orders.deliver("D02", FulfillmentType::Takeaway);
    check(delivery && delivery->orderId == active[1].orderId && delivery->scoreDelta == 185 &&
          !orders.deliver("D02", FulfillmentType::Takeaway) && orders.hasActiveOrder("D02", FulfillmentType::DineIn),
          "Takeaway must match exactly one order, not the older dine-in order");
    const auto dineIn = orders.deliver("D02");
    check(dineIn && dineIn->orderId == active[0].orderId && dineIn->scoreDelta == 160,
          "Dine-in order must keep its own identity and score");
    OrderBook expiring(rules);
    std::vector<GameEvent> events;
    RoundStats stats;
    expiring.advance(55, events, stats);
    check(expiring.recentlyExpired("D02") && !expiring.recentlyExpired("D02", FulfillmentType::Takeaway) &&
          expiring.hasActiveOrder("D02", FulfillmentType::Takeaway), "Expiry must not cross fulfillment types");

    for (const auto id : {openingDayId, lunchRushId, bakeryId}) {
        const auto old = *baselineLevelRules(id);
        OrderBook legacy(old);
        for (const auto& order : legacy.snapshot())
            check(order.fulfillment == FulfillmentType::DineIn, "Existing levels must not generate takeaway orders");
    }
    auto actual = *baselineLevelRules(takeawayId);
    actual.randomSeed = 59;
    OrderBook stress(actual);
    RoundStats stressStats;
    bool sawRushTakeaway = false;
    bool baked[2][2]{};
    for (int i = 0; i < 500; ++i) {
        const auto activeOrders = stress.snapshot();
        check(activeOrders.size() == 3, "Takeaway level must refill to three");
        for (auto order = activeOrders.begin(); order != activeOrders.end(); ++order) {
            check(std::none_of(order + 1, activeOrders.end(), [&](const auto& other) {
                return other.recipeId == order->recipeId && other.fulfillment == order->fulfillment;
            }), "Duplicate active recipe/fulfillment key");
            if (order->recipeId == "D07" || order->recipeId == "D08")
                baked[order->recipeId == "D08"][order->fulfillment == FulfillmentType::Takeaway] = true;
            if (order->isRush && order->fulfillment == FulfillmentType::Takeaway) {
                check(order->initialSeconds == 40, "Rush takeaway must get five more seconds");
                sawRushTakeaway = true;
            }
        }
        events.clear();
        stress.advance(64, events, stressStats);
        stress.refill();
    }
    check(baked[0][0] && baked[0][1] && baked[1][0] && baked[1][1],"Baked dishes must appear in both order pools");
    check(sawRushTakeaway, "Rush and takeaway must be independently supported");
    actual.recipeWeights.assign(actual.enabledRecipes.size(), 0);
    bool rejected = false;
    try { OrderBook invalid(actual); }
    catch (const std::invalid_argument&) { rejected = true; }
    check(rejected, "All-zero weights must be rejected");
}

void makeSalad(Kitchen& kitchen)
{
    for (const int shelf : {101, 102}) {
        kitchen.put(shelf);
        kitchen.put(201);
        kitchen.game->update(2.5f, {});
        kitchen.put(201);
        kitchen.put(203);
    }
    check(kitchen.act(203, ActionType::ConfirmPlate).status == ActionStatus::Applied, "Salad confirmation failed");
    kitchen.put(203);
}

void testPackaging()
{
    auto rules = singleRecipeTakeaway(0);
    const auto stations = takeawayStations();
    Kitchen kitchen;
    bool rejected = false;
    try { kitchen.game->startLevel(takeawayId, rules, bakeryStations); }
    catch (const std::invalid_argument&) { rejected = true; }
    check(rejected, "Takeaway cannot be enabled without its two stations");
    kitchen.game->startLevel(takeawayId, rules, stations, 2);
    check(kitchen.act(205).failureReason == FailureReason::InvalidItemForPackaging, "Empty hand cannot pack");
    kitchen.put(101);
    check(kitchen.act(205).failureReason == FailureReason::InvalidItemForPackaging, "Raw food cannot be packed");
    kitchen.put(401);
    makeSalad(kitchen);
    check(kitchen.act(302).failureReason == FailureReason::NeedsPackaging, "Takeaway must reject unpacked dish");
    kitchen.put(205);
    check(kitchen.act(205, ActionType::WithdrawIngredient).status == ActionStatus::NoEffect, "Packing cannot be undone");
    kitchen.game->pause();
    kitchen.game->update(3, {});
    check(kitchen.station(205).progress == 0, "Paused packaging must not advance");
    kitchen.game->resume();
    kitchen.game->update(2.25f, {});
    check(kitchen.act(205).failureReason == FailureReason::ItemNotReady, "Packaging cannot finish early");
    kitchen.game->consumeEvents();
    kitchen.game->update(.25f, {});
    const auto finished = kitchen.game->consumeEvents();
    check(finished.size() == 1 && std::holds_alternative<PackagingFinished>(finished.front()) &&
          kitchen.station(205).state == StationState::Ready, "Packaging must complete once at 2.5 seconds");
    for (int i = 0; i < 27; ++i) kitchen.put(104, 2);
    kitchen.game->update(8, {});
    check(kitchen.act(205, ActionType::Interact, 2).failureReason == FailureReason::InventoryFull &&
          kitchen.station(205).state == StationState::Ready, "Full bag must not take or spoil packed dish");
    const auto competing = kitchen.game->update(0, {{205, ActionType::Interact, 1, true}, {205, ActionType::Interact, 2, true}});
    check(competing[0].item && itemId(*competing[0].item) == "PACKED_DISH_D01" &&
          competing[1].failureReason == FailureReason::StaleInteraction, "A packed dish cannot be taken twice");
    check(kitchen.act(205).failureReason == FailureReason::AlreadyPacked &&
          kitchen.act(301).failureReason == FailureReason::NeedsTakeawayCounter &&
          kitchen.game->getSnapshot().score == 0, "Wrong station must preserve packaged item and score");
    kitchen.put(302);
    check(kitchen.game->getSnapshot().score == 155 && kitchen.game->getSnapshot().stats.completedOrders == 1,
          "Cold takeaway must deliver exactly once");
    kitchen.put(104);
    kitchen.put(202);
    kitchen.act(202, ActionType::ConfirmStove);
    kitchen.game->update(9, {});
    kitchen.put(202);
    check(kitchen.act(205).failureReason == FailureReason::BurnedItem &&
          kitchen.act(302).failureReason == FailureReason::BurnedItem, "Burned dishes cannot be packed or served");
    kitchen.put(401);
    kitchen.put(104);
    kitchen.put(202);
    kitchen.act(202, ActionType::ConfirmStove);
    kitchen.game->update(4, {});
    kitchen.put(202);
    const auto ahead = kitchen.act(205);
    check(ahead.status == ActionStatus::Applied && ahead.noActiveOrderForRecipe,
          "A recipe without a takeaway order may be packed ahead");
    kitchen.game->startLevel(takeawayId, rules, stations, 2);
    check(kitchen.station(205).state == StationState::Idle && !kitchen.station(205).processingDish,
          "Restart must clear packaging station");
    PlayerInventory bag;
    bag.tryHold(Dish{"D01"});
    bag.tryHold(Dish{"D01", PackagingState::Packed});
    bag.tryHold(Dish{"D01", PackagingState::Packed});
    check(bag.slots()[0].quantity == 1 && bag.slots()[1].quantity == 2, "Packaging must distinguish stacks");
}

void makeHot(Kitchen& kitchen, bool soup)
{
    kitchen.put(soup ? 103 : 104);
    if (soup) {
        kitchen.put(201);
        kitchen.game->update(2.5f, {});
        kitchen.put(201);
        kitchen.put(202);
        kitchen.put(105);
    }
    kitchen.put(202);
    check(kitchen.act(202, ActionType::ConfirmStove).status == ActionStatus::Applied, "Hot dish confirmation failed");
    kitchen.game->update(soup ? 6.0f : 4.0f, {});
    kitchen.put(202);
}

void testTakeawayScoreAndExpiry()
{
    auto soup = singleRecipeTakeaway(1);
    soup.initialOrders = 0;
    soup.rushProbability = 1;
    Kitchen kitchen;
    kitchen.game->startLevel(takeawayId, soup, takeawayStations());
    makeHot(kitchen, true);
    kitchen.put(301);
    makeHot(kitchen, true);
    kitchen.put(205);
    kitchen.game->update(2.5f, {});
    kitchen.put(205);
    kitchen.game->consumeEvents();
    kitchen.put(302);
    const auto events = kitchen.game->consumeEvents();
    const auto* delivered = events.empty() ? nullptr : std::get_if<OrderDelivered>(&events.front());
    check(delivered && delivered->baseScore == 160 && delivered->rushAdjustedScore == 240 &&
          delivered->packageBonus == 25 && delivered->comboBonus == 20 && delivered->scoreDelta == 285 &&
          kitchen.game->getSnapshot().score == 525, "Rush and combo must not multiply the packaging bonus");

    auto egg = singleRecipeTakeaway(2);
    egg.takeawayProbability = 1;
    kitchen.game->startLevel(takeawayId, egg, takeawayStations(), 2);
    makeHot(kitchen, false);
    kitchen.put(205);
    kitchen.game->update(2.5f, {});
    kitchen.put(205, 2);
    const auto before = kitchen.game->getSnapshot().activeOrders.front();
    const auto rejected = kitchen.game->update(before.remainingSeconds, {{302, ActionType::Interact, 2}});
    check(rejected.front().failureReason == FailureReason::ExpiredMatchingOrder &&
          kitchen.game->getSnapshot().score == 0, "An expiring order must not match a same-frame refill");
    check(kitchen.game->getSnapshot().activeOrders.front().orderId != before.orderId, "Expected new external order");
    const int newReward = kitchen.game->getSnapshot().activeOrders.front().reward;
    kitchen.put(302, 2);
    check(kitchen.game->getSnapshot().score == newReward, "Stored packed egg must serve new matching order");
}
}

int main()
{
    try {
        for (const auto level : {3, 5}) {
            const int expected = level == 3 ? 650 : 750;
            const auto rules = baselineLevelRules(baselineLevelId(level));
            check(rules && rules->targetScore == expected, "Expansion target mismatch");
            ScoreManager score;
            score.recordDelivery(expected / 2 - 1);
            check(score.stars(rules->targetScore) == 1, "Below half must earn one star");
            score.recordDelivery(1);
            check(score.stars(rules->targetScore) == 2, "Half must earn two stars");
            score.recordDelivery(expected / 2);
            check(score.stars(rules->targetScore) == 3, "Target must earn three stars");
        }
        testOven();
        testBakeryRecipes();
        testTakeawayOrders();
        for (int recipe : {6,7}) {
            auto rules = singleRecipeTakeaway(recipe);
            Kitchen kitchen;
            kitchen.game->startLevel(takeawayId,rules,takeawayStations(),2);
            const auto serveBaked = [&](bool packed) {
                kitchen.put(101); kitchen.put(201);
                kitchen.game->update(2.5F,{});
                kitchen.put(201); kitchen.put(204);
                kitchen.game->update(5,{});
                kitchen.put(204,2); kitchen.put(203,2);
                if (recipe == 7) {
                    kitchen.put(106,2); kitchen.select("BREAD",2); kitchen.put(203,2);
                    kitchen.put(107,2); kitchen.select("CHEESE",2); kitchen.put(203,2);
                }
                check(kitchen.act(203,ActionType::ConfirmPlate,2).status == ActionStatus::Applied,"Baked plate");
                kitchen.put(203,2);
                check(kitchen.act(302,ActionType::Interact,2).failureReason == FailureReason::NeedsPackaging,
                    "Unpacked baked dish must remain in inventory");
                if (!packed) { kitchen.put(301,2); return; }
                kitchen.put(205,2);
                kitchen.game->update(2.5F,{});
                kitchen.put(205);
                check(kitchen.act(301).failureReason == FailureReason::NeedsTakeawayCounter,
                    "Packed baked dish must remain in inventory");
                kitchen.put(302);
            };
            serveBaked(false);
            kitchen.game->update(5,{});
            serveBaked(true);
            check(kitchen.game->getSnapshot().stats.completedOrders == 2,"Both baked deliveries required");
        }
        testPackaging();
        testTakeawayScoreAndExpiry();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
