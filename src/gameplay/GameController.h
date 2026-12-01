#pragma once

#include "core/GameEvent.h"
#include "core/GameSnapshot.h"

namespace game::gameplay {

class GameController {
public:
    virtual ~GameController() = default;

    virtual void startLevel(const core::LevelId& levelId, const core::LevelRules& rules,
                            const std::vector<core::StationDefinition>& objects) = 0;
    virtual std::vector<core::InteractResult> update(
        float deltaSeconds, const std::vector<core::Interaction>& actions) = 0;

    virtual void pause() = 0;
    virtual void resume() = 0;
    virtual void restartLevel() = 0;

    virtual core::GameSnapshot getSnapshot() const = 0;
    virtual std::vector<core::GameEvent> consumeEvents() = 0;
};

}
