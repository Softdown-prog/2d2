#pragma once

#include "engine/assets/AssetManager.hpp"
#include "engine/config/Config.hpp"
#include "engine/graphics/Renderer.hpp"
#include "engine/input/InputManager.hpp"

#include <string>

namespace wg::engine {

class Engine final {
public:
    [[nodiscard]] bool initialize(const WindowConfig& windowConfig);
    void shutdown() noexcept;

    [[nodiscard]] Renderer& renderer() noexcept { return renderer_; }
    [[nodiscard]] AssetManager& assets() noexcept { return assets_; }
    [[nodiscard]] InputManager& input() noexcept { return input_; }
    [[nodiscard]] const std::string& error() const noexcept { return error_; }

private:
    Renderer renderer_;
    AssetManager assets_;
    InputManager input_;
    std::string error_;
    bool initialized_ { false };
};

} // namespace wg::engine
