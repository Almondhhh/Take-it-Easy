#pragma once

#include "gameplay/EditableLevel.h"
#include <filesystem>

namespace game::editor {

// 管理指定目录的五个 XML 草稿槽，允许保存暂不可试玩的草稿。
class LevelStorage {
public:
    static constexpr int slotCount = 5;
    explicit LevelStorage(std::filesystem::path directory) : directory_(std::move(directory)) {}
    bool exists(int slot) const;
    bool save(int slot, const EditableLevel& level, bool overwrite, std::string& error) const;
    // 结构非法则返回空；未知曲目仍可加载，error 给出回退提示。
    std::optional<EditableLevel> load(int slot, std::string& error) const;

private:
    std::filesystem::path slotPath(int slot) const;
    std::filesystem::path directory_;
};

} // namespace game::editor
