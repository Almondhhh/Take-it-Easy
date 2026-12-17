#include "core/Stations.h"

#include <stdexcept>
#include <utility>

namespace game::core {
namespace {

constexpr float cuttingSeconds = 2.5f;
constexpr float mushroomCookingSeconds = 6.0f;
constexpr float eggCookingSeconds = 4.0f;
constexpr float burnDelaySeconds = 5.0f;
constexpr float bakingSeconds = 5.0f;
constexpr float bakingSafetySeconds = 7.0f;
constexpr float packagingSeconds = 2.5f;
constexpr std::size_t plateCapacity = 3;

ActionResult applied()
{
    return {ActionStatus::Applied, FailureReason::None, {}, {}};
}

ActionResult rejected(FailureReason reason)
{
    return {ActionStatus::Rejected, reason, {}, {}};
}

ActionResult waiting(double remainingSeconds)
{
    auto result = rejected(FailureReason::ItemNotReady);
    result.remainingProcessingSeconds = static_cast<float>(remainingSeconds);
    return result;
}

bool isBurned(const Item& item)
{
    const auto* ingredient = std::get_if<Ingredient>(&item);
    return std::holds_alternative<BurnedDish>(item) ||
           (ingredient && ingredient->state == IngredientState::Burned);
}

bool needsChopping(const Ingredient& ingredient, const RecipeBook& recipes, StationType station)
{
    return ingredient.state == IngredientState::Raw &&
           recipes.bestMatch({Ingredient{ingredient.type, IngredientState::Chopped}}, station).has_value();
}

ActionResult receive(PlayerInventory& inventory, const Item& item, bool selectReceived)
{
    auto result = applied();
    result.item = item;
    if (!inventory.tryHold(item, selectReceived, &result.receivedSlot)) {
        result.status = ActionStatus::Rejected;
        result.failureReason = FailureReason::InventoryFull;
    }
    return result;
}

ActionResult confirmed(const RecipeId& recipeId, const OrderBook& orders)
{
    auto result = applied();
    result.candidateRecipeId = recipeId;
    result.noActiveOrderForRecipe = !orders.hasActiveOrder(recipeId);
    return result;
}

class IngredientShelf final : public Interactable {
public:
    using Interactable::Interactable;

    ActionResult interact(ActionType action, InteractionContext& context) override
    {
        if (action != ActionType::Interact) {
            return {};
        }
        const Ingredient ingredient{*definition_.ingredientType, IngredientState::Raw};
        return receive(context.inventory, ingredient, false);
    }
};

class Workstation : public Interactable {
public:
    using Interactable::Interactable;

    StationSnapshot snapshot() const override
    {
        auto result = Interactable::snapshot();
        result.state = state_;
        return result;
    }

protected:
    StationState state_ = StationState::Idle;
};

class ProcessingStation : public Workstation {
public:
    ProcessingStation(StationDefinition definition, IngredientState finishedState,
                      float burnDelay)
        : Workstation(std::move(definition)), finishedState_(finishedState),
          burnDelay_(burnDelay)
    {
    }

    ActionResult interact(ActionType action, InteractionContext& context) override
    {
        if (action != ActionType::Interact) {
            return {};
        }
        // 已完成的食材可直接收进背包空位或同 ID 堆叠，不要求先切到空手格。
        // 接收成功后自动选中食材所在格；失败时选中格和工位物品均保持不变。
        if (state_ == StationState::Processing) return waiting(remainingSeconds_);
        if (item_ && (state_ == StationState::Ready || state_ == StationState::Burned)) {
            auto result = receive(context.inventory, *item_, true);
            if (result.status == ActionStatus::Rejected) return result;
            item_.reset();
            state_ = StationState::Idle;
            return result;
        }
        const auto& held = context.inventory.heldItem();
        if (!held) return {};
        if (state_ != StationState::Idle) {
            if (item_ && state_ != StationState::Processing && !context.inventory.canHold(*item_))
                return rejected(FailureReason::InventoryFull);
            return rejected(FailureReason::StationBusy);
        }

        if (isBurned(*held)) return rejected(FailureReason::BurnedItem);
        const auto* ingredient = std::get_if<Ingredient>(&*held);
        if (ingredient == nullptr) {
            return rejected(FailureReason::InvalidIngredientForStation);
        }
        const auto reason = rejectionReason(*ingredient);
        if (reason != FailureReason::None) {
            return rejected(reason);
        }
        item_ = *ingredient;
        duration_ = processingSeconds(*ingredient);
        context.inventory.clear();
        state_ = StationState::Processing;
        remainingSeconds_ = duration_;
        return applied();
    }

