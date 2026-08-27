#include "engine/core/Application.hpp"

#include "engine/core/Log.hpp"

namespace wg::engine {

Application::~Application()
{
    shutdown();
}

bool Application::initialize()
{
    if (initialized_) return true;
    if (!config_.load(WG_DEFAULT_CONFIG_PATH)) {
        log::error(config_.error());
        return false;
    }
    log::info("Configuration loaded");
    if (!engine_.initialize(config_.window())) {
        log::error(engine_.error());
        return false;
    }
    if (!layer_.onInitialize(engine_)) {
        log::error("Game layer initialization failed");
        engine_.shutdown();
        return false;
    }
    clock_.reset();
    initialized_ = true;
    return true;
}

void Application::run()
{
    if (!initialized_) return;
    running_ = true;
    while (running_) {
        engine_.input().beginFrame();
        engine_.input().processEvents();
        if (engine_.input().quitRequested()) {
            running_ = false;
            continue;
        }
        layer_.onUpdate(clock_.tick());
        engine_.renderer().clear();
        layer_.onRender(engine_.renderer());
        engine_.renderer().present();
    }
}

void Application::shutdown() noexcept
{
    if (!initialized_) return;
    running_ = false;
    layer_.onShutdown();
    engine_.shutdown();
    initialized_ = false;
}

} // namespace wg::engine
