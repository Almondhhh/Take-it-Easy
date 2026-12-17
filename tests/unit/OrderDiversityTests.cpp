#include "core/BaselineLevels.h"
#include "core/OrderBook.h"
#include <algorithm>
#include <iostream>
#include <cmath>
#include <numeric>
#include <set>
#include <stdexcept>

using namespace game::core;

static void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

static void traceLevel(const LevelId& level, unsigned seed) {
    auto rules = *baselineLevelRules(level);
    require(rules.enabledRecipes.size() == (level == openingDayId ? 4U : 6U),"Incorrect recipe unlock count.");
    require((level == openingDayId && rules.targetScore == 500 && rules.maxActiveOrders == 2) ||
            (level == lunchRushId && rules.targetScore == 800 && rules.maxActiveOrders == 3),
            "Level difficulty parameters changed.");
    const auto expectedOrders = level == openingDayId ? 2U : 3U;
    require(rules.initialOrders == expectedOrders,"Incorrect initial order count.");
    rules.randomSeed = seed;
    const double total = std::accumulate(rules.recipeWeights.begin(),rules.recipeWeights.end(),0.0);
    int bagSize=0;
    for(const double weight:rules.recipeWeights) {
        const int tickets=std::max(1,static_cast<int>(std::lround(20.0*weight/total)));
        bagSize+=tickets;
    }
    OrderBook book(rules);
    require(book.snapshot().size() == expectedOrders,"Initial order slots are not full.");
    std::set<OrderId> recorded;
    std::vector<RecipeId> sequence;
    std::cout << level << " seed=" << seed << '\n';
    while (sequence.size() < static_cast<std::size_t>(bagSize*2)) {
        const auto active = book.snapshot();
        require(active.size() == expectedOrders,"An order slot stayed empty after delivery.");
        std::set<RecipeId> unique;
        for (const auto& order : active) {
            require(unique.insert(order.recipeId).second,"Duplicate active recipe.");
            if (recorded.insert(order.orderId).second) {
                sequence.push_back(order.recipeId);
                if (sequence.size() <= 12)
                    std::cout << order.orderId << ' ' << order.recipeId << ' '
                              << (order.isRush ? "rush" : "normal") << '\n';
            }
        }
        if (sequence.size() >= static_cast<std::size_t>(bagSize*2)) break;
        require(!active.empty(),"No active order to advance bag.");
        require(book.deliver(active.front().recipeId).has_value(),"Delivery failed.");
        book.refill();
        require(book.snapshot().size() == expectedOrders,"Delivery did not immediately refill the order slot.");
    }
    std::vector<int> counts(rules.enabledRecipes.size());
    for (const auto& recipe : sequence) ++counts[std::stoi(recipe.substr(1))-1];
    for (std::size_t i=0;i<counts.size();++i)
        require(counts[i] > 0,"A recipe never appeared after multiple bags.");
    int recentRepeats=0;
    for (std::size_t i=2;i<sequence.size();++i)
        if (sequence[i] == sequence[i-1] || sequence[i] == sequence[i-2]) ++recentRepeats;
    require(recentRepeats <= 3,"Recent-order avoidance failed too often.");
    // 同时超时的订单必须在同一轮回填，保持关卡规定的订单数量。
    OrderBook expiredBook(rules);
    std::vector<GameEvent> events;
    RoundStats stats;
    expiredBook.advance(70.0F,events,stats);
    require(stats.expiredOrders == expectedOrders,"Order expiry count was lost.");
    expiredBook.refill();
    require(expiredBook.snapshot().size() == expectedOrders,"Expired orders were not immediately refilled.");
}

int main() {
    try {
        traceLevel(openingDayId,2201);
        traceLevel(lunchRushId,2202);
        std::cout << "Order diversity checks passed.\n";
    } catch (const std::exception& ex) { std::cerr << ex.what() << '\n'; return 1; }
}
