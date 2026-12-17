#pragma once

#include "core/GameTypes.h"
#include "shared/KitchenGeometry.h"

#include <string_view>

namespace game::editor {

inline constexpr int cell = 32;
inline constexpr int columns = layout::kitchenWidth / cell;
inline constexpr int rows = layout::kitchenHeight / cell;

enum class ObjectKind {
    Floor, Wall, P1, P2, Tomato, Lettuce, Mushroom, Egg, Milk, Bread, Cheese,
    Board, Stove, Plate, Serve, Trash, Oven, Pack, Takeaway, Count
};
enum class Preset { EggPractice, Classic, Baking, Takeaway, Count };
enum class MusicChoice { JazzCocktail, BakingTime, Cute, CoffeeJazz, Summer, Silent, Count };
inline constexpr MusicChoice defaultMusic = MusicChoice::BakingTime;
struct MusicOption { std::string_view id, title; };
inline constexpr std::array<MusicOption,static_cast<int>(MusicChoice::Count)> musicOptions{{
    {"jazz-cocktail","Jazz Cocktail Bar Music"},
    {"baking-time","Baking Time"},
    {"cute-funny-kids","Cute - Funny Kids Music"},
    {"coffee-jazz","Coffee Jazz - Coffee Shop Music"},
    {"summer","Still smells like summer"},
    {"none","无背景音乐"}
}};

struct ObjectStyle {
    const char* id;
    const char* name;
    const char* art;
    int cells;
    const char* station = nullptr;
    const char* ingredient = "";
    const char* ingredientArt = nullptr;
    std::optional<core::StationType> type;
    std::optional<core::IngredientType> ingredientType;
};

const ObjectStyle& style(ObjectKind kind);
const char* presetName(Preset preset);

struct Object {
    ObjectKind kind;
    int x;
    int y;
    bool operator==(const Object& other) const { return kind == other.kind && x == other.x && y == other.y; }
};

// 编辑、存档与试玩共用的值模型；草稿可不完整，出生点一格、工位 2×2 格。
struct EditableLevel {
    std::string name = "我的厨房";
    int duration = 150;
    int target = 500;
    int playerCount = 1;
    int orders = 3;
    Preset preset = Preset::Classic;
    MusicChoice music = defaultMusic;
    std::vector<Object> objects;
};

layout::Footprint bounds(const Object& object);
bool solid(ObjectKind kind);
layout::Point spawnCenter(const Object& object);
bool place(EditableLevel& level, Object object, std::string& error);
bool erase(EditableLevel& level, int x, int y);
core::LevelRules levelRules(const EditableLevel& level);
std::vector<std::string> validateParameters(const EditableLevel& level);
// 试玩前验证菜谱、工位和出生点到交互侧的可达性，不要求进入障碍格。
std::vector<std::string> validate(const EditableLevel& level);
EditableLevel sampleKitchen();

} // namespace game::editor
