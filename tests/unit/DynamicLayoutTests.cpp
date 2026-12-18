#include "core/BaselineLevels.h"
#include "gameplay/DynamicLayout.h"
#include "shared/KitchenGeometry.h"

#include <iostream>
#include <set>
#include <stdexcept>

using game::gameplay::DynamicLayout;
using Phase = DynamicLayout::Phase;
using Event = DynamicLayout::Event;
using namespace game::layout;

void check(bool success, const char* failure) {
    if (!success) throw std::runtime_error(failure);
}

int main() {
    try {
        using namespace game::core;
        check(baselineLevelId(3) == std::string_view(bakeryId) &&
            baselineLevelId(4) == std::string_view(movingKitchenId), "formal order");
        check(baselineLevelMusic(bakeryId) == KitchenMusic::CoffeeJazz &&
            baselineLevelMusic(movingKitchenId) == KitchenMusic::Summer &&
            baselineLevelMusic(takeawayId) == KitchenMusic::Summer,"formal music");
        const auto rules = baselineLevelRules(movingKitchenId);
        check(rules && rules->targetScore == 750 && rules->enabledRecipes.size() == 8 &&
            rules->takeawayProbability == 0,"fourth level rules");

        DynamicLayout layout(71);
        Point p1{120,130}, p2{160,150};
        const std::array<Footprint,3> footprints{{{576,384,64,64},{144,224,64,64},{528,256,64,64}}};
        const std::vector<Footprint> fixed{{200,330,240,40},{630,40,64,64}};
        std::vector<ReachableKitchen> layouts;
        for (auto bounds : footprints) {
            check(footprintFits(bounds,fixed),"overlap or outside");
            auto solids = fixed;
            solids.push_back(bounds);
            auto& reachable = layouts.emplace_back(solids,p1);
            check(reachable.connects(p2) && reachable.reaches(bounds) && reachable.reaches(fixed.back()),
                "spawn cannot reach station");
            check(!reachable.connects({bounds.x+32,bounds.y+32}),"stove collides");
        }
        const auto canMove = [&](int i) { return layouts[i].connects(p1) && layouts[i].connects(p2); };
        std::vector<Event> events;
        const auto notify = [&](Event event) { events.push_back(event); };
        layout.advance(19,canMove,notify);
        check(events.empty(),"early warning");
        layout.advance(1,canMove,notify);
        const int target = layout.target();
        check(target != 0 && layout.phase() == Phase::Warning,"warning at 20");
        const auto bounds = footprints[target];
        p2 = {bounds.x+32,bounds.y+32};
        layout.advance(0,canMove,notify);
        check(layout.target() == target && layout.remainingSeconds() == 4 && events.size() == 1,"paused step");
        layout.advance(3,canMove,notify);
        check(layout.target() == target && layout.phase() == Phase::Warning && layout.remainingSeconds() == 1,"unstable warning");
        layout.advance(1,canMove,notify);
        check(layout.position() == 0 && layout.phase() == Phase::Waiting && layout.target() == target,"P2 blocked at 24");
        layout.advance(2,canMove,notify);
        check(layout.target() == target && layout.phase() == Phase::Waiting,"unstable waiting");
        p1 = p2; p2 = {120,130};
        layout.advance(1,canMove,notify);
        check(layout.position() == 0 && layout.phase() == Phase::Stable && layout.target() == -1 &&
            events.back() == Event::Cancelled,"P1 blocked through timeout");
        p1 = {120,130};
        layout.advance(20,canMove,notify);
        const int next = layout.target();
        p1 = {footprints[next].x+32,footprints[next].y+32};
        layout.advance(4,canMove,notify);
        p1 = {120,130};
        layout.advance(.25F,canMove,notify);
        check(layout.position() == next && events.back() == Event::Moved,"delayed move");
        check(layouts[next].connects({608,416}),"old footprint still blocked");

        DynamicLayout stepped(71), batched(71);
        std::vector<int> a, b;
        std::set<int> visits{0};
        const auto clear = [](int) { return true; };
        int previous = 0;
        for (int i=0; i<7; ++i) {
            stepped.advance(24,clear,[&](Event event) {
                if (event == Event::Moved) { a.push_back(stepped.position()); visits.insert(a.back()); }
            });
            check(stepped.position() != previous,"random target equals source");
            previous = stepped.position();
        }
        batched.advance(7*24,clear,[&](Event event) {
            if (event == Event::Moved) b.push_back(batched.position());
        });
        check(a == b && visits.size() == 3,"seed reproducibility or large step");
        check(DynamicLayout(71).position() == 0,"restart not A");
        ReachableKitchen split({{366,0,32,512}},{112,128});
        check(!split.connects({500,130}),"isolated player should block relocation");
    } catch(const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
