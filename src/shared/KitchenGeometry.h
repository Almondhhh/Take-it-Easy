#pragma once

#include <array>
#include <vector>

namespace game::layout {

inline constexpr int kitchenWidth = 768;
inline constexpr int kitchenHeight = 512;
inline constexpr float playerRadius = 9;

struct Point { float x, y; };
struct Footprint {
    float x, y, w, h;
    bool overlaps(const Footprint& other) const;
    bool inKitchen() const;
};

bool canOccupy(Point point, float radius, const std::vector<Footprint>& obstacles);
std::array<Point,4> approaches(Footprint station, Point from);
bool footprintFits(Footprint station, const std::vector<Footprint>& obstacles);

// 按角色半径从出生点计算可达区域；验证工位交互侧，不要求能进入障碍格。
class ReachableKitchen {
public:
    ReachableKitchen(std::vector<Footprint> obstacles, Point spawn);
    bool connects(Point position) const;
    bool reaches(Footprint station) const;

private:
    static constexpr int step = 4;
    static constexpr int columns = kitchenWidth / step + 1;
    static constexpr int rows = kitchenHeight / step + 1;
    std::vector<Footprint> obstacles_;
    std::vector<bool> reached_;
};

} // namespace game::layout
