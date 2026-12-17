#pragma once

#include "core/GameEvent.h"
#include "core/GameSnapshot.h"

#include <memory>

namespace game::gameplay {

// 整局玩法的边界；实现拥有工位、订单、背包与得分，不负责玩家坐标或 UI。
class GameController {
public:
    virtual ~GameController() = default;

    // 复制配置与工位定义，建立 1–2 人的新局。人数、工位 ID 或必要加工链非法时抛异常。
    virtual void startLevel(const core::LevelId& levelId, const core::LevelRules& rules,
                            const std::vector<core::StationDefinition>& objects, int playerCount = 1) = 0;
    // 每帧传非负游戏秒。非进行中或本帧结束时返回空，否则按命令顺序返回结果。
    // 教学可冻结关卡、订单和计分时钟，仍推进工位；暂停时全部停止。
    virtual std::vector<core::ActionResult> update(
        float deltaSeconds, const std::vector<core::InteractAction>& actions,
        bool freezeOrderClock = false) = 0;

    virtual void pause() = 0;
    virtual void resume() = 0;
    // 用当前局初始配置重建，重置物品、分数、工位状态和未消费事件。
    virtual void restartLevel() = 0;
    virtual void selectInventorySlot(int index, core::PlayerId playerId = 1) = 0;

    // 返回独立值副本，不会清空事件。
    virtual core::GameSnapshot getSnapshot() const = 0;
    // 取出并清空自上次消费以来产生的事件。
    virtual std::vector<core::GameEvent> consumeEvents() = 0;
};

std::unique_ptr<GameController> makeGameController();

}
