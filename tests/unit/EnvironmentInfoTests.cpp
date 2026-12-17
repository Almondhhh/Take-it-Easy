#include "core/EnvironmentInfo.h"
#include "shared/KitchenLayout.h"

#include <iostream>
#include <string>
#include <unordered_set>

int main()
{
    using game::core::EnvironmentInfo;

    if (EnvironmentInfo::projectName() != "Take it Easy") {
        std::cerr << "Project name must be Take it Easy.\n";
        return 1;
    }
    if (EnvironmentInfo::cppStandard() != "C++17") {
        std::cerr << "Unexpected C++ standard marker.\n";
        return 2;
    }

    using restaurant::shared::KitchenLayout;
    const std::string validMap =
        "W,W,W,W,W,W,W,W,W,W,W,W\n"
        "W,101,.,102,.,103,.,.,201,.,.,W\n"
        "W,.,.,.,.,.,.,.,.,.,202,W\n"
        "W,.,.,.,.,.,.,.,.,.,.,W\n"
        "W,.,.,.,.,.,.,.,.,.,.,W\n"
        "W,401,.,.,.,.,.,.,203,.,301,W\n"
        "W,.,.,.,.,.,.,.,.,.,.,W\n"
        "W,W,W,W,W,W,W,W,W,W,W,W\n";
    auto cells = KitchenLayout::parseCsv(validMap);
    std::string error;
    std::vector<restaurant::shared::StationDefinition> stations;
    if (!KitchenLayout::loadStations(cells, stations, error)) {
        std::cerr << "Expected valid kitchen layout: " << error << '\n';
        return 3;
    }
    if (stations.size() != 8) {
        std::cerr << "Expected eight prototype stations.\n";
        return 4;
    }
    std::unordered_set<int> ids;
    for (const auto& station : stations) {
        if (!ids.insert(station.id).second) {
            std::cerr << "Duplicate station ID in definitions.\n";
            return 5;
        }
    }
    cells.at(5).at(8) = ".";
    if (KitchenLayout::loadStations(cells, stations, error)) {
        std::cerr << "A missing station token should fail validation.\n";
        return 6;
    }

    std::cout << "Core environment and kitchen layout tests passed.\n";
    return 0;
}
