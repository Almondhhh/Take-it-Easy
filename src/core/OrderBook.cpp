#include "core/OrderBook.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace game::core {
namespace {
constexpr double expiryHintSeconds = 30;
constexpr std::size_t expiryHistoryLimit = 32;
}

OrderBook::OrderBook(const LevelRules& rules)
    : rules_(rules), random_(rules.randomSeed ? *rules.randomSeed : std::random_device{}())
{
    weights_ = rules.recipeWeights;
    if (weights_.empty()) {
        weights_.assign(rules.enabledRecipes.size(), 1.0);
    }
    if (weights_.size() != rules.enabledRecipes.size()) {
        throw std::invalid_argument("Each enabled recipe needs one order weight.");
    }
    if (!weights_.empty() && std::none_of(weights_.begin(), weights_.end(), [](double weight) { return weight > 0; })) {
        throw std::invalid_argument("At least one recipe must have a positive order weight.");
    }
    refillBag();
    const int initial = std::min(rules_.initialOrders, rules_.maxActiveOrders);
    for (int created = 0; created < initial && !rules_.enabledRecipes.empty(); ++created) {
        std::optional<FulfillmentType> required;
        if (rules_.takeawayProbability > 0 && rules_.takeawayProbability < 1 && initial >= 2) {
            if (created == 0) required = FulfillmentType::DineIn;
            if (created == 1) required = FulfillmentType::Takeaway;
        }
        if (!addOrder(true, required)) break;
    }
}

void OrderBook::advance(float deltaSeconds, std::vector<GameEvent>& events, RoundStats& stats)
{
    elapsedSeconds_ += deltaSeconds;
    for (auto& order : orders_) {
        order.remainingSeconds -= deltaSeconds;
        if (order.remainingSeconds <= 0.0) {
            // 大时间步可能跨过到期时刻，提示窗口从实际到期时刻计算。
            expired_.push_back({order.id, order.recipeIndex, elapsedSeconds_ + order.remainingSeconds, order.fulfillment});
            if (expired_.size() > expiryHistoryLimit) expired_.pop_front();
            events.emplace_back(OrderExpired{order.id, rules_.enabledRecipes[order.recipeIndex].recipeId,
                                             order.isRush, order.initialSeconds, order.fulfillment});
            ++stats.expiredOrders;
        }
    }
    const auto expired = std::remove_if(orders_.begin(), orders_.end(),
        [](const ActiveOrder& order) { return order.remainingSeconds <= 0.0; });
    orders_.erase(expired, orders_.end());
}

void OrderBook::refill()
{
    // HUD 固定展示三个订单位。交付或超时后，在同一次控制器更新中补齐，
    // 不让玩家面对空白订单框；去重仍由 chooseFromBag 保证。
    while (static_cast<int>(orders_.size()) < rules_.maxActiveOrders &&
           !rules_.enabledRecipes.empty()) {
        if (!addOrder(false)) break;
    }
}

void OrderBook::clear()
{
    orders_.clear();
    expired_.clear();
}

std::vector<OrderBook::ActiveOrder>::const_iterator OrderBook::findActive(
    const RecipeId& recipeId, std::optional<FulfillmentType> fulfillment) const
{
    return std::find_if(orders_.begin(), orders_.end(),
        [&](const ActiveOrder& entry) {
            return rules_.enabledRecipes[entry.recipeIndex].recipeId == recipeId &&
                   (!fulfillment || entry.fulfillment == *fulfillment);
        });
}

bool OrderBook::hasActiveOrder(const RecipeId& recipeId, std::optional<FulfillmentType> fulfillment) const
{
    return findActive(recipeId, fulfillment) != orders_.end();
}

bool OrderBook::recentlyExpired(const RecipeId& recipeId, FulfillmentType fulfillment) const
{
    return std::any_of(expired_.begin(), expired_.end(), [&](const ExpiredOrder& order) {
        return elapsedSeconds_ - order.expiredAt <= expiryHintSeconds &&
               rules_.enabledRecipes[order.recipeIndex].recipeId == recipeId && order.fulfillment == fulfillment;
    });
}

OrderDelivered OrderBook::deliveryFor(const ActiveOrder& order) const
{
    const auto& recipe = rules_.enabledRecipes[order.recipeIndex];
    const int adjusted = order.isRush ? recipe.baseScore * 3 / 2 : recipe.baseScore;
    const int bonus = order.fulfillment == FulfillmentType::Takeaway ? rules_.packageBonus : 0;
    OrderDelivered delivery{order.id, recipe.recipeId, adjusted + bonus};
    delivery.baseScore = recipe.baseScore;
    delivery.rushAdjustedScore = adjusted;
    delivery.isRush = order.isRush;
    delivery.initialSeconds = order.initialSeconds;
    delivery.fulfillment = order.fulfillment;
    delivery.packageBonus = bonus;
    return delivery;
}

std::optional<OrderDelivered> OrderBook::deliver(const RecipeId& recipeId, FulfillmentType fulfillment)
{
    const auto order = findActive(recipeId, fulfillment);
    if (order == orders_.end()) {
        return std::nullopt;
    }

    auto delivery = deliveryFor(*order);
    orders_.erase(order);
    return delivery;
}

