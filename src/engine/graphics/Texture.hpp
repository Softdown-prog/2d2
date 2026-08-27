#pragma once

#include <SDL3/SDL.h>

#include <string>

namespace wg::engine {

class Renderer;

class Texture final {
public:
    Texture() = default;
    ~Texture();
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    [[nodiscard]] bool load(const Renderer& renderer, const std::string& path);
    void reset() noexcept;

    [[nodiscard]] SDL_Texture* nativeHandle() const noexcept { return texture_; }
    [[nodiscard]] int width() const noexcept { return width_; }
    [[nodiscard]] int height() const noexcept { return height_; }
    [[nodiscard]] const std::string& error() const noexcept { return error_; }

private:
    SDL_Texture* texture_ { nullptr };
    int width_ { 0 };
    int height_ { 0 };
    std::string error_;
};

} // namespace wg::engine
