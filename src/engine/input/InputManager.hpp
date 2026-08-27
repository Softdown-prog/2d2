#pragma once

#include <SDL3/SDL_scancode.h>

namespace wg::engine {

class InputManager final {
public:
    void beginFrame() noexcept { quitRequested_ = false; }
    void processEvents();
    [[nodiscard]] bool quitRequested() const noexcept { return quitRequested_; }
    [[nodiscard]] bool isKeyDown(SDL_Scancode key) const noexcept;

private:
    bool quitRequested_ { false };
};

} // namespace wg::engine
