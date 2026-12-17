#include "shared/KitchenGeometry.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace game::layout {

bool Footprint::overlaps(const Footprint& other) const
{
    return x < other.x + other.w && x + w > other.x &&
        y < other.y + other.h && y + h > other.y;
}

bool Footprint::inKitchen() const
{
    return x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= kitchenWidth && y + h <= kitchenHeight;
}

bool footprintFits(Footprint bounds, const std::vector<Footprint>& obstacles)
{
    return bounds.inKitchen() && std::none_of(obstacles.begin(), obstacles.end(),
        [bounds](const Footprint& obstacle) { return obstacle.overlaps(bounds); });
}

namespace {
bool clear(Footprint body, const std::vector<Footprint>& obstacles)
{
    return body.inKitchen() && std::none_of(obstacles.begin(), obstacles.end(), [body](const Footprint& obstacle) {
        return body.x <= obstacle.x + obstacle.w && body.x + body.w >= obstacle.x &&
            body.y <= obstacle.y + obstacle.h && body.y + body.h >= obstacle.y;
    });
}

bool clearBetween(Point a, Point b, const std::vector<Footprint>& obstacles)
{
    return clear({std::min(a.x,b.x) - playerRadius, std::min(a.y,b.y) - playerRadius,
        std::abs(a.x-b.x) + 2*playerRadius, std::abs(a.y-b.y) + 2*playerRadius}, obstacles);
}
}

bool canOccupy(Point point, float radius, const std::vector<Footprint>& obstacles)
{
    return clear({point.x-radius, point.y-radius, 2*radius, 2*radius}, obstacles);
}

std::array<Point,4> approaches(Footprint station, Point from)
{
    const float x = std::clamp(from.x, station.x+6, station.x+station.w-6);
    const float y = std::clamp(from.y, station.y+6, station.y+station.h-6);
    return {{{station.x-12,y},{station.x+station.w+12,y},{x,station.y-12},{x,station.y+station.h+12}}};
}

ReachableKitchen::ReachableKitchen(std::vector<Footprint> obstacles, Point spawn)
    : obstacles_(std::move(obstacles)), reached_(columns * rows)
{
    if (!canOccupy(spawn, playerRadius, obstacles_)) return;
    std::vector<int> queue;
    const auto offer = [&](int x, int y, Point origin) {
        if (x < 0 || x >= columns || y < 0 || y >= rows) return;
        const int index = y * columns + x;
        if (reached_[index] || !clearBetween(origin, {float(x*step),float(y*step)}, obstacles_)) return;
        reached_[index] = true;
        queue.push_back(index);
    };
    const int x = static_cast<int>(spawn.x) / step, y = static_cast<int>(spawn.y) / step;
    for (int dx=0; dx<=1; ++dx)
        for (int dy=0; dy<=1; ++dy)
            offer(x+dx,y+dy,spawn);
    for (std::size_t i=0; i<queue.size(); ++i) {
        const int col = queue[i] % columns, row = queue[i] / columns;
        const Point center{float(col*step),float(row*step)};
        offer(col-1,row,center);
        offer(col+1,row,center);
        offer(col,row-1,center);
        offer(col,row+1,center);
    }
}

bool ReachableKitchen::connects(Point position) const
{
    if (!canOccupy(position, playerRadius, obstacles_)) return false;
    const int x = static_cast<int>(position.x) / step, y = static_cast<int>(position.y) / step;
    for (int dx=0; dx<=1; ++dx)
        for (int dy=0; dy<=1; ++dy) {
            const int col = x+dx, row = y+dy;
            if (col < columns && row < rows && reached_[row*columns+col] &&
                clearBetween(position, {float(col*step),float(row*step)}, obstacles_)) return true;
        }
    return false;
}

bool ReachableKitchen::reaches(Footprint station) const
{
    for (float x=station.x+6; x<=station.x+station.w-6; x+=step) {
        const auto sides = approaches(station,{x,station.y});
        if (connects(sides[2]) || connects(sides[3])) return true;
    }
    for (float y=station.y+6; y<=station.y+station.h-6; y+=step) {
        const auto sides = approaches(station,{station.x,y});
        if (connects(sides[0]) || connects(sides[1])) return true;
    }
    return false;
}

} // namespace game::layout
