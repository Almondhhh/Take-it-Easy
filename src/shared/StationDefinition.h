#pragma once

#include "shared/GameTypes.h"

#include <string>

namespace restaurant::shared {

struct StationDefinition {
    int id = 0;
    std::string displayName;
    StationType type = StationType::IngredientSource;
    GridPosition gridPosition;
};

} // namespace restaurant::shared
