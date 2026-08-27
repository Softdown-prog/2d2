#pragma once

#include <filesystem>
#include <string>

namespace wg::engine {

struct WindowConfig {
    std::string title { "World Game Prototype" };
    int width { 1280 };
    int height { 720 };
    bool fullscreen { false };
    bool vsync { true };
};

class Config final {
public:
    [[nodiscard]] bool load(const std::filesystem::path& path);
    [[nodiscard]] const WindowConfig& window() const noexcept { return window_; }
    [[nodiscard]] const std::string& error() const noexcept { return error_; }

private:
    WindowConfig window_ {};
    std::string error_;
};

} // namespace wg::engine
