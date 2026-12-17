#include "gameplay/GameController.h"

#include <iostream>
#include <type_traits>

using namespace game::core;
using game::gameplay::GameController;

static_assert(std::is_abstract_v<GameController>);

// 模拟场景调用以检查接口；真实控制器的运行测试见 RestaurantGameplayTests。
void compileSceneExample(GameController& controller)
{
    const IngredientAmount tomatoSlice{{IngredientType::Tomato, IngredientState::Chopped}, 1};
    const RecipeDefinition recipe{"D01", {{tomatoSlice, {StationType::CuttingBoard}}}, 80};
    const LevelRules rules{150.0f, 500, 1, 2, 65.0f, 14.0f, {recipe}};
    const std::vector<StationDefinition> objects{
        {101, StationType::IngredientShelf, IngredientType::Tomato},
        {201, StationType::CuttingBoard, std::nullopt},
        {301, StationType::PlatingCounter, std::nullopt},
        {401, StationType::ServingCounter, std::nullopt}
    };
    controller.startLevel("test-kitchen", rules, objects);
    const std::vector<ActionResult> results = controller.update(0.016f, {{101, ActionType::Interact}});
    const GameSnapshot snapshot = controller.getSnapshot();
    const std::vector<GameEvent> events = controller.consumeEvents();
    controller.pause();
    controller.resume();
    controller.restartLevel();
    (void)results;
    (void)snapshot;
    (void)events;
}

int main()
{
    GameSnapshot snapshot;
    if (snapshot.heldItem.has_value() || snapshot.targetReached.has_value()) {
        return 1;
    }

    const Ingredient tomato{IngredientType::Tomato, IngredientState::Raw};
    snapshot.heldItem = tomato;
    auto independentCopy = snapshot;
    independentCopy.heldItem.reset();
    if (std::get<Ingredient>(*snapshot.heldItem).type != IngredientType::Tomato) {
        return 2;
    }

    const ActionResult noAction;
    const ActionResult rejected{ActionStatus::Rejected, FailureReason::HandNotEmpty, {}, {}};
    if (noAction.status == rejected.status || noAction.failureReason != FailureReason::None) {
        return 3;
    }

    const GameEvent served = OrderDelivered{1, "D01", 80};
    if (std::get<OrderDelivered>(served).scoreDelta != 80) {
        return 4;
    }
    std::cout << "Game interface checks passed.\n";
    return 0;
}
