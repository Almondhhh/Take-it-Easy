#pragma once
#include "cocos2d.h"
#include "gameplay/DynamicLayout.h"
#include "gameplay/EditableLevel.h"
#include "presentation/logic/KitchenFeedback.h"
#include "ui/UIScale9Sprite.h"
#include <memory>
#include <set>
#include <unordered_map>

namespace restaurant::presentation {
class FormalMapView;
struct FormalStation;

// 持有表现桥，子节点由场景树管理；负责移动、输入和 HUD，不决定玩法规则。
class RestaurantScene final : public cocos2d::Scene {
public:
    enum class Page { Menu, Mode, Select, Tutorial, Playing, Result };
    static cocos2d::Scene* open(Page page, int level = 1, const PresentationSnapshot& result = {}, bool cooperative = false,
                                std::shared_ptr<const game::editor::EditableLevel> custom = {});
    CREATE_FUNC(RestaurantScene);
    bool init() override;
    void onEnter() override;
    void onExit() override;
    void update(float dt) override;
    // 接收 GLFW 小键盘事件；返回是否已消费，避免再分派为普通键。
    bool handleKeypadDigit(int digit, bool pressed);
private:
    void buildMenu();
    void buildMode();
    void buildSelect();
    void buildGame();
    void buildResult();
    void showHelp();
    void showAudioSettings();
    void addButton(const std::string& caption, cocos2d::Vec2 where, const std::function<void()>& action,
                   float size = 25, cocos2d::Color3B color = {91,55,35});
    void addIconButton(const std::string& symbol, const std::string& description,
                       cocos2d::Vec2 where, const std::function<void()>& action);
    void setPaused(bool paused);
    void updateHud();
    void updateTarget(int index = 0);
    void movePlayer(float dt, int index = 0);
    void setFeedback(const std::string& text, int index = 0);
    void clearInput();
    void processCoopFrame(float dt);
    void updateDynamicLayout(float dt);
    void runMovingKitchenSmoke(const std::string& view);
    void runCustomSmoke(const std::string& view);
    void handleFeedback(const PresentationFeedback& feedback, game::core::StationType type, game::core::StationState state);
    void buildPlayer(int index);
    void updatePlayerHud(int index);
    void showFeedbackEvents();
    void updateNotice(float dt);
    void updateOrderCards();
    void leaveOrderCard(const PresentationEvent& event);
    void updateTargetPrompt(int index);
    void refreshTutorial();
    void tutorialAction(PresentationAction action, int stationId, bool applied);
    void runTutorialSmoke();
    void runB2Smoke(const std::string& view);
    void runCoopSmoke(const std::string& view);
    void runBakerySmoke(const std::string& view);
    void runTakeawaySmoke(const std::string& view);
    bool pressStationForSmoke(int player, int id, cocos2d::EventKeyboard::KeyCode key);
    bool inKitchen() const { return page_ == Page::Playing || page_ == Page::Tutorial; }
    void keyDown(cocos2d::EventKeyboard::KeyCode key);
    void keyUp(cocos2d::EventKeyboard::KeyCode key);
    static Page nextPage_;
    static int nextLevel_;
    static PresentationSnapshot nextResult_;
    static bool nextCooperative_;
    static std::shared_ptr<const game::editor::EditableLevel> nextCustom_;
    std::shared_ptr<const game::editor::EditableLevel> custom_;
    Page page_ = Page::Menu;
    int level_ = 1;
    bool cooperative_ = false;
    bool paused_ = false, debug_ = false;
    enum class TutorialStep { Move, PickTomato, SwitchSlot, SelectTomato, PutTomatoOnBoard,
        WaitTomato, TakeTomato, PlateTomato, PickLettuce, PutLettuceOnBoard,
        WaitLettuce, TakeLettuce, PlateLettuce, ConfirmCold, TakeCold, ServeCold,
        PickEgg, SelectEgg, PutEggOnStove, ConfirmHot, WaitHot, TakeHot,
        TakeBurned, TrashBurned, ServeHot, Done };
    TutorialStep tutorialStep_ = TutorialStep::Move;
    int tutorialStartSlot_ = 0;
    bool tutorialUsedNumber_ = false;
    cocos2d::Vec2 tutorialStartPosition_;
    cocos2d::Label* tutorialLabel_ = nullptr;
    cocos2d::Label* tutorialHintLabel_ = nullptr;
    cocos2d::DrawNode* tutorialHighlight_ = nullptr;
    struct PlayerRuntime {
        cocos2d::Vec2 position;
        std::set<cocos2d::EventKeyboard::KeyCode> keys;
        const FormalStation* target = nullptr;
        cocos2d::Node* actor = nullptr;
        cocos2d::Node* interactionTip = nullptr;
        cocos2d::Label* feedback = nullptr;
        cocos2d::Label* prompt = nullptr;
        cocos2d::Label* heldLabel = nullptr;
        cocos2d::Label* heldBadge = nullptr;
        cocos2d::Sprite* heldSprite = nullptr;
        cocos2d::Sprite* slots[9]{};
        cocos2d::Sprite* icons[9]{};
        cocos2d::Label* counts[9]{};
        cocos2d::Label* badges[9]{};
        cocos2d::DrawNode* frames[9]{};
        std::string shown[9], heldShown;
        bool tipVisible = false;
        float feedbackAge = 0, rejectionCooldown = 0;
        int lastRejectedStation = 0;
        game::core::FailureReason lastRejection = game::core::FailureReason::None;
    };
    std::array<PlayerRuntime,2> players_;
    std::array<bool,9> keypadHeld_{};
    std::vector<PresentationCommand> pendingCommands_;
    std::unique_ptr<PresentationBridge> bridge_;
    FormalMapView* map_ = nullptr;
    std::optional<game::gameplay::DynamicLayout> dynamicLayout_;
    cocos2d::DrawNode* landingMarker_ = nullptr;
    cocos2d::Node* pauseOverlay_ = nullptr;
    cocos2d::Node* audioOverlay_ = nullptr;
    cocos2d::Node* hoverTip_ = nullptr;
    cocos2d::ui::Scale9Sprite* hoverBackground_ = nullptr;
    cocos2d::Label* hoverLabel_ = nullptr;
    cocos2d::Label* timeLabel_ = nullptr;
    cocos2d::Label* scoreLabel_ = nullptr;
    cocos2d::Label* starProgressLabel_ = nullptr;
    cocos2d::Label* comboLabel_ = nullptr;
    cocos2d::DrawNode* comboBar_ = nullptr;
    int displayedCombo_ = 0;
    cocos2d::Label* scoreDeltaLabel_ = nullptr;
    float scoreDeltaAt_ = -1;
    int scoreDelta_ = 0;
    cocos2d::Node* noticeNode_ = nullptr;
    cocos2d::Label* noticeTitle_ = nullptr;
    cocos2d::Label* noticeDetail_ = nullptr;
    cocos2d::DrawNode* noticeMark_ = nullptr;
    KitchenFeedback notices_;
    bool lowTimeAnnounced_ = false;
    struct OrderCardVisual {
        cocos2d::Node* content = nullptr;
        cocos2d::Label* timer = nullptr;
        cocos2d::DrawNode* decoration = nullptr;
        OrderViewData order;
        int slot = 0;
        float age = 0;
    };
    std::unordered_map<int, OrderCardVisual> orderCards_;
    std::vector<int> activeOrderIds_;
    struct DepartingOrder {
        cocos2d::Node* node;
        int slot;
        float age = 0;
    };
    std::vector<DepartingOrder> departingOrders_;
    cocos2d::Node* orderHoverTip_ = nullptr;
    cocos2d::Label* orderHoverLabel_ = nullptr;
    cocos2d::Label* selectedDebugLabel_ = nullptr;
    struct StationVisual {
        int id = 0;
        cocos2d::Vec2 center;
        cocos2d::Label* status = nullptr;
        cocos2d::Label* badge = nullptr;
        cocos2d::Sprite* item = nullptr;
        cocos2d::Sprite* effect = nullptr;
        cocos2d::Sprite* flame = nullptr;
        cocos2d::DrawNode* bar = nullptr;
        std::string displayedId;
        std::optional<float> previousBurnTime;
    };
    std::vector<StationVisual> stationVisuals_;
    cocos2d::Label* resultScoreLabel_ = nullptr;
    float resultCountTime_ = 0.0F;
    int hoveredStationId_ = 0;
    float animationTime_ = 0;
    cocos2d::DrawNode* debugPlayer_ = nullptr;
};
} // namespace restaurant::presentation
