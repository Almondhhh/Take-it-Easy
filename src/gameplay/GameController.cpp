#include "gameplay/GameController.h"

#include "core/Stations.h"

#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace game::gameplay {
namespace {

using namespace core;

void checkRecipeStations(const LevelRules& rules, const std::vector<StationDefinition>& objects)
{
    const auto hasStation = [&](StationType type) {
        return std::any_of(objects.begin(), objects.end(),
            [&](const StationDefinition& object) { return object.type == type; });
    };
    if (!rules.enabledRecipes.empty() && !hasStation(StationType::ServingCounter)) {
        throw std::invalid_argument("An order kitchen requires a serving counter.");
    }
    if (rules.takeawayProbability > 0 &&
        (!hasStation(StationType::PackagingCounter) || !hasStation(StationType::TakeawayServingCounter))) {
        throw std::invalid_argument("Takeaway orders require a packaging station and takeaway counter.");
    }
    for (const auto& recipe : rules.enabledRecipes) {
        if (!hasStation(recipe.finishStation)) {
            throw std::invalid_argument("Missing finish station for recipe " + recipe.recipeId + ".");
        }
        for (const auto& requirement : recipe.requirements) {
            const auto ingredientType = requirement.required.ingredient.type;
            const bool hasIngredient = std::any_of(objects.begin(), objects.end(),
                [&](const StationDefinition& object) {
                    return object.type == StationType::IngredientShelf && object.ingredientType == ingredientType;
                });
            const bool hasProcessing = std::all_of(requirement.processingSteps.begin(),
                requirement.processingSteps.end(), hasStation);
            if (!hasIngredient || !hasProcessing) {
                throw std::invalid_argument("The kitchen cannot prepare recipe " + recipe.recipeId + ".");
            }
        }
    }
}

// 规则比借用它的菜谱簿及订单簿活得更久，整局在固定地址管理。
class Round {
public:
    Round(const LevelRules& levelRules, const std::vector<StationDefinition>& objects, int count)
        : rules(levelRules), definitions(objects), recipes(rules.enabledRecipes),
          orders(rules), playerCount(count), remainingSeconds(rules.durationSeconds)
    {
        std::unordered_set<StationId> ids;
        for (const auto& object : definitions) {
            if (!ids.insert(object.stationId).second) {
                throw std::invalid_argument("Station IDs must be unique within a level.");
            }
            stations.push_back(makeStation(object));
        }
        checkRecipeStations(rules, definitions);
    }

    Round(const Round&) = delete;
    Round& operator=(const Round&) = delete;

    bool hasPlayer(PlayerId id) const { return id >= 1 && id <= playerCount; }

    InteractionContext interactionContext(PlayerId id)
    {
        return {inventories[id-1], recipes, orders, events, stats, score, id};
    }

    ActionResult interact(const InteractAction& action, InteractionContext& context)
    {
        if (action.selection) {
            const auto selection = *action.selection;
            context.inventory.selectSlot(selection.slot + (selection.relative ? context.inventory.selectedSlot() : 0));
            ActionResult result;
            result.status = ActionStatus::Applied;
            return result;
        }
        const auto found = std::find_if(stations.begin(), stations.end(),
            [&](const auto& station) { return station->id() == action.stationId; });
        if (found == stations.end()) {
            return {};
        }
        if (action.takeOnly && action.actionType == ActionType::Interact) {
            const auto state = (*found)->snapshot().state;
            if (state != StationState::Ready && state != StationState::Burned &&
                state != StationState::DishReady && state != StationState::Processing) {
                ActionResult result;
                result.status = ActionStatus::Rejected;
                result.failureReason = FailureReason::StaleInteraction;
                return result;
            }
        }
        return (*found)->interact(action.actionType, context);
    }

    void finish()
    {
        phase = GamePhase::Result;
        remainingSeconds = 0.0;
        orders.clear();
        events.emplace_back(LevelEnded{});
    }

    LevelRules rules;
    std::vector<StationDefinition> definitions;
    RecipeBook recipes;
    OrderBook orders;
    std::array<PlayerInventory,2> inventories;
    int playerCount;
    std::vector<std::unique_ptr<Interactable>> stations;
    std::vector<GameEvent> events;
    RoundStats stats;
    double remainingSeconds;
    GamePhase phase = GamePhase::Playing;
    ScoreManager score;
};

class RestaurantGame final : public GameController {
public:
    void startLevel(const LevelId&, const LevelRules& rules,
                    const std::vector<StationDefinition>& objects, int playerCount) override
    {
        if (playerCount != 1 && playerCount != 2) throw std::invalid_argument("Unsupported player count.");
        round_ = std::make_unique<Round>(rules, objects, playerCount);
    }

