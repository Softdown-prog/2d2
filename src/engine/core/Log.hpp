#pragma once

#include <iostream>
#include <string_view>

namespace wg::engine::log {

inline void info(const std::string_view message)
{
    std::cout << "[INFO] " << message << '\n';
}

inline void error(const std::string_view message)
{
    std::cerr << "[ERROR] " << message << '\n';
}

} // namespace wg::engine::log