    void advance(float deltaSeconds, InteractionContext& context) override
    {
        double remainingFrameSeconds = deltaSeconds;
        if (state_ == StationState::Processing) {
            if (remainingFrameSeconds < remainingSeconds_) {
                remainingSeconds_ -= remainingFrameSeconds;
                return;
            }
            remainingFrameSeconds -= remainingSeconds_;
            state_ = StationState::Ready;
            item_->state = finishedState_;
            remainingSeconds_ = burnDelay_;
            context.events.emplace_back(ProcessingFinished{id(), *item_});
        }
        if (state_ == StationState::Ready && burnDelay_ > 0.0) {
            remainingSeconds_ -= remainingFrameSeconds;
            if (remainingSeconds_ <= 0.0) {
                state_ = StationState::Burned;
                item_->state = IngredientState::Burned;
                ++context.stats.burnedItems;
                context.events.emplace_back(IngredientBurned{id(), item_->type});
            }
        }
    }

    StationSnapshot snapshot() const override
    {
        auto result = Workstation::snapshot();
        result.processingItem = item_;
        if (state_ == StationState::Processing) {
            result.progress = static_cast<float>(1.0 - remainingSeconds_ / duration_);
            result.remainingProcessingSeconds = static_cast<float>(remainingSeconds_);
        }
        if (state_ == StationState::Ready && burnDelay_ > 0.0) {
            result.secondsUntilBurned = static_cast<float>(remainingSeconds_);
            result.burnWindowSeconds = static_cast<float>(burnDelay_);
        }
        return result;
    }

private:
    virtual FailureReason rejectionReason(const Ingredient& ingredient) const = 0;

    virtual double processingSeconds(const Ingredient&) const = 0;

    IngredientState finishedState_;
    double duration_ = 0;
    double burnDelay_;
    double remainingSeconds_ = 0.0;
    std::optional<Ingredient> item_;
};

class CuttingBoard final : public ProcessingStation {
public:
    explicit CuttingBoard(StationDefinition definition)
        : ProcessingStation(std::move(definition), IngredientState::Chopped, 0.0f)
    {
    }

private:
    double processingSeconds(const Ingredient&) const override { return cuttingSeconds; }

    FailureReason rejectionReason(const Ingredient& ingredient) const override
    {
        if (ingredient.type == IngredientType::Egg && ingredient.state == IngredientState::Raw) {
            return FailureReason::EggCannotBeChopped;
        }
        if (ingredient.state == IngredientState::Chopped) return FailureReason::AlreadyChopped;
        if (ingredient.state == IngredientState::Raw &&
            (ingredient.type == IngredientType::Tomato ||
             ingredient.type == IngredientType::Lettuce ||
             ingredient.type == IngredientType::Mushroom)) {
            return FailureReason::None;
        }
        if (ingredient.state == IngredientState::Raw) return FailureReason::IngredientDoesNotNeedChopping;
        return FailureReason::InvalidIngredientForStation;
    }
};

class Oven final : public ProcessingStation {
public:
    explicit Oven(StationDefinition definition)
        : ProcessingStation(std::move(definition), IngredientState::Baked, bakingSafetySeconds)
    {
    }

private:
    double processingSeconds(const Ingredient&) const override { return bakingSeconds; }

    FailureReason rejectionReason(const Ingredient& ingredient) const override
    {
        if (ingredient.type != IngredientType::Tomato) return FailureReason::InvalidIngredientForStation;
        switch (ingredient.state) {
        case IngredientState::Chopped: return FailureReason::None;
        case IngredientState::Raw: return FailureReason::NeedsChopping;
        case IngredientState::Baked: return FailureReason::AlreadyBaked;
        default: return FailureReason::InvalidIngredientForStation;
        }
    }
};

class CookingStove final : public Workstation {
public:
    explicit CookingStove(StationDefinition definition)
        : Workstation(std::move(definition)) {}

