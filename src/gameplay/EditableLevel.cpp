#include "gameplay/EditableLevel.h"
#include "core/BaselineLevels.h"

#include <algorithm>
#include <set>

namespace game::editor {
namespace {
using core::IngredientType;
using core::StationType;

const ObjectStyle catalog[] = {
    {"floor","浅色地板","assets/selected/style_test/floor_cream.png",1},
    {"wall","墙体","assets/selected/style_test/wall.png",1},
    {"p1","P1 出生点","",1},
    {"p2","P2 出生点","",1},
    {"tomato","番茄架","assets/selected/style_test/prep_counter.png",2,"IngredientShelf","TOMATO",
        "assets/slopbot-cooking/ingredients_4x/tomato.png",StationType::IngredientShelf,IngredientType::Tomato},
    {"lettuce","生菜架","assets/selected/style_test/prep_counter.png",2,"IngredientShelf","LETTUCE",
        "assets/slopbot-cooking/ingredients_4x/lettuce.png",StationType::IngredientShelf,IngredientType::Lettuce},
    {"mushroom","蘑菇架","assets/selected/style_test/prep_counter.png",2,"IngredientShelf","MUSHROOM",
        "assets/slopbot-cooking/ingredients_4x/mushroom.png",StationType::IngredientShelf,IngredientType::Mushroom},
    {"egg","鸡蛋架","assets/selected/style_test/prep_counter.png",2,"IngredientShelf","EGG",
        "assets/slopbot-cooking/ingredients_4x/egg.png",StationType::IngredientShelf,IngredientType::Egg},
    {"milk","牛奶架","assets/selected/style_test/prep_counter.png",2,"IngredientShelf","MILK",
        "assets/slopbot-cooking/ingredients_4x/milk.png",StationType::IngredientShelf,IngredientType::Milk},
    {"bread","面包架","assets/selected/style_test/prep_counter.png",2,"IngredientShelf","BREAD",
        "assets/slopbot-cooking/ingredients_4x/bread.png",StationType::IngredientShelf,IngredientType::Bread},
    {"cheese","奶酪架","assets/selected/style_test/prep_counter.png",2,"IngredientShelf","CHEESE",
        "assets/slopbot-cooking/ingredients_4x/cheese.png",StationType::IngredientShelf,IngredientType::Cheese},
    {"board","切菜板","assets/selected/style_test/cutting_board.png",2,"CuttingBoard","",nullptr,StationType::CuttingBoard},
    {"stove","炉灶","assets/selected/style_test/stove.png",2,"CookingStove","",nullptr,StationType::CookingStove},
    {"plate","装盘台","assets/selected/style_test/plating.png",2,"PlatingCounter","",nullptr,StationType::PlatingCounter},
    {"serve","堂食口","assets/selected/style_test/serving.png",2,"ServingCounter","",nullptr,StationType::ServingCounter},
    {"trash","垃圾桶","assets/selected/style_test/trash.png",2,"TrashBin","",nullptr,StationType::TrashBin},
    {"oven","烘烤台","assets/selected/expansion/oven.png",2,"Oven","",nullptr,StationType::Oven},
    {"pack","打包台","assets/selected/expansion/packaging_counter.png",2,"PackagingCounter","",nullptr,StationType::PackagingCounter},
    {"takeaway","外带口","assets/selected/expansion/takeaway_counter.png",2,"TakeawayServingCounter","",nullptr,StationType::TakeawayServingCounter}
};
static_assert(std::size(catalog) == static_cast<int>(ObjectKind::Count));

bool isSpawn(ObjectKind kind) { return kind == ObjectKind::P1 || kind == ObjectKind::P2; }
bool inRange(ObjectKind kind) { return kind >= ObjectKind::Floor && kind < ObjectKind::Count; }
bool inRange(Preset preset) { return preset >= Preset::EggPractice && preset < Preset::Count; }

bool overlap(const Object& a, const Object& b) {
    return (a.kind == ObjectKind::Floor) == (b.kind == ObjectKind::Floor) && bounds(a).overlaps(bounds(b));
}
}

const ObjectStyle& style(ObjectKind kind) { return catalog[static_cast<int>(kind)]; }

const char* presetName(Preset preset) {
    constexpr const char* names[]{"煎蛋练习","六道基础菜","八道含烘焙","六道含外带"};
    return names[static_cast<int>(preset)];
}

layout::Footprint bounds(const Object& object) {
    const float side = float(style(object.kind).cells * cell);
    return {float(object.x)*cell,float(object.y)*cell,side,side};
}

bool solid(ObjectKind kind) { return kind == ObjectKind::Wall || style(kind).station; }

layout::Point spawnCenter(const Object& object) {
    const auto rect = bounds(object);
    return {rect.x + rect.w/2,rect.y + rect.h/2};
}

bool place(EditableLevel& level, Object object, std::string& error) {
    if (!inRange(object.kind) || !bounds(object).inKitchen()) { error = "对象超出网格"; return false; }
    auto previous = level.objects.end();
    for (auto it=level.objects.begin(); it!=level.objects.end(); ++it) {
        if (isSpawn(object.kind) && it->kind == object.kind) previous = it;
        else if (overlap(object,*it)) { error = "此处与已有对象重叠"; return false; }
    }
    if (previous == level.objects.end()) level.objects.push_back(object);
    else *previous = object;
    return true;
}

bool erase(EditableLevel& level, int x, int y) {
    const layout::Footprint selection{float(x)*cell,float(y)*cell,cell,cell};
    auto found = level.objects.end();
    for (auto it=level.objects.begin(); it!=level.objects.end(); ++it) {
        if (!bounds(*it).overlaps(selection)) continue;
        found = it;
        if (it->kind != ObjectKind::Floor) break;
    }
    if (found == level.objects.end()) return false;
    level.objects.erase(found);
    return true;
}

core::LevelRules levelRules(const EditableLevel& level) {
    const auto* base = level.preset == Preset::Baking ? core::bakeryId :
        level.preset == Preset::Takeaway ? core::takeawayId : core::lunchRushId;
    auto rules = *core::baselineLevelRules(base);
    if (level.preset == Preset::Takeaway) {
        const auto previousMenu = *core::baselineLevelRules(core::lunchRushId);
        rules.enabledRecipes = previousMenu.enabledRecipes;
        rules.recipeWeights = previousMenu.recipeWeights;
    }
    if (level.preset == Preset::EggPractice) {
        const auto egg = rules.enabledRecipes[2];
        rules.enabledRecipes = {egg};
        rules.recipeWeights = {1};
        rules.rushProbability = 0;
    }
    rules.durationSeconds = static_cast<float>(level.duration);
    rules.targetScore = level.target;
    rules.initialOrders = rules.maxActiveOrders = level.orders;
    return rules;
}

std::vector<std::string> validateParameters(const EditableLevel& level) {
    std::vector<std::string> issues;
    if (level.name.empty() || level.name.size() > 96 ||
        level.name.find_first_not_of(" \t\r\n") == std::string::npos ||
        std::any_of(level.name.begin(),level.name.end(),[](unsigned char ch) { return ch < 32; }))
        issues.push_back("请输入有效关卡名称（最多 96 字节）");
    if (level.duration < 1 || level.duration > 600) issues.push_back("时长必须为 1–600 秒");
    if (level.target < 1 || level.target > 99999) issues.push_back("目标必须为 1–99999 分");
    if (level.playerCount != 1 && level.playerCount != 2) issues.push_back("请选择单人或双人");
    const int maxOrders = level.preset == Preset::EggPractice ? 1 : 3;
    if (level.orders < 1 || level.orders > maxOrders)
        issues.push_back("同时订单须为 1–" + std::to_string(maxOrders) + " 单");
    if (!inRange(level.preset)) issues.push_back("菜谱预设无效或为空");
    if (level.music < MusicChoice::JazzCocktail || level.music >= MusicChoice::Count)
        issues.push_back("背景音乐选项无效");
    return issues;
}

std::vector<std::string> validate(const EditableLevel& level) {
    auto issues = validateParameters(level);
    const Object* spawns[2]{};
    std::vector<const Object*> stations;
    std::vector<layout::Footprint> obstacles;
    std::set<StationType> types;
    std::set<IngredientType> ingredients;
    for (auto it=level.objects.begin(); it!=level.objects.end(); ++it) {
        const auto& object = *it;
        if (!inRange(object.kind)) { issues.push_back("存在未知对象"); continue; }
        const auto& meta = style(object.kind);
        const auto rect = bounds(object);
        if (!rect.inKitchen()) { issues.push_back(std::string(meta.name) + "越界"); continue; }
        if (std::any_of(level.objects.begin(),it,[&](const Object& other) {
            return inRange(other.kind) && overlap(other,object);
        })) issues.push_back(std::string(meta.name) + "与其他对象重叠");
        if (solid(object.kind)) obstacles.push_back(rect);
        if (meta.type) {
            types.insert(*meta.type);
            stations.push_back(&object);
        }
        if (meta.ingredientType) ingredients.insert(*meta.ingredientType);
        if (isSpawn(object.kind)) {
            const int role = object.kind == ObjectKind::P1 ? 0 : 1;
            if (spawns[role]) issues.push_back(std::string(meta.name) + "重复");
            spawns[role] = &object;
        }
    }
    std::set<StationType> required{StationType::ServingCounter,StationType::TrashBin};
    std::set<IngredientType> needed;
    if (inRange(level.preset)) {
        const auto rules = levelRules(level);
        for (const auto& recipe : rules.enabledRecipes) {
            required.insert(recipe.finishStation);
            for (const auto& requirement : recipe.requirements) {
                needed.insert(requirement.required.ingredient.type);
                required.insert(requirement.processingSteps.begin(),requirement.processingSteps.end());
            }
        }
        if (rules.takeawayProbability > 0) {
            required.insert(StationType::PackagingCounter);
            required.insert(StationType::TakeawayServingCounter);
        }
    }
    for (const auto& meta : catalog) {
        if (meta.ingredientType && needed.count(*meta.ingredientType) && !ingredients.count(*meta.ingredientType))
            issues.push_back(std::string("缺少") + meta.name);
        if (meta.type && !meta.ingredientType && required.count(*meta.type) && !types.count(*meta.type))
            issues.push_back(std::string("缺少") + meta.name);
    }
    for (int role=0; role<2; ++role) {
        const std::string player = role == 0 ? "P1" : "P2";
        const auto* spawn = spawns[role];
        if (!spawn) {
            if (role == 0 || level.playerCount == 2) issues.push_back("缺少 " + player + " 出生点");
            continue;
        }
        const auto origin = spawnCenter(*spawn);
        if (!layout::canOccupy(origin,layout::playerRadius,obstacles)) {
            issues.push_back(player + " 出生点不可站立");
            continue;
        }
        if (role == 1 && level.playerCount == 1) continue;
        const layout::ReachableKitchen reachable(obstacles,origin);
        for (const auto* station : stations)
            if (!reachable.reaches(bounds(*station))) issues.push_back(player + " 无法到达" + style(station->kind).name +
                " (" + std::to_string(station->x+1) + "," + std::to_string(station->y+1) + ")");
    }
    return issues;
}

EditableLevel sampleKitchen() {
    using K = ObjectKind;
    EditableLevel level;
    level.name = "示例厨房";
    level.duration = 120;
    level.target = 100;
    level.orders = 1;
    level.preset = Preset::EggPractice;
    for (int x=0; x<columns; ++x) {
        level.objects.push_back({K::Wall,x,0});
        level.objects.push_back({K::Wall,x,rows-1});
    }
    for (int y=1; y<rows-1; ++y) {
        level.objects.push_back({K::Wall,0,y});
        level.objects.push_back({K::Wall,columns-1,y});
    }
    for (int x=5; x<19; ++x)
        for (int y=6; y<10; ++y) level.objects.push_back({K::Floor,x,y});
    const Object setup[]{{K::P1,8,7},{K::P2,10,7},{K::Tomato,2,13},{K::Lettuce,5,13},
        {K::Mushroom,8,13},{K::Egg,11,13},{K::Milk,14,13},{K::Bread,17,13},{K::Cheese,20,13},
        {K::Board,5,3},{K::Stove,8,3},{K::Plate,11,3},{K::Serve,14,3},{K::Trash,17,3},
        {K::Oven,2,7},{K::Pack,20,7},{K::Takeaway,20,3}};
    level.objects.insert(level.objects.end(),std::begin(setup),std::end(setup));
    return level;
}

} // namespace game::editor