std::vector<OrderSnapshot> OrderBook::snapshot() const
{
    std::vector<OrderSnapshot> result;
    result.reserve(orders_.size());
    for (const auto& order : orders_) {
        const auto& recipe = rules_.enabledRecipes[order.recipeIndex];
        result.push_back({order.id, recipe.recipeId, static_cast<float>(order.remainingSeconds),
                          order.initialSeconds, recipe.requirements, order.isRush, OrderStatus::Active,
                          order.fulfillment, deliveryFor(order).scoreDelta});
    }
    return result;
}

void OrderBook::refillBag()
{
    // 当前袋剩下的券可能全部属于正在制作的菜；保留它们并补入新袋，
    // 后续再逐渐消耗，避免因并发订单去重而丢弃原有权重券。
    double total = 0;
    for (double weight : weights_) if (weight > 0) total += weight;
    if (total <= 0) return;
    // 一袋约 20 张券，每道权重大于零的菜至少一张；保留原关卡的菜品频率梯度。
    for (std::size_t index = 0; index < weights_.size(); ++index) {
        if (weights_[index] <= 0) continue;
        const int tickets = std::max(1,static_cast<int>(std::lround(20.0 * weights_[index] / total)));
        for (int count=0;count<tickets;++count) bag_.push_back(index);
    }
    std::shuffle(bag_.begin(), bag_.end(), random_);
}

bool OrderBook::available(std::size_t recipe, FulfillmentType fulfillment) const
{
    return std::none_of(orders_.begin(), orders_.end(), [=](const ActiveOrder& order) {
        return order.recipeIndex == recipe && order.fulfillment == fulfillment;
    });
}

bool OrderBook::canGenerate(std::size_t recipe, std::optional<FulfillmentType> required) const
{
    if (required) return available(recipe, *required);
    return (rules_.takeawayProbability < 1 && available(recipe, FulfillmentType::DineIn)) ||
           (rules_.takeawayProbability > 0 && available(recipe, FulfillmentType::Takeaway));
}

std::size_t OrderBook::chooseFromBag(std::optional<FulfillmentType> required)
{
    // 每袋保留带权券数。先排除在做订单，再尽量避开最近两张。
    std::vector<std::size_t> candidates;
    for (auto index : bag_) {
        if (canGenerate(index, required)) candidates.push_back(index);
    }
    if (candidates.empty()) return rules_.enabledRecipes.size();
    const auto withoutRecent = std::remove_if(candidates.begin(), candidates.end(), [this](std::size_t index) {
        return std::find(recent_.begin(), recent_.end(), index) != recent_.end();
    });
    if (withoutRecent != candidates.begin()) candidates.erase(withoutRecent,candidates.end());

    // 同一制作流程连续出现时，优先选择另一类流程；权重仍参与最终抽取。
    const auto category = [this](std::size_t index) {
        const auto& recipe = rules_.enabledRecipes[index];
        bool heated = recipe.finishStation == StationType::CookingStove;
        for (const auto& need : recipe.requirements)
            heated |= std::find(need.processingSteps.begin(),need.processingSteps.end(),StationType::CookingStove) != need.processingSteps.end();
        return (heated ? 2 : 0) + (recipe.requirements.size() > 1 ? 1 : 0);
    };
    if (!recent_.empty()) {
        const int previous = category(recent_.back());
        const auto different = std::remove_if(candidates.begin(),candidates.end(),[&](std::size_t index){return category(index) == previous;});
        if (different != candidates.begin()) candidates.erase(different,candidates.end());
    }
    // 候选中相同菜谱的多张券自然体现原始权重，无需再次加权。
    std::uniform_int_distribution<std::size_t> choice(0,candidates.size()-1);
    return candidates[choice(random_)];
}

bool OrderBook::addOrder(bool initial, std::optional<FulfillmentType> required)
{
    const bool takeawayEnabled = rules_.takeawayProbability > 0;
    if (takeawayEnabled) {
        bool anyAvailable = false;
        for (std::size_t index = 0; index < weights_.size(); ++index) {
            if (weights_[index] > 0 && canGenerate(index, required)) {
                anyAvailable = true;
                break;
            }
        }
        if (!anyAvailable) return false;
    }
    if (bag_.empty()) refillBag();
    auto recipe = chooseFromBag(required);
    if (recipe >= rules_.enabledRecipes.size()) {
        // 外带关剩余券全部被活跃组合占用时换袋，不累计无法使用的旧券。
        if (takeawayEnabled) bag_.clear();
        refillBag();
        recipe = chooseFromBag(required);
    }
    if (recipe >= rules_.enabledRecipes.size()) return false;
    bag_.erase(std::find(bag_.begin(),bag_.end(),recipe));
    recent_.push_back(recipe);
    if (recent_.size() > 2) recent_.pop_front();
    const bool rush = !initial && std::bernoulli_distribution(rules_.rushProbability)(random_);
    auto fulfillment = required.value_or(FulfillmentType::DineIn);
    if (takeawayEnabled && !required && available(recipe, FulfillmentType::Takeaway)) {
        if (!available(recipe, FulfillmentType::DineIn) ||
            std::bernoulli_distribution(rules_.takeawayProbability)(random_))
            fulfillment = FulfillmentType::Takeaway;
    }
    float seconds = rush ? rules_.rushOrderSeconds : rules_.normalOrderSeconds;
    if (fulfillment == FulfillmentType::Takeaway)
        seconds += rush ? rules_.rushTakeawayExtraSeconds : rules_.takeawayExtraSeconds;
    orders_.push_back({nextOrderId_++, recipe, seconds, seconds, rush, fulfillment});
    return true;
}

} // namespace game::core
