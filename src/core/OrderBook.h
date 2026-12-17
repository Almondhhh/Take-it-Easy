#pragma once

#include "core/GameEvent.h"
#include "core/GameSnapshot.h"

#include <cstddef>
#include <random>
#include <deque>

namespace game::core {

// 管理活动订单、随机抽取和近期过期记录；借用的规则必须比订单簿活得久。
class OrderBook {
public:
    explicit OrderBook(const LevelRules& rules);

    void advance(float deltaSeconds, std::vector<GameEvent>& events, RoundStats& stats);
    void refill();
    void clear();
    bool hasActiveOrder(const RecipeId& recipeId, std::optional<FulfillmentType> fulfillment = {}) const;
    bool recentlyExpired(const RecipeId& recipeId, FulfillmentType fulfillment = FulfillmentType::DineIn) const;
    // 移除首张菜谱及履约方式匹配的订单；没有候选不改订单。
    std::optional<OrderDelivered> deliver(const RecipeId& recipeId,
                                          FulfillmentType fulfillment = FulfillmentType::DineIn);
    std::vector<OrderSnapshot> snapshot() const;

private:
    struct ActiveOrder {
        OrderId id;
        std::size_t recipeIndex;
        double remainingSeconds;
        float initialSeconds;
        bool isRush;
        FulfillmentType fulfillment;
    };
    struct ExpiredOrder {
        OrderId id;
        std::size_t recipeIndex;
        double expiredAt;
        FulfillmentType fulfillment;
    };

    std::vector<ActiveOrder>::const_iterator findActive(const RecipeId& recipeId,
                                                       std::optional<FulfillmentType> fulfillment) const;
    bool addOrder(bool initial, std::optional<FulfillmentType> required = {});
    void refillBag();
    std::size_t chooseFromBag(std::optional<FulfillmentType> required);
    bool canGenerate(std::size_t recipe, std::optional<FulfillmentType> required) const;
    bool available(std::size_t recipe, FulfillmentType fulfillment) const;
    OrderDelivered deliveryFor(const ActiveOrder& order) const;

    const LevelRules& rules_;
    std::vector<ActiveOrder> orders_;
    OrderId nextOrderId_ = 1;
    std::mt19937 random_;
    std::vector<double> weights_;
    std::vector<std::size_t> bag_;
    std::deque<std::size_t> recent_;
    std::deque<ExpiredOrder> expired_;
    double elapsedSeconds_ = 0;
};

} // namespace game::core
