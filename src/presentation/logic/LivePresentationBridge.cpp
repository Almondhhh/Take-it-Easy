#include "presentation/logic/PresentationBridge.h"
#include "core/BaselineLevels.h"
#include "core/RecipeBook.h"
#include "gameplay/GameController.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>
#include <utility>

namespace restaurant::presentation {
namespace {
using namespace game::core;

StationType stationType(const std::string& type) {
    if (type == "IngredientShelf") return StationType::IngredientShelf;
    if (type == "CuttingBoard") return StationType::CuttingBoard;
    if (type == "Oven") return StationType::Oven;
    if (type == "PackagingCounter") return StationType::PackagingCounter;
    if (type == "TakeawayServingCounter") return StationType::TakeawayServingCounter;
    if (type == "CookingStove") return StationType::CookingStove;
    if (type == "PlatingCounter") return StationType::PlatingCounter;
    if (type == "ServingCounter") return StationType::ServingCounter;
    if (type == "TrashBin") return StationType::TrashBin;
    throw std::invalid_argument("Unknown TMX station type: " + type);
}
std::optional<IngredientType> ingredientType(const std::string& type) {
    if (type.empty()) return std::nullopt;
    if (type == "TOMATO") return IngredientType::Tomato;
    if (type == "LETTUCE") return IngredientType::Lettuce;
    if (type == "MUSHROOM") return IngredientType::Mushroom;
    if (type == "EGG") return IngredientType::Egg;
    if (type == "MILK") return IngredientType::Milk;
    if (type == "BREAD") return IngredientType::Bread;
    if (type == "CHEESE") return IngredientType::Cheese;
    throw std::invalid_argument("Unknown TMX ingredient: " + type);
}
std::string ingredientName(IngredientType type) {
    switch (type) {
    case IngredientType::Tomato: return "番茄";
    case IngredientType::Lettuce: return "生菜";
    case IngredientType::Mushroom: return "蘑菇";
    case IngredientType::Egg: return "鸡蛋";
    case IngredientType::Milk: return "牛奶";
    case IngredientType::Bread: return "面包";
    case IngredientType::Cheese: return "奶酪";
    }
    return "食材";
}
std::string ingredientName(const Ingredient& ingredient) {
    if (ingredient.type == IngredientType::Lettuce && ingredient.state == IngredientState::Raw)
        return ingredientName(ingredient.type);
    const char* state = "";
    switch (ingredient.state) {
    case IngredientState::Raw: state = "生"; break;
    case IngredientState::Chopped: state = "切好的"; break;
    case IngredientState::Cooked: state = "熟"; break;
    case IngredientState::Burned: state = "烧焦"; break;
    case IngredientState::Baked: state = "烤好的"; break;
    }
    if (ingredient.type == IngredientType::Milk || ingredient.type == IngredientType::Bread || ingredient.type == IngredientType::Cheese)
        return ingredientName(ingredient.type);
    return std::string(state) + ingredientName(ingredient.type);
}
std::string dishName(const RecipeId& id) {
    if (id == "D01") return "番茄生菜沙拉";
    if (id == "D02") return "蘑菇汤";
    if (id == "D03") return "煎蛋";
    if (id == "D04") return "蔬菜汉堡";
    if (id == "D05") return "平底锅蘑菇披萨";
    if (id == "D06") return "蘑菇芝士烘蛋";
    if (id == "D07") return "烤番茄小碟";
    if (id == "D08") return "烤番茄芝士吐司";
    return id;
}
std::string itemName(const Item& item) {
    if (const auto* ingredient = std::get_if<Ingredient>(&item)) return ingredientName(*ingredient);
    if (const auto* burned = std::get_if<BurnedDish>(&item)) return "烧焦的" + dishName(burned->recipeId);
    const auto& dish = std::get<Dish>(item);
    return (dish.packaging == PackagingState::Packed ? "已打包的" : "") + dishName(dish.recipeId);
}
std::string failureMessage(const PresentationFeedback& feedback, const ActionResult& result,
                           const StationViewData* station) {
    const auto name = result.item ? itemName(*result.item) : "食材";
    switch (feedback.failureReason) {
    case FailureReason::HandNotEmpty: return "手里已有物品";
    case FailureReason::InventoryFull: return "物品栏已满，请先腾出空间";
    case FailureReason::StationBusy: return "工位正忙";
    case FailureReason::ItemNotReady:
        return "正在加工，还需 " + std::to_string(static_cast<int>(std::ceil(result.remainingProcessingSeconds))) + " 秒";
    case FailureReason::InvalidIngredientForStation:
        if (station && station->type == StationType::Oven) return "烘烤台只接收切好的番茄";
        if (station && !station->itemId.empty() && feedback.action == PresentationAction::Interact)
            return "食材与工位内材料不匹配，按 R 撤回最近加入的食材";
        return "不能在此工位使用" + name + "，请查看菜谱";
    case FailureReason::NeedsChopping: return name + "需要先在切菜板切配";
    case FailureReason::AlreadyCooked: return "食材已经熟了";
    case FailureReason::AlreadyBaked: return "番茄已经烤好，请到装盘台";
    case FailureReason::NeedsBaking: return "番茄需要先到烘烤台烤好";
    case FailureReason::InvalidItemForPackaging: return "打包台只接收未打包的成品菜";
    case FailureReason::AlreadyPacked: return "已经打包，请送往外带出餐口";
    case FailureReason::NeedsPackaging: return "外带菜需要先到打包台";
    case FailureReason::NeedsTakeawayCounter: return "已打包，请送往外带出餐口";
    case FailureReason::InvalidPlateCombination: return "此组合不符合菜谱，按 R 撤回最近加入的食材";
    case FailureReason::PlateFull: return "餐盘已满，按 F 确认或 R 撤回";
    case FailureReason::IncompleteRecipe: {
        std::string message = dishName(feedback.candidateRecipeId) + "还缺";
        for (std::size_t i = 0; i < std::min<std::size_t>(3, feedback.missingIngredients.size()); ++i) {
            const auto& item = feedback.missingIngredients[i];
            message += (i == 0 ? "" : "、") + item.requiredName + "×" + std::to_string(item.quantity);
        }
        return message;
    }
    case FailureReason::DishReadyTakeFirst:
        return station && station->burned ? "先按 E 取走烧焦菜，再到垃圾桶丢弃" : "先按 E 取走成品";
    case FailureReason::InvalidItemForServing: return "这里只收成品菜，请先装盘或烹饪";
    case FailureReason::NoMatchingOrder:
        if (station && station->type == StationType::TakeawayServingCounter)
            return "当前暂无该菜的外带订单，可留作备餐";
        return "当前没有" + name + "的堂食订单，可以留作备餐";
    case FailureReason::ExpiredMatchingOrder:
        return std::string(station && station->type == StationType::TakeawayServingCounter ? "外带" : "堂食") +
            "订单刚刚超时，暂无可交付订单";
    case FailureReason::EggCannotBeChopped: return "鸡蛋无需切配，请直接入锅";
    case FailureReason::IngredientDoesNotNeedChopping: return name + "无需切配，请按菜谱使用";
    case FailureReason::AlreadyChopped: return "已经切配，请放入菜谱指定的工位";
    case FailureReason::BurnedItem: return "食物已烧焦，请前往垃圾桶丢弃";
    case FailureReason::InvalidPlayer: return "玩家不在本局";
    case FailureReason::StaleInteraction: return "物品已被队友取走";
    case FailureReason::None: return "当前不能操作";
    }
    return "当前不能操作";
}

PresentationEvent presentEvent(const GameEvent& event) {
    return std::visit([](const auto& source) {
        using Event = std::decay_t<decltype(source)>;
        PresentationEvent view;
        if constexpr (std::is_same_v<Event, ProcessingFinished>) {
            view.type = PresentationEventType::ProcessingFinished;
            view.stationId = source.stationId;
            view.itemId = itemId(source.ingredient);
            view.message = ingredientName(source.ingredient) + "可以取走了";
        } else if constexpr (std::is_same_v<Event, IngredientBurned>) {
            view.type = PresentationEventType::IngredientBurned;
            view.stationId = source.stationId;
            const Ingredient item{source.ingredientType, IngredientState::Burned};
            view.itemId = itemId(item);
            view.message = ingredientName(item) + "，请丢弃";
        } else if constexpr (std::is_same_v<Event, DishCookingFinished> || std::is_same_v<Event, DishBurned>) {
            view.stationId = source.stationId;
            view.recipeId = source.recipeId;
            if constexpr (std::is_same_v<Event, DishBurned>) {
                view.type = PresentationEventType::DishBurned;
                view.itemId = itemId(BurnedDish{source.recipeId});
                view.message = dishName(source.recipeId) + "已烧焦，请取走后丢弃";
            } else {
                view.type = PresentationEventType::DishCookingFinished;
                view.itemId = itemId(Dish{source.recipeId});
                view.message = dishName(source.recipeId) + "已做好，请及时取走";
            }
        } else if constexpr (std::is_same_v<Event, PackagingFinished>) {
            view.type = PresentationEventType::PackagingFinished;
            view.stationId = source.stationId;
            view.recipeId = source.dish.recipeId;
            view.itemId = itemId(source.dish);
            view.message = dishName(view.recipeId) + "已打包，可以取走了";
        } else if constexpr (std::is_same_v<Event, OrderExpired> || std::is_same_v<Event, OrderDelivered>) {
            view.orderId = source.orderId;
            view.recipeId = source.recipeId;
            view.isRush = source.isRush;
            view.initialSeconds = source.initialSeconds;
            view.fulfillment = source.fulfillment;
            const bool takeaway = source.fulfillment == FulfillmentType::Takeaway;
            if constexpr (std::is_same_v<Event, OrderExpired>) {
                view.type = PresentationEventType::OrderExpired;
                view.message = std::string(takeaway ? "外带超时：" : "订单超时：") + dishName(source.recipeId);
            } else {
                view.type = PresentationEventType::OrderDelivered;
                view.stationId = source.stationId;
                view.playerId = source.playerId;
                view.itemId = itemId(Dish{source.recipeId, takeaway ? PackagingState::Packed : PackagingState::Unpacked});
                view.packageBonus = source.packageBonus;
                view.baseScore = source.baseScore;
                view.rushAdjustedScore = source.rushAdjustedScore;
                view.comboBonus = source.comboBonus;
                view.comboCount = source.comboCount;
                view.scoreDelta = source.scoreDelta;
                view.scoreTotalAfter = source.scoreTotalAfter;
                view.message = std::string(takeaway ? "已交付外带餐 " : "已交付") + dishName(source.recipeId) +
                    " +" + std::to_string(source.scoreDelta) + " 分";
            }
        } else {
            static_assert(std::is_same_v<Event, LevelEnded>);
            view.type = PresentationEventType::LevelEnded;
        }
        return view;
    }, event);
}
ActionType actionType(PresentationAction action) {
    if (action == PresentationAction::ConfirmPlate) return ActionType::ConfirmPlate;
    if (action == PresentationAction::ConfirmStove) return ActionType::ConfirmStove;
    if (action == PresentationAction::UndoPlate || action == PresentationAction::UndoStove)
        return ActionType::WithdrawIngredient;
    return ActionType::Interact;
}
} // namespace

struct LivePresentationBridge::Impl {
    std::unique_ptr<game::gameplay::GameController> controller = game::gameplay::makeGameController();
    std::unordered_map<RecipeId,StationType> finishStations;
    std::vector<RecipeDefinition> recipes;
};
LivePresentationBridge::LivePresentationBridge() : impl_(std::make_unique<Impl>()) {}
LivePresentationBridge::~LivePresentationBridge() = default;
void LivePresentationBridge::startLevel(int level, const std::vector<StationSpec>& stations, int playerCount) {
    const auto id = baselineLevelId(level);
    const auto rules = baselineLevelRules(id);
    if (!rules) throw std::invalid_argument("Unknown level");
    startLevel(id,*rules,stations,playerCount);
}
void LivePresentationBridge::startLevel(const LevelId& id, const LevelRules& rules,
                                        const std::vector<StationSpec>& stations, int playerCount) {
    tutorial_ = false;
    impl_->recipes = rules.enabledRecipes;
    impl_->finishStations.clear();
    for (const auto& recipe : rules.enabledRecipes) {
        impl_->finishStations[recipe.recipeId] = recipe.finishStation;
    }
    std::vector<StationDefinition> definitions;
    definitions.reserve(stations.size());
    for (const auto& station : stations) definitions.push_back({station.id,stationType(station.type),ingredientType(station.ingredient)});
    impl_->controller->startLevel(id,rules,definitions,playerCount);
    events_.clear();
    eventSeq_ = 0;
    refresh();
}
void LivePresentationBridge::startTutorial(const std::vector<StationSpec>& stations) {
    // 教学沿用第一关地图、工位和原版菜谱，仅固定本局的两张真实订单。
    startLevel(1,stations);
    auto rules = *baselineLevelRules(openingDayId);
    rules.enabledRecipes.erase(std::remove_if(rules.enabledRecipes.begin(),rules.enabledRecipes.end(),
        [](const RecipeDefinition& recipe) { return recipe.recipeId != "D01" && recipe.recipeId != "D03"; }),
        rules.enabledRecipes.end());
    rules.recipeWeights = {1,1};
    rules.initialOrders = 2;
    rules.maxActiveOrders = 2;
    impl_->recipes = rules.enabledRecipes;
    std::vector<StationDefinition> definitions;
    for (const auto& station : stations)
        definitions.push_back({station.id,stationType(station.type),ingredientType(station.ingredient)});
    impl_->controller->startLevel(openingDayId,rules,definitions);
    tutorial_ = true;
    refresh();
}
void LivePresentationBridge::refresh() {
    const auto game = impl_->controller->getSnapshot();
    state_ = {};
    state_.remaining = game.remainingSeconds;
    state_.score = game.score;
    state_.stars = game.stars.value_or(0);
    state_.targetReached = game.targetReached.value_or(false);
    state_.combo = game.combo.value_or(0);
    state_.pointsToNextStar = game.pointsToNextStar;
    state_.maxCombo = game.maxCombo;
    state_.comboRemaining = game.comboRemaining;
    state_.comboWindow = game.comboWindow;
    state_.totalComboBonus = game.totalComboBonus;
    state_.totalRushBonus = game.totalRushBonus;
    state_.target = game.targetScore;
    state_.completed = game.stats.completedOrders;
    state_.expired = game.stats.expiredOrders;
    state_.burned = game.stats.burnedItems;
    state_.finished = game.phase == GamePhase::Result;
    for (const auto& player : game.players) {
        PlayerViewData view{player.id, {}, player.selectedSlot};
        for (std::size_t i = 0; i < player.inventory.size(); ++i) {
            const auto& source = player.inventory[i];
            if (source.item) view.inventory[i] = {itemId(*source.item), itemName(*source.item), source.quantity};
        }
        state_.players.push_back(std::move(view));
    }
    if (!state_.players.empty()) {
        state_.selectedSlot = state_.players[0].selectedSlot;
        state_.inventory = state_.players[0].inventory;
    }
    for (const auto& order : game.activeOrders) {
        OrderViewData view;
        view.orderId = order.orderId;
        view.recipeId = order.recipeId;
        view.finishStation = impl_->finishStations.at(order.recipeId);
        view.reward = order.reward;
        view.fulfillment = order.fulfillment;
        view.dish = dishName(order.recipeId);
        view.remaining = order.remainingSeconds;
        view.duration = order.initialSeconds;
        const bool takeaway = order.fulfillment == FulfillmentType::Takeaway;
        view.status = takeaway ? (order.isRush ? "外带急单" : "外带") : (order.isRush ? "急单" : "待完成");
        view.isRush = order.isRush;
        for (const auto& requirement : order.requirements) {
            OrderIngredientView ingredientView;
            ingredientView.itemId = ::game::core::itemId(Ingredient{requirement.required.ingredient.type,IngredientState::Raw});
            ingredientView.requiredName = ingredientName(requirement.required.ingredient);
            ingredientView.quantity = requirement.required.quantity;
            if (!view.ingredients.empty()) view.ingredients += " ";
            view.ingredients += ingredientName(requirement.required.ingredient) + "×" + std::to_string(requirement.required.quantity);
            for (const auto step : requirement.processingSteps) {
                const std::string name = step == StationType::CuttingBoard ? "切配" :
                    step == StationType::CookingStove ? "加热" : step == StationType::Oven ? "烘烤" : "";
                if (step == StationType::CuttingBoard) ingredientView.steps.push_back("cut");
                if (step == StationType::CookingStove) ingredientView.steps.push_back("heat");
                if (step == StationType::Oven) ingredientView.steps.push_back("bake");
                if (!name.empty() && view.steps.find(name) == std::string::npos) { if (!view.steps.empty()) view.steps += "→"; view.steps += name; }
            }
            view.requirements.push_back(std::move(ingredientView));
        }
        if (!view.steps.empty()) view.steps += "→";
        view.steps += view.finishStation == StationType::CookingStove ?
            (order.requirements.size()==1 ? "入锅→加热" : "汇合入锅→加热") : "装盘";
        view.steps += takeaway ? "→打包→外带出餐" : "→出餐";
        state_.orders.push_back(std::move(view));
    }
    const RecipeBook recipes(impl_->recipes);
    for (const auto& station : game.stations) {
        StationViewData view;
        view.stationId = station.station.stationId;
        view.type = station.station.type;
        view.state = station.state.value_or(StationState::Idle);
        view.secondsUntilBurned = station.secondsUntilBurned;
        view.remainingProcessingSeconds = station.remainingProcessingSeconds;
        if (station.processingItem) view.item = ingredientName(*station.processingItem);
        if (station.processingItem) view.itemId = ::game::core::itemId(*station.processingItem);
        const auto& dish = station.readyDish ? station.readyDish : station.processingDish;
        if (dish) {
            view.item = itemName(*dish);
            view.itemId = ::game::core::itemId(*dish);
        }
        for (const auto& ingredient : station.plateContents)
            view.ingredientIds.push_back(::game::core::itemId(ingredient));
        if (!station.plateContents.empty() && !station.readyDish) {
            view.item = view.type == StationType::CookingStove ? "锅中 " : "盘中 ";
            for (const auto& ingredient : station.plateContents) view.item += ingredientName(ingredient) + " ";
            view.itemId = ::game::core::itemId(station.plateContents.back());
        }
        if (station.burnedDish) {
            view.item = itemName(*station.burnedDish);
            view.itemId = ::game::core::itemId(*station.burnedDish);
        }
        view.processing = station.state && *station.state == StationState::Processing;
        view.ready = station.state && *station.state == StationState::Ready;
        if (station.progress) view.progress = std::clamp(*station.progress,0.0F,1.0F);
        if (station.secondsUntilBurned)
            view.burnProgress = std::clamp(1.0F - *station.secondsUntilBurned / station.burnWindowSeconds,0.0F,1.0F);
        view.burned = station.state && *station.state == StationState::Burned;
        if (view.state == StationState::Plating) {
            if (const auto match = recipes.bestMatch(station.plateContents, view.type)) {
                view.canConfirm = match->missingIngredients.empty();
                if (!view.canConfirm) {
                    view.missingLabel = dishName(match->recipeId) + "缺";
                    bool first = true;
                    for (const auto& need : match->missingIngredients) {
                        if (!first) view.missingLabel += "、";
                        view.missingLabel += ingredientName(need.ingredient) + "×" + std::to_string(need.quantity);
                        first = false;
                    }
                }
            }
        }
        state_.stations.push_back(std::move(view));
    }
}
void LivePresentationBridge::update(float dt) {
    updateFrame(dt,{});
}
PresentationFeedback LivePresentationBridge::submit(PresentationAction action, int stationId) {
    const auto results = updateFrame(0,{{action,stationId}});
    return results.empty() ? PresentationFeedback{} : results.front();
}
std::vector<PresentationFeedback> LivePresentationBridge::updateFrame(float dt,
        const std::vector<PresentationCommand>& commands) {
    std::vector<InteractAction> actions;
    actions.reserve(commands.size());
    for (const auto& command : commands)
        actions.push_back({command.stationId,actionType(command.action),command.playerId,command.takeOnly,command.selection});
    const auto results = impl_->controller->update(std::max(0.0F,dt),actions,tutorial_);
    collectEvents();
    refresh();
    std::vector<PresentationFeedback> feedback;
    feedback.reserve(results.size());
    for (std::size_t i=0; i<results.size(); ++i)
        feedback.push_back(presentFeedback(commands[i].action,results[i]));
    return feedback;
}
PresentationFeedback LivePresentationBridge::presentFeedback(PresentationAction action, const ActionResult& result) const {
    const auto stationId = result.stationId;
    PresentationFeedback feedback;
    feedback.action = action;
    feedback.stationId = stationId;
    feedback.playerId = result.playerId;
    feedback.status = result.status;
    feedback.applied = result.status == ActionStatus::Applied;
    feedback.failureReason = result.failureReason;
    feedback.candidateRecipeId = result.candidateRecipeId.value_or("");
    feedback.noActiveOrderForRecipe = result.noActiveOrderForRecipe;
    feedback.receivedSlot = result.receivedSlot;
    feedback.remainingProcessingSeconds = result.remainingProcessingSeconds;
    if (result.item) feedback.itemId = itemId(*result.item);
    for (const auto& missing : result.missingIngredients) {
        feedback.missingIngredients.push_back({itemId(missing.ingredient), ingredientName(missing.ingredient),
                                               missing.quantity, {}});
    }
    if (result.status == ActionStatus::Rejected) {
        const auto station = std::find_if(state_.stations.begin(), state_.stations.end(),
            [stationId](const StationViewData& view) { return view.stationId == stationId; });
        feedback.message = failureMessage(feedback, result, station == state_.stations.end() ? nullptr : &*station);
    } else if (feedback.applied && result.candidateRecipeId && action == PresentationAction::Interact) {
        feedback.message = result.noActiveOrderForRecipe ? "暂无对应外带单，已开始打包" :
            "已开始打包" + dishName(feedback.candidateRecipeId);
    } else if (result.noActiveOrderForRecipe) {
        feedback.message = "当前暂无" + dishName(feedback.candidateRecipeId) + "订单，可提前备菜";
    } else if (feedback.applied && result.candidateRecipeId) {
        feedback.message = action == PresentationAction::ConfirmStove ?
            "已开始加热" + dishName(feedback.candidateRecipeId) :
            dishName(feedback.candidateRecipeId) + "已装盘，按 E 取走";
    } else if (feedback.applied && result.item) {
        const auto name = itemName(*result.item);
        if (action == PresentationAction::UndoPlate || action == PresentationAction::UndoStove) {
            feedback.message = "已撤回" + name + "×1";
        } else if (feedback.receivedSlot) {
            feedback.message = feedback.itemId.rfind("BURNT_", 0) == 0 ? "已取走烧焦的菜，请丢进垃圾桶" :
                "已获得" + name + "×1，放入第 " + std::to_string(*feedback.receivedSlot + 1) + " 格";
        } else {
            feedback.message = "已丢弃" + name + "×1";
        }
    } else if (result.status == ActionStatus::NoEffect &&
               (action == PresentationAction::ConfirmPlate || action == PresentationAction::ConfirmStove)) {
        feedback.message = "请先放入食材";
    }
    feedback.show = !feedback.message.empty();
    return feedback;
}
void LivePresentationBridge::collectEvents() {
    for (const auto& event : impl_->controller->consumeEvents()) {
        auto view = presentEvent(event);
        view.eventSeq = ++eventSeq_;
        events_.push_back(std::move(view));
    }
}
std::vector<PresentationEvent> LivePresentationBridge::takeEvents() {
    return std::exchange(events_, {});
}
void LivePresentationBridge::pause() { impl_->controller->pause(); refresh(); }
void LivePresentationBridge::resume() { impl_->controller->resume(); refresh(); }
void LivePresentationBridge::selectSlot(int index) { impl_->controller->selectInventorySlot(index); refresh(); }
} // namespace restaurant::presentation
