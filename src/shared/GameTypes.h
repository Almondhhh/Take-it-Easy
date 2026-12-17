#pragma once

#include <string_view>

namespace restaurant::shared {

struct GridPosition {
    int x = 0;
    int y = 0;

    friend bool operator==(const GridPosition& left, const GridPosition& right)
    {
        return left.x == right.x && left.y == right.y;
    }
};

enum class StationType {
    IngredientSource,
    CuttingStation,
    CookingStation,
    PlatingStation,
    ServingStation,
    TrashBin,
};

inline std::string_view stationTypeName(StationType type)
{
    switch (type) {
    case StationType::IngredientSource:
        return "IngredientSource";
    case StationType::CuttingStation:
        return "CuttingStation";
    case StationType::CookingStation:
        return "CookingStation";
    case StationType::PlatingStation:
        return "PlatingStation";
    case StationType::ServingStation:
        return "ServingStation";
    case StationType::TrashBin:
        return "TrashBin";
    }
    return "Unknown";
}

} // namespace restaurant::shared