    ActionResult interact(ActionType action, InteractionContext& context) override {
        if (action == ActionType::ConfirmStove) return confirm(context);
        if (action == ActionType::WithdrawIngredient) return undo(context.inventory);
        if (action != ActionType::Interact) return {};
        if (state_ == StationState::Processing) return waiting(remaining_);
        if (state_ == StationState::Ready || state_ == StationState::Burned) {
            const Item item = state_ == StationState::Burned ? Item{BurnedDish{dish_->recipeId}} : Item{*dish_};
            auto result = receive(context.inventory, item, true);
            if (result.status == ActionStatus::Rejected) return result;
            contents_.clear(); dish_.reset(); state_ = StationState::Idle;
            return result;
        }
        const auto& held = context.inventory.heldItem();
        if (!held) return {};
        if (isBurned(*held)) return rejected(FailureReason::BurnedItem);
        const auto* ingredient = std::get_if<Ingredient>(&*held);
        if (!ingredient) return rejected(FailureReason::InvalidIngredientForStation);
        auto proposed = contents_;
        proposed.push_back(*ingredient);
        auto match = context.recipes.bestMatch(proposed,StationType::CookingStove);
        if (!match) return rejected(needsChopping(*ingredient, context.recipes, StationType::CookingStove) ?
            FailureReason::NeedsChopping : FailureReason::InvalidIngredientForStation);
        context.inventory.clear();
        contents_ = std::move(proposed);
        // E 只收集材料；完整配方也必须由玩家按 F 确认后才开始加热。
        state_ = StationState::Plating;
        return applied();
    }
    ActionResult confirm(InteractionContext& context) {
        if (state_ == StationState::Processing) return waiting(remaining_);
        if (state_ == StationState::Ready || state_ == StationState::Burned)
            return rejected(FailureReason::DishReadyTakeFirst);
        if (contents_.empty()) return {};
        auto match=context.recipes.bestMatch(contents_,StationType::CookingStove);
        if (!match) return rejected(FailureReason::InvalidIngredientForStation);
        if (!match->missingIngredients.empty())
            return {ActionStatus::Rejected,FailureReason::IncompleteRecipe,
                    std::move(match->recipeId),std::move(match->missingIngredients)};
        dish_=Dish{match->recipeId};
        remaining_=match->recipeId=="D03" ? eggCookingSeconds : mushroomCookingSeconds;
        duration_=remaining_;
        state_=StationState::Processing;
        return confirmed(dish_->recipeId, context.orders);
    }
    ActionResult undo(PlayerInventory& inventory) {
        if (state_ == StationState::Processing) return waiting(remaining_);
        if (state_ == StationState::Ready || state_ == StationState::Burned)
            return rejected(FailureReason::DishReadyTakeFirst);
        if (contents_.empty()) return {};
        auto result = receive(inventory, contents_.back(), true);
        if (result.status == ActionStatus::Rejected) return result;
        contents_.pop_back();
        if (contents_.empty()) state_=StationState::Idle;
        return result;
    }
    void advance(float dt, InteractionContext& context) override {
        if (state_ == StationState::Processing) {
            remaining_ -= dt;
            if (remaining_ <= 0) {
                state_ = StationState::Ready;
                remaining_ = burnDelaySeconds + remaining_;
                context.events.emplace_back(DishCookingFinished{id(), dish_->recipeId});
            }
        } else if (state_ == StationState::Ready) remaining_ -= dt;
        if (state_ == StationState::Ready && remaining_ <= 0) {
            state_ = StationState::Burned;
            ++context.stats.burnedItems;
            context.events.emplace_back(DishBurned{id(), dish_->recipeId});
        }
    }
    StationSnapshot snapshot() const override {
        auto result = Workstation::snapshot();
        result.plateContents = contents_;
        if (state_ == StationState::Ready) {
            result.readyDish = dish_;
            result.secondsUntilBurned = static_cast<float>(remaining_);
            result.burnWindowSeconds = burnDelaySeconds;
        }
        if (state_ == StationState::Processing) {
            result.progress = static_cast<float>(1.0-remaining_/duration_);
            result.remainingProcessingSeconds = static_cast<float>(remaining_);
        }
        if (state_ == StationState::Burned) result.burnedDish = BurnedDish{dish_->recipeId};
        return result;
    }
private:
    std::vector<Ingredient> contents_;
    std::optional<Dish> dish_;
    double remaining_ = 0, duration_ = 0;
};

class PlatingCounter final : public Workstation {
public:
    using Workstation::Workstation;

