#pragma once

#include "shared/GameTypes.h"
#include "shared/StationDefinition.h"

#include <string>
#include <vector>

namespace restaurant::shared {

class KitchenLayout final {
public:
    static constexpr int columns = 12;
    static constexpr int rows = 8;
    static constexpr float tileSize = 64.0F;
    static constexpr GridPosition playerSpawn{5, 5};

    static std::vector<std::vector<std::string>> parseCsv(const std::string& csvText);
    static bool loadStations(const std::vector<std::vector<std::string>>& cells,
                             std::vector<StationDefinition>& stations,
                             std::string& errorMessage);
};

} // namespace restaurant::shared
