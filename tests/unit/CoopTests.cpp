#include "core/BaselineLevels.h"
#include "gameplay/GameController.h"
#include "presentation/audio/AudioManager.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

using namespace game::core;
using game::gameplay::GameController;
using game::gameplay::makeGameController;

namespace {
const std::vector<StationDefinition> kitchen{
    {101,StationType::IngredientShelf,IngredientType::Tomato},
    {102,StationType::IngredientShelf,IngredientType::Lettuce},
    {104,StationType::IngredientShelf,IngredientType::Egg},
    {201,StationType::CuttingBoard,{}}, {202,StationType::CookingStove,{}},
    {203,StationType::PlatingCounter,{}}, {301,StationType::ServingCounter,{}},
    {401,StationType::TrashBin,{}}
};
void require(bool ok,const char* message) { if (!ok) throw std::runtime_error(message); }
LevelRules rules(const char* recipe) {
    auto setup = *baselineLevelRules(openingDayId);
    const auto matching = std::find_if(setup.enabledRecipes.begin(),setup.enabledRecipes.end(),
        [recipe](const RecipeDefinition& entry) { return entry.recipeId == recipe; });
    const auto selected = *matching;
    setup.enabledRecipes = {selected};
    setup.recipeWeights = {1};
    setup.initialOrders = setup.maxActiveOrders = 1;
    return setup;
}
std::string held(const GameSnapshot& state,int id) {
    const auto& bag = state.players[id-1];
    const auto& slot = bag.inventory[bag.selectedSlot];
    return slot.item ? itemId(*slot.item) : "";
}
void accepted(const std::vector<ActionResult>& results) {
    require(!results.empty() && std::all_of(results.begin(),results.end(),[](const ActionResult& result) {
        return result.status == ActionStatus::Applied;
    }),"Expected applied actions");
}
void cook(GameController& game,int player) {
    accepted(game.update(0,{{104,ActionType::Interact,player},{202,ActionType::Interact,player},
                           {202,ActionType::ConfirmStove,player}}));
    accepted(game.update(4,{{202,ActionType::Interact,player,true}}));
}
void deliveries() {
    auto game = makeGameController();
    game->startLevel(openingDayId,rules("D03"),kitchen,2);
    const auto pickups = game->update(0,{{104,ActionType::Interact,2},{104,ActionType::Interact,1}});
    accepted(pickups);
    require(pickups[0].playerId == 2 && held(game->getSnapshot(),1) == "RAW_EGG" &&
        held(game->getSnapshot(),2) == "RAW_EGG","Shared shelf follows input order, with independent bags");
    accepted(game->update(0,{{401,ActionType::Interact,1},{401,ActionType::Interact,2}}));
    cook(*game,1);
    cook(*game,2);
    const auto before = game->getSnapshot();
    const auto results = game->update(0,{{301,ActionType::Interact,2},{301,ActionType::Interact,1}});
    auto after = game->getSnapshot();
    require(results[0].status == ActionStatus::Applied && results[1].status == ActionStatus::Rejected &&
        after.score == 100 && after.stats.completedOrders == 1 && after.activeOrders[0].orderId != before.activeOrders[0].orderId &&
        held(after,1) == "DISH_D03" && held(after,2).empty(),"One order can only be served once in a frame");
    accepted(game->update(0,{{301,ActionType::Interact,1}}));
    after = game->getSnapshot();
    require(after.score == 220 && after.combo == 2 && after.maxCombo == 2 &&
        after.remainingSeconds == before.remainingSeconds,"Team combo counts both actors; no duplicated clock");
    std::vector<int> deliveredBy;
    for (const auto& event : game->consumeEvents())
        if (const auto* delivered = std::get_if<OrderDelivered>(&event)) deliveredBy.push_back(delivered->playerId);
    require(deliveredBy == std::vector<int>{2,1},"Delivery events show actual actor");
    game->restartLevel();
    after = game->getSnapshot();
    require(after.players.size() == 2 && held(after,1).empty() && held(after,2).empty() &&
        after.score == 0 && after.maxCombo == 0 && game->consumeEvents().empty(),"Restart resets both actors and world");
    game->startLevel(openingDayId,rules("D03"),kitchen);
    require(game->getSnapshot().players.size()==1 &&
        game->update(0,{{104,ActionType::Interact,2}})[0].failureReason == FailureReason::InvalidPlayer &&
        !game->getSnapshot().heldItem,"Single-player rejects second actor");
}
void sharedWork() {
    auto game = makeGameController();
    game->startLevel(openingDayId,rules("D01"),kitchen,2);
    accepted(game->update(0,{{101,ActionType::Interact,1},{102,ActionType::Interact,2}}));
    auto results = game->update(0,{{201,ActionType::Interact,1},{201,ActionType::Interact,2}});
    require(results[0].status == ActionStatus::Applied && results[1].status == ActionStatus::Rejected &&
        held(game->getSnapshot(),2) == "RAW_LETTUCE","Shared board cannot consume both");
    game->pause();
    const auto whenPaused = game->getSnapshot().remainingSeconds;
    require(game->update(90,{{201,ActionType::Interact,2,true}}).empty() &&
        game->getSnapshot().remainingSeconds == whenPaused,"Pause freezes both actors and global time");
    game->resume();
    results = game->update(2.5,{{201,ActionType::Interact,1,true},{201,ActionType::Interact,2,true}});
    require(results[0].status == ActionStatus::Applied && results[1].failureReason == FailureReason::StaleInteraction &&
        held(game->getSnapshot(),2) == "RAW_LETTUCE","Losing a pickup cannot become deposit");
    accepted(game->update(0,{{201,ActionType::Interact,2}}));
    accepted(game->update(2.5,{{201,ActionType::Interact,2,true}}));
    accepted(game->update(0,{{203,ActionType::Interact,1},{203,ActionType::Interact,2},
                            {203,ActionType::ConfirmPlate,1},{203,ActionType::Interact,2},
                            {301,ActionType::Interact,2}}));
    require(game->getSnapshot().score == 130 && game->getSnapshot().stats.completedOrders == 1,
        "Both players can contribute ingredients then confirm, take and serve in order");

    game->startLevel(openingDayId,rules("D03"),kitchen,2);
    for (int i=0; i<27; ++i) accepted(game->update(0,{{104,ActionType::Interact,1}}));
    accepted(game->update(0,{{104,ActionType::Interact,2},{202,ActionType::Interact,2},{202,ActionType::ConfirmStove,2}}));
    results = game->update(4,{{202,ActionType::Interact,1,true},{202,ActionType::Interact,2,true}});
    require(results[0].failureReason == FailureReason::InventoryFull && results[1].status == ActionStatus::Applied &&
        held(game->getSnapshot(),2) == "DISH_D03","Full bag must not remove the dish");
    accepted(game->update(0,{{0,ActionType::Interact,2,false,InventorySelection{7}},
        {0,ActionType::Interact,2,false,InventorySelection{1,true}}}));
    require(game->getSnapshot().players[1].selectedSlot == 8 && game->getSnapshot().players[0].selectedSlot == 0,
        "Queued selects are ordered and isolated");
}
}
int main() {
    using namespace restaurant::presentation;
    static_assert(resultSound(0)==Sound::Lose && resultSound(1)==Sound::Win &&
                  resultSound(2)==Sound::Win && resultSound(3)==Sound::WinThreeStars);
    try { deliveries(); sharedWork(); }
    catch(const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
