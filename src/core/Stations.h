#pragma once

#include "core/OrderBook.h"
#include "core/PlayerInventory.h"
#include "core/RecipeBook.h"
#include "core/ScoreManager.h"

#include <memory>

namespace game::core {

// 工位只在本次调用中借用玩家背包及整局订单、计分和事件。
struct InteractionContext {
    PlayerInventory& inventory;
    const RecipeBook& recipes;
    OrderBook& orders;
    std::vector<GameEvent>& events;
    RoundStats& stats;
    ScoreManager& score;
    PlayerId playerId = 1;
};

// 掌管工位身份与业务状态；地图只改变位置，不替换这个对象。
class Interactable {
public:
    explicit Interactable(StationDefinition definition);
    virtual ~Interactable() = default;

    StationId id() const;
    virtual ActionResult interact(ActionType action, InteractionContext& context) = 0;
    virtual void advance(float deltaSeconds, InteractionContext& context);
    virtual StationSnapshot snapshot() const;

protected:
    StationDefinition definition_;
};

std::unique_ptr<Interactable> makeStation(const StationDefinition& definition);

} // namespace game::core
