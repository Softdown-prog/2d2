#include "engine/Engine.hpp"

#include "engine/core/Log.hpp"

#include <SDL3/SDL.h>

namespace wg::engine {

bool Engine::initialize(const WindowConfig& windowConfig)
{
    if (initialized_) return true;
    error_.clear();
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        error_ = std::string { "SDL initialization failed: " } + SDL_GetError();
        return false;
    }
    log::info("SDL initialized");

    if (!renderer_.create(windowConfig.title, windowConfig.width, windowConfig.height,
                          windowConfig.fullscreen, windowConfig.vsync)) {
        error_ = renderer_.error();
        SDL_Quit();
        return false;
    }
    initialized_ = true;
    log::info("Window and renderer created");
    return true;
}

void Engine::shutdown() noexcept
{
    if (!initialized_) return;
    assets_.clear();
    renderer_.destroy();
    SDL_Quit();
    initialized_ = false;
    log::info("SDL shutdown complete");
}

} // namespace wg::engine
