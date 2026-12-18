#pragma once

#include "core/GameTypes.h"

#include <string>
#include <vector>
#include <memory>
#include <array>
#include <string_view>

namespace restaurant::presentation {

// 将已有规则数据投影为 HUD 所需的图标、名称和加工步骤。
struct OrderIngredientView {
    std::string itemId;
    std::string requiredName;
    int quantity = 1;
    std::vector<std::string> steps; // cut / heat，按该食材真实加工顺序排列。
};
struct OrderViewData {
    int orderId = 0;
    int reward = 0;
    std::string recipeId;
    std::string dish, ingredients, steps, status;
    float remaining = 0, duration = 1;
    game::core::StationType finishStation = game::core::StationType::PlatingCounter;
    bool isRush = false;
    std::vector<OrderIngredientView> requirements;
    game::core::FulfillmentType fulfillment = game::core::FulfillmentType::DineIn;
};
struct StationViewData {
    int stationId = 0;
    std::string item;
    std::string itemId;
    float progress = 0; // 加工进度 0..1
    float burnProgress = 0; // 烧焦风险 0..1
    bool processing = false;
    bool ready = false;
    bool burned = false;
    game::core::StationType type{};
    game::core::StationState state = game::core::StationState::Idle;
    std::optional<float> secondsUntilBurned;
    float remainingProcessingSeconds = 0;
    // 保留工位内每件材料的状态，供教学在撤回或重新放入时判断缺少哪一种。
    std::vector<std::string> ingredientIds;
    bool canConfirm = false;
    std::string missingLabel;
};
struct InventorySlotView {
    std::string itemId;
    std::string name;
    int quantity = 0;
};
struct PlayerViewData {
    game::core::PlayerId id;
    std::array<InventorySlotView,9> inventory{};
    int selectedSlot = 0;
};
struct PresentationSnapshot {
    float remaining = 180;
    int score = 0, target = 100, completed = 0, expired = 0, burned = 0;
    std::array<InventorySlotView,9> inventory{};
    int selectedSlot = 0;
    std::vector<OrderViewData> orders;
    std::vector<StationViewData> stations;
    bool finished = false;
    int stars = 0, pointsToNextStar = 0;
    bool targetReached = false;
    int combo = 0, maxCombo = 0;
    float comboRemaining = 0, comboWindow = 0;
    int totalComboBonus = 0, totalRushBonus = 0;
    std::vector<PlayerViewData> players;
};
struct StationSpec {
    int id;
    std::string type;
    std::string ingredient;
};
enum class PresentationAction { Interact, ConfirmPlate, ConfirmStove, UndoPlate, UndoStove };
struct PresentationCommand {
    PresentationAction action = PresentationAction::Interact;
    int stationId = 0;
    game::core::PlayerId playerId = 1;
    bool takeOnly = false;
    std::optional<game::core::InventorySelection> selection{};
    unsigned layoutRevision = 0;
};
struct PresentationFeedback {
    std::string message;
    bool show = false;
    bool applied = false;
    game::core::ActionStatus status = game::core::ActionStatus::NoEffect;
    game::core::FailureReason failureReason = game::core::FailureReason::None;
    PresentationAction action = PresentationAction::Interact;
    int stationId = 0;
    std::string itemId;
    std::string candidateRecipeId;
    std::vector<OrderIngredientView> missingIngredients;
    bool noActiveOrderForRecipe = false;
    std::optional<int> receivedSlot;
    float remainingProcessingSeconds = 0;
    game::core::PlayerId playerId = 1;
};

enum class PresentationEventType {
    ProcessingFinished, IngredientBurned, DishCookingFinished, DishBurned, PackagingFinished,
    OrderExpired, OrderDelivered, LevelEnded
};
struct PresentationEvent {
    PresentationEventType type{};
    std::size_t eventSeq = 0;
    int stationId = 0;
    int orderId = 0;
    std::string recipeId;
    std::string itemId;
    bool isRush = false;
    float initialSeconds = 0;
    int baseScore = 0;
    int rushAdjustedScore = 0;
    int comboBonus = 0;
    int comboCount = 0;
    int scoreDelta = 0;
    int scoreTotalAfter = 0;
    std::string message;
    game::core::PlayerId playerId = 1;
    game::core::FulfillmentType fulfillment = game::core::FulfillmentType::DineIn;
    int packageBonus = 0;
};

// 把场景命令转为规则动作，把玩法状态及结果转为 HUD 数据和反馈。
class PresentationBridge {
public:
    virtual ~PresentationBridge() = default;
    virtual void startLevel(int level, const std::vector<StationSpec>& stations, int playerCount = 1) = 0;
    virtual void startTutorial(const std::vector<StationSpec>& stations) = 0;
    virtual void update(float dt) = 0;
    // 借用当前缓存，后续操作可刷新；跨帧保存时复制所需值。
    virtual const PresentationSnapshot& snapshot() const = 0;
    virtual PresentationFeedback submit(PresentationAction action, int stationId) = 0;
    virtual std::vector<PresentationFeedback> updateFrame(float dt, const std::vector<PresentationCommand>& commands) = 0;
    virtual std::vector<PresentationEvent> takeEvents() = 0;
    virtual void selectSlot(int index) = 0;
    virtual void pause() = 0;
    virtual void resume() = 0;
};

class LivePresentationBridge final : public PresentationBridge {
public:
    LivePresentationBridge();
    ~LivePresentationBridge() override;
    void startLevel(int level, const std::vector<StationSpec>& stations, int playerCount = 1) override;
    void startTutorial(const std::vector<StationSpec>& stations) override;
    void startLevel(const game::core::LevelId& id, const game::core::LevelRules& rules,
                    const std::vector<StationSpec>& stations, int playerCount);
    void update(float dt) override;
    const PresentationSnapshot& snapshot() const override { return state_; }
    PresentationFeedback submit(PresentationAction action, int stationId) override;
    std::vector<PresentationFeedback> updateFrame(float dt, const std::vector<PresentationCommand>& commands) override;
    std::vector<PresentationEvent> takeEvents() override;
    void selectSlot(int index) override;
    void pause() override;
    void resume() override;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    PresentationSnapshot state_;
    std::vector<PresentationEvent> events_;
    std::size_t eventSeq_ = 0;
    bool tutorial_ = false;
    void refresh();
    void collectEvents();
    PresentationFeedback presentFeedback(PresentationAction action, const game::core::ActionResult& result) const;
};
} // namespace restaurant::presentation
