#include "engine/input/InputManager.hpp"

#include <SDL3/SDL.h>

namespace wg::engine {

void InputManager::processEvents()
{
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) quitRequested_ = true;
    }
}

bool InputManager::isKeyDown(const SDL_Scancode key) const noexcept
{
    int keyCount = 0;
    const bool* keys = SDL_GetKeyboardState(&keyCount);
    return keys != nullptr && key >= 0 && key < keyCount && keys[key];
}

} // namespace wg::engine
