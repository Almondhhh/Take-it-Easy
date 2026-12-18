#pragma once

#include <cstdint>
#include <random>

namespace game::gameplay {

// 只管理 A/B/C 位置及稳定、预警、等待的时间，不持有工位或碰撞几何。
class DynamicLayout {
public:
    enum class Phase { Stable, Warning, Waiting };
    enum class Event { Warning, Waiting, Moved, Cancelled };
    static constexpr float warningSeconds = 4;
    static constexpr float cycleSeconds = 24;
    static constexpr float waitSeconds = 3;

    explicit DynamicLayout(std::uint32_t seed = std::random_device{}()) : random_(seed) {}
    int position() const { return position_; }
    int target() const { return target_; }
    Phase phase() const { return phase_; }
    // HUD 仅读取当前阶段的剩余时间，暂停和恢复均沿用关卡时钟。
    float remainingSeconds() const { return remaining_; }

    // tryMove 成功才提交位置；notify 通知场景。一个时间步可继续推进下一阶段。
    template<class TryMove, class Notify>
    void advance(float seconds, const TryMove& tryMove, const Notify& notify)
    {
        while (seconds > 0) {
            if (phase_ == Phase::Waiting && tryMove(target_)) {
                finish(Event::Moved, notify);
                continue;
            }
            if (seconds < remaining_) {
                remaining_ -= seconds;
                return;
            }
            seconds -= remaining_;
            switch (phase_) {
            case Phase::Stable:
                target_ = (position_ + std::uniform_int_distribution<int>(1,2)(random_)) % 3;
                phase_ = Phase::Warning;
                remaining_ = warningSeconds;
                notify(Event::Warning);
                break;
            case Phase::Warning:
                if (tryMove(target_)) {
                    finish(Event::Moved, notify);
                } else {
                    phase_ = Phase::Waiting;
                    remaining_ = waitSeconds;
                    notify(Event::Waiting);
                }
                break;
            case Phase::Waiting:
                finish(Event::Cancelled, notify);
                break;
            }
        }
    }

private:
    template<class Notify>
    void finish(Event event, const Notify& notify)
    {
        if (event == Event::Moved) position_ = target_;
        target_ = -1;
        phase_ = Phase::Stable;
        remaining_ = cycleSeconds - warningSeconds;
        notify(event);
    }

    std::mt19937 random_;
    Phase phase_ = Phase::Stable;
    int position_ = 0;
    int target_ = -1;
    float remaining_ = cycleSeconds - warningSeconds;
};

} // namespace game::gameplay
