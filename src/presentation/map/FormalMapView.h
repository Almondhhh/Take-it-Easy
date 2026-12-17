#pragma once

#include "cocos2d.h"
#include "shared/KitchenGeometry.h"
#include "gameplay/EditableLevel.h"
#include <array>
#include <string>
#include <vector>
#include <optional>

namespace restaurant::presentation {

struct FormalStation {
    int id = 0;
    std::string type;
    std::string name;
    std::string ingredient;
    unsigned layoutRevision = 0;
    cocos2d::Rect bounds;
    cocos2d::Vec2 interaction;
};

// 拥有显示与碰撞几何，不拥有规则工位；工位指针借用当前地图存储。
class FormalMapView final : public cocos2d::Node {
public:
    CREATE_FUNC(FormalMapView);
    bool init() override;
    bool load(const std::string& mapResource, std::string& error);
    void load(const game::editor::EditableLevel& level);
    static cocos2d::Color3B spawnMarkerColor(bool second);
    static void drawEditableObject(cocos2d::Node* parent, const game::editor::Object& object,
                                   bool compactSpawnMarkers = false);
    bool canOccupy(const cocos2d::Vec2& position, float radius) const;
    const FormalStation* targetAt(const cocos2d::Vec2& playerPosition) const;
    std::optional<cocos2d::Vec2> approachFor(const FormalStation& station, const cocos2d::Vec2& playerPosition) const;
    const FormalStation* hoveredAt(const cocos2d::Vec2& mapPosition) const;
    cocos2d::Vec2 spawn() const { return spawn_; }
    std::optional<cocos2d::Vec2> cooperativeSpawn() const;
    const std::vector<FormalStation>& stations() const { return stations_; }
    const std::vector<cocos2d::Rect>& obstacles() const { return obstacles_; }
    cocos2d::Node* debugNode() const { return debugNode_; }

    bool hasMovingStation() const { return movingStation_ != nullptr; }
    const cocos2d::Rect& movingFootprint(int candidate) const { return candidates_[candidate]; }
    // 目标安全才同步更新美术、障碍、交互位置与修订号；失败不移动。
    bool moveStation(int candidate, const std::vector<cocos2d::Vec2>& players);

private:
    void refreshDebugGeometry();
    FormalStation* movingStation_ = nullptr;
    cocos2d::Sprite* movingArt_ = nullptr;
    std::size_t movingObstacle_ = 0;
    std::array<cocos2d::Rect,3> candidates_;
    std::vector<game::layout::ReachableKitchen> reachableLayouts_;
    cocos2d::Node* debugGeometry_ = nullptr;
    std::vector<FormalStation> stations_;
    std::vector<cocos2d::Rect> obstacles_;
    cocos2d::Vec2 spawn_;
    std::optional<cocos2d::Vec2> explicitP2_;
    cocos2d::Node* debugNode_ = nullptr;
};

} // namespace restaurant::presentation
