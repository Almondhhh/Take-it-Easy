#include "shared/KitchenLayout.h"

#include <algorithm>
#include <charconv>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace restaurant::shared {

namespace {

struct StationCatalogEntry {
    int id;
    const char* displayName;
    StationType type;
};

const std::vector<StationCatalogEntry>& stationCatalog()
{
    // 工位显示信息集中在此处；坐标只由 kitchen_01.csv 决定。
    static const std::vector<StationCatalogEntry> entries{
        {101, "番茄架", StationType::IngredientSource},
        {102, "生菜架", StationType::IngredientSource},
        {103, "蘑菇架", StationType::IngredientSource},
        {201, "切菜板", StationType::CuttingStation},
        {202, "炉灶", StationType::CookingStation},
        {203, "装盘台", StationType::PlatingStation},
        {301, "出餐口", StationType::ServingStation},
        {401, "垃圾桶", StationType::TrashBin},
    };
    return entries;
}

} // namespace

std::vector<std::vector<std::string>> KitchenLayout::parseCsv(const std::string& csvText)
{
    std::vector<std::vector<std::string>> result;
    std::istringstream input(csvText);
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty() || line.front() == '#') {
            continue;
        }
        std::vector<std::string> row;
        std::istringstream rowInput(line);
        std::string token;
        while (std::getline(rowInput, token, ',')) {
            row.push_back(token);
        }
        result.push_back(std::move(row));
    }
    return result;
}

bool KitchenLayout::loadStations(const std::vector<std::vector<std::string>>& cells,
                                 std::vector<StationDefinition>& stations,
                                 std::string& errorMessage)
{
    stations.clear();
    if (cells.size() != rows || std::any_of(cells.begin(), cells.end(), [](const auto& row) {
            return row.size() != columns;
        })) {
        errorMessage = "kitchen_01.csv must contain exactly 12 columns and 8 rows";
        return false;
    }

    for (int x = 0; x < columns; ++x) {
        if (cells.front().at(x) != "W" || cells.back().at(x) != "W") {
            errorMessage = "top and bottom map edges must be walls";
            return false;
        }
    }
    for (int y = 0; y < rows; ++y) {
        if (cells.at(y).front() != "W" || cells.at(y).back() != "W") {
            errorMessage = "left and right map edges must be walls";
            return false;
        }
    }

    std::unordered_map<int, const StationCatalogEntry*> catalogById;
    for (const auto& entry : stationCatalog()) {
        if (!catalogById.emplace(entry.id, &entry).second) {
            errorMessage = "duplicate station ID in catalog: " + std::to_string(entry.id);
            return false;
        }
    }

    std::unordered_set<int> placedIds;
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < columns; ++x) {
            const auto& token = cells.at(y).at(x);
            if (token == "." || token == "W") {
                continue;
            }
            int id = 0;
            const auto result = std::from_chars(token.data(), token.data() + token.size(), id);
            if (result.ec != std::errc{} || result.ptr != token.data() + token.size()) {
                errorMessage = "invalid map token: " + token;
                return false;
            }
            const auto catalog = catalogById.find(id);
            if (catalog == catalogById.end()) {
                errorMessage = "unknown station ID in map: " + std::to_string(id);
                return false;
            }
            if (!placedIds.insert(id).second) {
                errorMessage = "station ID appears more than once: " + std::to_string(id);
                return false;
            }
            const auto& entry = *catalog->second;
            stations.push_back({entry.id, entry.displayName, entry.type, {x, y}});
        }
    }
    if (stations.size() != stationCatalog().size()) {
        errorMessage = "map must place every station in the catalog exactly once";
        return false;
    }
    if (cells.at(playerSpawn.y).at(playerSpawn.x) != ".") {
        errorMessage = "player spawn must be walkable floor";
        return false;
    }
    return true;
}

} // namespace restaurant::shared