    ActionResult interact(ActionType action, InteractionContext& context) override
    {
        if (state_ == StationState::DishReady) {
            if (action != ActionType::Interact) {
                return rejected(FailureReason::DishReadyTakeFirst);
            }
            // 有空位或同 ID 堆叠位即可取回，当前选中格无需先切成空手。
            auto result = receive(context.inventory, *dish_, true);
            if (result.status == ActionStatus::Rejected) return result;
            dish_.reset();
            state_ = StationState::Idle;
            return result;
        }

        switch (action) {
        case ActionType::Interact:
            return addIngredient(context);
        case ActionType::ConfirmPlate:
            return confirm(context);
        case ActionType::WithdrawIngredient:
            return undo(context.inventory);
        }
        return {};
    }

    StationSnapshot snapshot() const override
    {
        auto result = Workstation::snapshot();
        result.plateContents = plate_;
        result.readyDish = dish_;
        return result;
    }

private:
    ActionResult addIngredient(InteractionContext& context)
    {
        const auto& held = context.inventory.heldItem();
        if (!held) {
            return {};
        }
        if (isBurned(*held)) return rejected(FailureReason::BurnedItem);
        const auto* ingredient = std::get_if<Ingredient>(&*held);
        if (ingredient && needsChopping(*ingredient, context.recipes, StationType::PlatingCounter))
            return rejected(FailureReason::NeedsChopping);
        if (!ingredient) return rejected(FailureReason::InvalidIngredientForStation);

        auto candidate = plate_;
        candidate.push_back(*ingredient);
        if (candidate.size() > plateCapacity) return rejected(FailureReason::PlateFull);
        if (!context.recipes.bestMatch(candidate)) {
            auto bakedCandidate = candidate;
            if (ingredient->type == IngredientType::Tomato && ingredient->state == IngredientState::Chopped) {
                bakedCandidate.back().state = IngredientState::Baked;
                if (context.recipes.bestMatch(bakedCandidate)) return rejected(FailureReason::NeedsBaking);
            }
            if (!context.recipes.bestMatch({*ingredient}))
                return rejected(FailureReason::InvalidIngredientForStation);
            return rejected(FailureReason::InvalidPlateCombination);
        }
        context.inventory.clear();
        plate_ = std::move(candidate);
        state_ = StationState::Plating;
        return applied();
    }

    ActionResult confirm(InteractionContext& context)
    {
        if (plate_.empty()) {
            return {};
        }
        auto candidate = context.recipes.bestMatch(plate_);
        if (!candidate) return rejected(FailureReason::InvalidPlateCombination);
        if (!candidate->missingIngredients.empty()) {
            return {ActionStatus::Rejected, FailureReason::IncompleteRecipe,
                    std::move(candidate->recipeId), std::move(candidate->missingIngredients)};
        }
        // 成品需要可容纳的背包空间；不足时整盘保持原样。
        const Dish ready{candidate->recipeId};
        if (!context.inventory.canHold(ready)) return rejected(FailureReason::InventoryFull);
        dish_ = ready;
        plate_.clear();
        state_ = StationState::DishReady;
        return confirmed(ready.recipeId, context.orders);
    }

    ActionResult undo(PlayerInventory& inventory)
    {
        if (plate_.empty()) {
            return {};
        }
        auto result = receive(inventory, plate_.back(), true);
        if (result.status == ActionStatus::Rejected) return result;
        plate_.pop_back();
        if (plate_.empty()) {
            state_ = StationState::Idle;
        }
        return result;
    }

    std::vector<Ingredient> plate_;
    std::optional<Dish> dish_;
};

class PackagingCounter final : public Workstation {
public:
    using Workstation::Workstation;

    ActionResult interact(ActionType action, InteractionContext& context) override
    {
        if (action != ActionType::Interact) return {};
        if (state_ == StationState::Processing) return waiting(remaining_);
        if (state_ == StationState::Ready) {
            auto result = receive(context.inventory, *dish_, true);
            if (result.status == ActionStatus::Applied) {
                dish_.reset();
                state_ = StationState::Idle;
            }
            return result;
        }

        const auto& held = context.inventory.heldItem();
        if (held && isBurned(*held)) return rejected(FailureReason::BurnedItem);
        const auto* dish = held ? std::get_if<Dish>(&*held) : nullptr;
        if (!dish) return rejected(FailureReason::InvalidItemForPackaging);
        if (dish->packaging == PackagingState::Packed) return rejected(FailureReason::AlreadyPacked);

        dish_ = *dish;
        context.inventory.clear();
        state_ = StationState::Processing;
        remaining_ = packagingSeconds;
        auto result = applied();
        result.candidateRecipeId = dish_->recipeId;
        result.noActiveOrderForRecipe = !context.orders.hasActiveOrder(dish_->recipeId, FulfillmentType::Takeaway);
        return result;
    }

