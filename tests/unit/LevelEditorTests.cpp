#include "core/BaselineLevels.h"
#include "gameplay/EditableLevel.h"
#include "gameplay/GameController.h"
#include "gameplay/LevelStorage.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

namespace {
namespace fs = std::filesystem;
using namespace game::editor;
using namespace game::core;
using K = ObjectKind;

void check(bool valid,const char* why) { if (!valid) throw std::runtime_error(why); }

bool issue(const EditableLevel& level,std::string_view expected) {
    const auto issues = validate(level);
    return std::any_of(issues.begin(),issues.end(),[expected](const auto& text) {
        return text.find(expected) != std::string::npos;
    });
}
void removeKind(EditableLevel& level,K kind) {
    level.objects.erase(std::remove_if(level.objects.begin(),level.objects.end(),[kind](const auto& obj) {
        return obj.kind == kind;
    }),level.objects.end());
}

void geometryTests() {
    auto level = sampleKitchen();
    check(validate(level).empty(),"sample must be valid");
    level.playerCount = 2;
    check(validate(level).empty(),"sample must be valid for two players");
    removeKind(level,K::P1);
    removeKind(level,K::P2);
    removeKind(level,K::Stove);
    check(issue(level,"P1 出生点") && issue(level,"P2 出生点") && issue(level,"缺少炉灶"),
          "multiple missing objects not diagnosed");
    level = sampleKitchen();
    level.preset = Preset::Baking;
    removeKind(level,K::Oven);
    removeKind(level,K::Tomato);
    check(issue(level,"缺少烘烤台") && issue(level,"缺少番茄架"),"recipe-stage requirements");
    level = sampleKitchen();
    level.preset = Preset::Takeaway;
    removeKind(level,K::Pack);
    removeKind(level,K::Takeaway);
    check(issue(level,"缺少打包台") && issue(level,"缺少外带口"),"takeaway requirements");

    level = sampleKitchen();
    std::string error;
    check(!place(level,{K::Stove,23,3},error),"multi-cell object crossed edge");
    check(!place(level,{K::Stove,9,4},error),"overlap accepted");
    check(erase(level,9,4) && issue(level,"缺少炉灶"),"erase must find object by full footprint");
    check(place(level,{K::Stove,8,3},error),"replace stove");
    level.objects.push_back({K::Wall,24,3});
    level.objects.push_back({K::Wall,9,4});
    check(issue(level,"越界") && issue(level,"重叠"),"validator did not catch malformed layout");

    level = sampleKitchen();
    level.playerCount = 2;
    for (int y=1; y<rows-1; ++y)
        check(place(level,{K::Wall,19,y},error),"barrier setup");
    check(place(level,{K::P2,22,5},error),"isolated player setup");
    check(issue(level,"P1 无法到达") && issue(level,"P2 无法到达"),"connectivity must be checked per spawn");
    level = sampleKitchen();
    level.duration = -1; level.target = 0; level.preset = Preset::Count;
    check(issue(level,"时长") && issue(level,"目标") && issue(level,"菜谱预设"),"invalid parameters");
}

void cook(const EditableLevel& level) {
    auto game = game::gameplay::makeGameController();
    const std::vector<StationDefinition> stations{{1,StationType::IngredientShelf,IngredientType::Egg},
        {2,StationType::CookingStove,{}},{3,StationType::ServingCounter,{}},{4,StationType::TrashBin,{}}};
    game->startLevel("custom",levelRules(level),stations,level.playerCount);
    const auto action = [&](int id,ActionType type,int player=1) {
        check(game->update(0,{{id,type,player}}).front().status == ActionStatus::Applied,"custom cooking action");
    };
    action(1,ActionType::Interact);
    action(2,ActionType::Interact);
    action(2,ActionType::ConfirmStove);
    game->pause();
    game->update(5,{});
    check(game->getSnapshot().remainingSeconds == level.duration,"pause did not hold custom clock");
    game->resume();
    game->update(4,{});
    action(2,ActionType::Interact,level.playerCount);
    action(3,ActionType::Interact,level.playerCount);
    auto snapshot = game->getSnapshot();
    check(snapshot.score == 100 && snapshot.stars == 3 && snapshot.stats.completedOrders == 1,
          "custom round did not use official scoring");
    game->restartLevel();
    check(game->getSnapshot().score == 0 && game->getSnapshot().players.size() == static_cast<std::size_t>(level.playerCount),
          "restart discarded custom configuration");
    check(baselineLevelRules(openingDayId)->targetScore == 500 &&
          baselineLevelRules(movingKitchenId)->enabledRecipes.size() == 8,"formal rules were changed");
}

void storageTests() {
    const auto dir = fs::path("editor-test-" + std::to_string(std::random_device{}()));
    LevelStorage repository(dir);
    const auto path = dir / "kitchen-1.xml";
    auto level = sampleKitchen();
    level.name = "双人厨房 <&> \"测试\"";
    level.playerCount = 2;
    level.duration = 87;
    std::string error;
    check(repository.save(1,level,false,error),"save failed");
    check(!repository.save(1,level,false,error),"unconfirmed overwrite");
    check(!repository.save(6,level,true,error),"invalid slot accepted");
    auto loaded = repository.load(1,error);
    check(loaded && validate(*loaded).empty() && loaded->objects == level.objects && loaded->name == level.name &&
        loaded->duration == level.duration && loaded->target == level.target && loaded->preset == level.preset &&
        loaded->orders == level.orders && loaded->playerCount == level.playerCount,"round-trip differs");
    for (std::size_t i=0; i<musicOptions.size(); ++i) {
        level.music = static_cast<MusicChoice>(i);
        check(repository.save(1,level,true,error),"save music choice");
        const auto restored = repository.load(1,error);
        check(restored && restored->music == level.music && error.empty(),"music round-trip");
    }
    cook(*loaded);
    loaded->playerCount = 1;
    cook(*loaded);

    const auto draft = EditableLevel{};
    check(repository.save(1,draft,true,error),"draft save failed");
    const auto draftRead = repository.load(1,error);
    check(draftRead && !validate(*draftRead).empty(),"incomplete draft became playable");
    const std::string header =
        "<kitchen schemaVersion=\"1\" name=\"Test\" width=\"24\" height=\"16\" "
        "duration=\"120\" target=\"300\" players=\"1\" orders=\"1\" preset=\"0\">";
    const auto write = [&](const std::string& bytes) { std::ofstream(path,std::ios::binary) << bytes; };
    write(header + "</kitchen>");
    const auto legacy = repository.load(1,error);
    check(legacy && legacy->music == defaultMusic && error.empty(),"legacy XML music default");
    write(header.substr(0,header.size()-1) + " musicId=\"missing\"></kitchen>");
    const auto unknown = repository.load(1,error);
    check(unknown && unknown->music == defaultMusic && !error.empty(),"unknown music fallback warning");
    write("<bad");
    check(!repository.load(1,error) && error.find("损坏") != std::string::npos,"damaged XML accepted");
    write("<kitchen schemaVersion=\"3\"/>");
    check(!repository.load(1,error) && error.find("版本") != std::string::npos,"unknown schema accepted");
    write("<kitchen schemaVersion=\"1\"/>");
    check(!repository.load(1,error),"missing fields accepted");
    write(header + "<object kind=\"meteor\" x=\"2\" y=\"1\"/></kitchen>");
    check(!repository.load(1,error) && error.find("未知") != std::string::npos,"unknown type accepted");
    write(header + "<object kind=\"egg\" x=\"2x\" y=\"1\"/></kitchen>");
    check(!repository.load(1,error),"bad coordinate type accepted");
    fs::remove(path);
    fs::remove(dir);
}
}

int main() {
    try { geometryTests(); storageTests(); }
    catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
