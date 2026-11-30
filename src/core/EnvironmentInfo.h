#pragma once

#include <string_view>

namespace game::core {

class EnvironmentInfo final {
public:
    static constexpr std::string_view projectName() noexcept
    {
        return "Timed Restaurant";
    }

    static std::string_view cppStandard() noexcept;
};

} // namespace game::core