    std::vector<ActionResult> update(float deltaSeconds, const std::vector<InteractAction>& actions,
                                     bool freezeOrderClock) override
    {
        if (!round_ || round_->phase != GamePhase::Playing) {
            return {};
        }

        auto& round = *round_;
        if (!freezeOrderClock) {
            round.remainingSeconds -= deltaSeconds;
            if (round.remainingSeconds <= 0.0) {
                round.finish();
                return {};
            }
            round.score.advance(deltaSeconds);
            const int expiredBefore = round.stats.expiredOrders;
            round.orders.advance(deltaSeconds, round.events, round.stats);
            if (round.stats.expiredOrders != expiredBefore) {
                round.score.breakCombo();
            }
        }
        // 共享工位每帧只推进一次，随后按原顺序串行处理两人命令。
        auto clockContext = round.interactionContext(1);
        for (const auto& station : round.stations) {
            station->advance(deltaSeconds, clockContext);
        }

        std::vector<ActionResult> results;
        results.reserve(actions.size());
        for (const auto& action : actions) {
            ActionResult result;
            if (round.hasPlayer(action.playerId)) {
                auto context = round.interactionContext(action.playerId);
                result = round.interact(action, context);
                if (result.status == ActionStatus::Rejected && !result.item &&
                    action.actionType == ActionType::Interact)
                    result.item = context.inventory.heldItem();
            } else {
                result.status = ActionStatus::Rejected;
                result.failureReason = FailureReason::InvalidPlayer;
            }
            result.playerId = action.playerId;
            result.stationId = action.stationId;
            result.actionType = action.actionType;
            results.push_back(std::move(result));
        }
        if (!freezeOrderClock) round.orders.refill();
        return results;
    }

    void pause() override
    {
        if (round_ && round_->phase == GamePhase::Playing) {
            round_->phase = GamePhase::Paused;
        }
    }

    void resume() override
    {
        if (round_ && round_->phase == GamePhase::Paused) {
            round_->phase = GamePhase::Playing;
        }
    }

    void restartLevel() override
    {
        if (round_) {
            round_ = std::make_unique<Round>(round_->rules, round_->definitions, round_->playerCount);
        }
    }

    void selectInventorySlot(int index, PlayerId id) override
    {
        if (round_ && round_->phase == GamePhase::Playing && round_->hasPlayer(id))
            round_->inventories[id-1].selectSlot(index);
    }

    GameSnapshot getSnapshot() const override
    {
        GameSnapshot snapshot;
        if (!round_) {
            return snapshot;
        }

        const auto& round = *round_;
        snapshot.phase = round.phase;
        snapshot.remainingSeconds = static_cast<float>(round.remainingSeconds);
        snapshot.score = round.score.points();
        snapshot.combo = round.score.combo();
        snapshot.maxCombo = round.score.maxCombo();
        snapshot.comboRemaining = round.score.comboRemaining();
        snapshot.comboWindow = ScoreManager::comboWindow;
        snapshot.pointsToNextStar = round.score.pointsToNextStar(round.rules.targetScore);
        snapshot.stars = round.score.stars(round.rules.targetScore);
        snapshot.targetReached = round.score.targetReached(round.rules.targetScore);
        snapshot.totalComboBonus = round.score.comboBonus();
        snapshot.totalRushBonus = round.score.rushBonus();
        snapshot.targetScore = round.rules.targetScore;
        snapshot.heldItem = round.inventories[0].heldItem();
        for (PlayerId id = 1; id <= round.playerCount; ++id) {
            const auto& inventory = round.inventories[id-1];
            snapshot.players.push_back({id, inventory.slots(), inventory.selectedSlot()});
        }
        snapshot.inventorySlots = snapshot.players[0].inventory;
        snapshot.selectedSlot = snapshot.players[0].selectedSlot;
        snapshot.activeOrders = round.orders.snapshot();
        snapshot.stats = round.stats;

        snapshot.stations.reserve(round.stations.size());
        for (const auto& station : round.stations) {
            snapshot.stations.push_back(station->snapshot());
        }
        return snapshot;
    }

    std::vector<GameEvent> consumeEvents() override
    {
        if (!round_) {
            return {};
        }
        return std::exchange(round_->events, {});
    }

private:
    std::unique_ptr<Round> round_;
};

} // namespace

std::unique_ptr<GameController> makeGameController()
{
    return std::make_unique<RestaurantGame>();
}

} // namespace game::gameplay
