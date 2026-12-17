#pragma once

#include "core/GameTypes.h"

#include <array>
#include <utility>

namespace game::core {

// 每人独有九格，同一 itemId 每格最多三件；操作只转移选中格的一件。
class PlayerInventory {
public:
    // 手持物直接来自当前选中格，背包内不存在第二份独立状态。
    const std::optional<Item>& heldItem() const
    {
        return slots_[selected_].item;
    }

    const std::array<InventorySlot, inventorySlotCount>& slots() const { return slots_; }
    int selectedSlot() const { return selected_; }
    void selectSlot(int index) { selected_ = (index % static_cast<int>(inventorySlotCount) + static_cast<int>(inventorySlotCount)) % static_cast<int>(inventorySlotCount); }

    bool canHold(const Item& item) const
    {
        for (const auto& slot : slots_)
            if (slot.item && slot.quantity < 3 && itemId(*slot.item) == itemId(item)) return true;
        for (const auto& slot : slots_) if (!slot.item) return true;
        return false;
    }

    // 成功可回填并选中接收格；失败不改库存、选择或输出参数。
    bool tryHold(Item item, bool selectReceived = false, std::optional<int>* receivedSlot = nullptr)
    {
        // 优先叠入相同 itemId；满堆后使用第一个空格。失败绝不修改背包。
        for (std::size_t index=0; index<slots_.size(); ++index) {
            auto& slot = slots_[index];
            if (slot.item && slot.quantity < 3 && itemId(*slot.item) == itemId(item)) {
                ++slot.quantity;
                if (selectReceived) selected_ = static_cast<int>(index);
                if (receivedSlot) *receivedSlot = static_cast<int>(index);
                return true;
            }
        }
        for (std::size_t index=0; index<slots_.size(); ++index) {
            auto& slot = slots_[index];
            if (!slot.item) {
                slot.item = std::move(item);
                slot.quantity = 1;
                if (selectReceived) selected_ = static_cast<int>(index);
                if (receivedSlot) *receivedSlot = static_cast<int>(index);
                return true;
            }
        }
        return false;
    }

    void clear()
    {
        auto& slot = slots_[selected_];
        if (slot.quantity > 0 && --slot.quantity == 0) slot.item.reset();
    }

private:
    std::array<InventorySlot, inventorySlotCount> slots_{};
    int selected_ = 0;
};

} // namespace game::core
