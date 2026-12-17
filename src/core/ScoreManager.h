#pragma once

#include <algorithm>
#include <optional>

namespace game::core {

// 管理本局共享分数、连击和奖励统计；控制器决定何时推进时钟或断连击。
class ScoreManager {
public:
    static constexpr float comboWindow = 12.0F;
    void advance(float seconds)
    {
        elapsed_ += seconds;
        if (lastDelivery_ && elapsed_ - *lastDelivery_ > comboWindow) breakCombo();
    }
    void breakCombo()
    {
        combo_ = 0;
        lastDelivery_.reset();
    }

    // orderPoints 已含急单和打包加成；rushExtra 另作统计，返回本次连击奖励。
    int recordDelivery(int orderPoints, int rushExtra = 0)
    {
        if (lastDelivery_ && elapsed_ - *lastDelivery_ <= comboWindow) {
            ++combo_;
        } else {
            combo_ = 1;
        }
        lastDelivery_ = elapsed_;
        maxCombo_ = std::max(maxCombo_, combo_);
        const int bonus = 20 * std::min(combo_ - 1, 3);
        points_ += orderPoints + bonus;
        comboBonus_ += bonus;
        rushBonus_ += rushExtra;
        return bonus;
    }

    int points() const { return points_; }
    int combo() const { return combo_; }
    int maxCombo() const { return maxCombo_; }
    int comboBonus() const { return comboBonus_; }
    int rushBonus() const { return rushBonus_; }
    float comboRemaining() const
    {
        return lastDelivery_ ? static_cast<float>(std::max(0.0, comboWindow - (elapsed_ - *lastDelivery_))) : 0.0F;
    }

    int stars(int target) const
    {
        if (points_ <= 0) return 0;
        if (targetReached(target)) return 3;
        return points_ >= twoStarThreshold(target) ? 2 : 1;
    }
    bool targetReached(int target) const { return points_ > 0 && points_ >= target; }

    int pointsToNextStar(int target) const
    {
        switch (stars(target)) {
        case 0: return 1 - points_;
        case 1: return twoStarThreshold(target) - points_;
        case 2: return target - points_;
        default: return 0;
        }
    }

private:
    static int twoStarThreshold(int target)
    {
        return target / 2 + target % 2;
    }
    double elapsed_ = 0;
    std::optional<double> lastDelivery_;
    int points_ = 0;
    int combo_ = 0;
    int maxCombo_ = 0;
    int comboBonus_ = 0;
    int rushBonus_ = 0;
};

} // namespace game::core
