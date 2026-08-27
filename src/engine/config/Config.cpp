#include "engine/config/Config.hpp"

#include <fstream>
#include <nlohmann/json.hpp>
#include <utility>

namespace wg::engine {

bool Config::load(const std::filesystem::path& path)
{
    error_.clear();
    std::ifstream file { path };
    if (!file) {
        error_ = "Could not open config: " + path.string();
        return false;
    }

    try {
        const nlohmann::json json = nlohmann::json::parse(file);
        const auto& window = json.at("window");
        WindowConfig loaded;
        loaded.title = window.at("title").get<std::string>();
        loaded.width = window.at("width").get<int>();
        loaded.height = window.at("height").get<int>();
        loaded.fullscreen = window.value("fullscreen", false);
        loaded.vsync = window.value("vsync", true);
        if (loaded.width <= 0 || loaded.height <= 0) {
            error_ = "Window dimensions must be positive in: " + path.string();
            return false;
        }
        window_ = std::move(loaded);
        return true;
    } catch (const nlohmann::json::exception& exception) {
        error_ = "Invalid config '" + path.string() + "': " + exception.what();
        return false;
    }
}

} // namespace wg::engine
