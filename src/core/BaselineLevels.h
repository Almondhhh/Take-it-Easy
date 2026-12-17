#pragma once

#include "core/GameTypes.h"
#include <array>
#include <string_view>

namespace game::core {

inline constexpr char openingDayId[] = "opening-day";
inline constexpr char lunchRushId[] = "lunch-rush";
inline constexpr char bakeryId[] = "bakery";
inline constexpr char takeawayId[] = "takeaway-rush";

inline constexpr char movingKitchenId[] = "moving-kitchen";

enum class KitchenMusic { BakingTime, Cute, CoffeeJazz, Summer };
struct FormalLevel {
    const char* id;
    const char* map;
    const char* title;
    const char* difficulty;
    const char* description;
    KitchenMusic music;
};

inline constexpr std::array<FormalLevel,5> formalLevels{{
    {openingDayId,"maps/level_01_opening_day.tmx","01  开张日","★☆☆☆☆","基础烹饪 · 轻松入门",KitchenMusic::BakingTime},
    {lunchRushId,"maps/level_02_lunch_rush.tmx","02  午间高峰","★★☆☆☆","多单经营 · 限时挑战",KitchenMusic::Cute},
    {bakeryId,"maps/level_03_bakery.tmx","03  烘焙小馆","★★★☆☆","切配 · 烘烤 · 装盘",KitchenMusic::CoffeeJazz},
    {movingKitchenId,"maps/level_04_moving_kitchen.tmx","04  流动厨房","★★★★☆","随机工位 · 烘烤挑战",KitchenMusic::Summer},
    {takeawayId,"maps/level_05_takeaway.tmx","05  外带小站","★★★★☆","烘烤 · 打包 · 外带",KitchenMusic::Summer}
}};

inline constexpr const char* baselineLevelId(int level)
{
    return level >= 1 && level <= static_cast<int>(formalLevels.size()) ? formalLevels[level - 1].id : "";
}

inline constexpr KitchenMusic baselineLevelMusic(std::string_view id)
{
    for (const auto& level : formalLevels)
        if (id == level.id) return level.music;
    return KitchenMusic::BakingTime;
}

std::optional<LevelRules> baselineLevelRules(const LevelId& levelId);

} // namespace game::core
