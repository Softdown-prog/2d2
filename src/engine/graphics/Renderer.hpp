#pragma once

#include "engine/graphics/VisualEffects.hpp"

#include <SDL3/SDL.h>

#include <string>

namespace wg::engine {

class Texture;

class Renderer final {
public:
    Renderer() = default;
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) = delete;
    Renderer& operator=(Renderer&&) = delete;

    [[nodiscard]] bool create(const std::string& title, int width, int height, bool fullscreen, bool vsync);
    void clear(unsigned char red = 28, unsigned char green = 36, unsigned char blue = 48) const;
    void draw(const Texture& texture, float x, float y, float scale = 1.0F) const;
    void draw(const Texture& texture, float x, float y, float scale, const SpriteVisualStyle& style) const;
    void drawSceneOverlays(const SceneVisualStyle& style) const;
    void setWindowTitle(const std::string& title) const;
    void present() const;
    void destroy() noexcept;

    [[nodiscard]] SDL_Renderer* nativeHandle() const noexcept { return renderer_; }
    [[nodiscard]] int width() const noexcept;
    [[nodiscard]] int height() const noexcept;
    [[nodiscard]] const std::string& error() const noexcept { return error_; }

private:
    SDL_Window* window_ { nullptr };
    SDL_Renderer* renderer_ { nullptr };
    int width_ { 0 };
    int height_ { 0 };
    std::string error_;
};

} // namespace wg::engine