    void advance(float deltaSeconds, InteractionContext& context) override
    {
        if (state_ != StationState::Processing) return;
        remaining_ -= deltaSeconds;
        if (remaining_ > 0) return;
        dish_->packaging = PackagingState::Packed;
        state_ = StationState::Ready;
        context.events.emplace_back(PackagingFinished{id(), *dish_});
    }

    StationSnapshot snapshot() const override
    {
        auto result = Workstation::snapshot();
        if (state_ == StationState::Ready) result.readyDish = dish_;
        if (state_ == StationState::Processing) {
            result.processingDish = dish_;
            result.remainingProcessingSeconds = static_cast<float>(remaining_);
            result.progress = 1.0f - result.remainingProcessingSeconds / packagingSeconds;
        }
        return result;
    }

private:
    std::optional<Dish> dish_;
    double remaining_ = 0;
};

class ServingCounter final : public Interactable {
public:
    using Interactable::Interactable;

    ActionResult interact(ActionType action, InteractionContext& context) override
    {
        const auto& held = context.inventory.heldItem();
        if (action != ActionType::Interact || !held) {
            return {};
        }
        if (isBurned(*held)) return rejected(FailureReason::BurnedItem);
        const auto* dish = std::get_if<Dish>(&*held);
        if (dish == nullptr) {
            return rejected(FailureReason::InvalidItemForServing);
        }
        const bool takeaway = definition_.type == StationType::TakeawayServingCounter;
        const bool packed = dish->packaging == PackagingState::Packed;
        if (takeaway && !packed) return rejected(FailureReason::NeedsPackaging);
        if (!takeaway && packed) return rejected(FailureReason::NeedsTakeawayCounter);
        const auto fulfillment = takeaway ? FulfillmentType::Takeaway : FulfillmentType::DineIn;
        auto delivery = context.orders.deliver(dish->recipeId, fulfillment);
        if (!delivery) {
            return rejected(context.orders.recentlyExpired(dish->recipeId, fulfillment) ?
                FailureReason::ExpiredMatchingOrder : FailureReason::NoMatchingOrder);
        }

        context.inventory.clear();
        delivery->comboBonus = context.score.recordDelivery(delivery->scoreDelta,
            delivery->rushAdjustedScore - delivery->baseScore);
        delivery->scoreDelta += delivery->comboBonus;
        delivery->scoreTotalAfter = context.score.points();
        delivery->comboCount = context.score.combo();
        delivery->stationId = id();
        delivery->playerId = context.playerId;
        ++context.stats.completedOrders;
        context.events.emplace_back(std::move(*delivery));
        return applied();
    }
};

class TrashBin final : public Interactable {
public:
    using Interactable::Interactable;

    ActionResult interact(ActionType action, InteractionContext& context) override
    {
        if (action != ActionType::Interact || !context.inventory.heldItem()) {
            return {};
        }
        auto result = applied();
        result.item = context.inventory.heldItem();
        context.inventory.clear();
        return result;
    }
};

} // namespace

Interactable::Interactable(StationDefinition definition)
    : definition_(std::move(definition))
{
}

StationId Interactable::id() const
{
    return definition_.stationId;
}

void Interactable::advance(float, InteractionContext&)
{
}

StationSnapshot Interactable::snapshot() const
{
    StationSnapshot result{};
    result.station = definition_;
    return result;
}

std::unique_ptr<Interactable> makeStation(const StationDefinition& definition)
{
    switch (definition.type) {
    case StationType::IngredientShelf:
        if (!definition.ingredientType) {
            throw std::invalid_argument("An ingredient shelf requires ingredientType.");
        }
        return std::make_unique<IngredientShelf>(definition);
    case StationType::CuttingBoard:
        return std::make_unique<CuttingBoard>(definition);
    case StationType::Oven:
        return std::make_unique<Oven>(definition);
    case StationType::CookingStove:
        return std::make_unique<CookingStove>(definition);
    case StationType::PlatingCounter:
        return std::make_unique<PlatingCounter>(definition);
    case StationType::PackagingCounter:
        return std::make_unique<PackagingCounter>(definition);
    case StationType::ServingCounter:
    case StationType::TakeawayServingCounter:
        return std::make_unique<ServingCounter>(definition);
    case StationType::TrashBin:
        return std::make_unique<TrashBin>(definition);
    }
    throw std::invalid_argument("Unknown station type.");
}

} // namespace game::core
