#pragma once

#include "engine/Engine.hpp"
#include "engine/config/Config.hpp"
#include "engine/core/GameClock.hpp"

#include <string>

namespace wg::engine {

class IApplicationLayer {
public:
    virtual ~IApplicationLayer() = default;
    virtual bool onInitialize(Engine& engine) = 0;
    virtual void onUpdate(float deltaTime) = 0;
    virtual void onRender(Renderer& renderer) = 0;
    virtual void onShutdown() = 0;
};

class Application final {
public:
    explicit Application(IApplicationLayer& layer) : layer_(layer) {}
    ~Application();
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    [[nodiscard]] bool initialize();
    void run();
    void shutdown() noexcept;

private:
    IApplicationLayer& layer_;
    Config config_;
    Engine engine_;
    GameClock clock_;
    bool initialized_ { false };
    bool running_ { false };
};

} // namespace wg::engine
