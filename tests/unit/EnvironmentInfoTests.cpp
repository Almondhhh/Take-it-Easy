#include "core/EnvironmentInfo.h"

#include <iostream>

int main()
{
    using game::core::EnvironmentInfo;

    if (EnvironmentInfo::projectName().empty()) {
        std::cerr << "Project name must not be empty.\n";
        return 1;
    }
    if (EnvironmentInfo::cppStandard() != "C++17") {
        std::cerr << "Unexpected C++ standard marker.\n";
        return 2;
    }

    std::cout << "Core environment test passed.\n";
    return 0;
}
