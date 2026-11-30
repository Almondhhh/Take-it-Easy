#pragma once

#include <string_view>

namespace game::core {

class EnvironmentInfo final {
public:
    static constexpr std::string_view projectName() noexcept
    {
        return "Programming Paradigms Game";
    }

    static std::string_view cppStandard() noexcept;
};

} // namespace game::core
