#include "core/BaselineLevels.h"
#include "../../resources/data/RestaurantRules.h"

namespace game::core {

std::optional<LevelRules> baselineLevelRules(const LevelId& levelId)
{
    if (levelId == openingDayId) {
        return data::openingDay;
    }
    if (levelId == lunchRushId) {
        return data::lunchRush;
    }
    if (levelId == bakeryId) {
        return data::bakery;
    }
    if (levelId == movingKitchenId) {
        return data::movingKitchen;
    }
    if (levelId == takeawayId) {
        return data::takeaway;
    }
    return std::nullopt;
}

} // namespace game::core
