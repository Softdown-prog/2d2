#include "engine/graphics/Renderer.hpp"

#include "engine/graphics/Texture.hpp"

namespace wg::engine {

Renderer::~Renderer()
{
    destroy();
}

bool Renderer::create(const std::string& title, const int width, const int height, const bool fullscreen, const bool vsync)
{
    destroy();
    error_.clear();

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
    if (fullscreen) flags |= SDL_WINDOW_FULLSCREEN;
    window_ = SDL_CreateWindow(title.c_str(), width, height, flags);
    if (window_ == nullptr) {
        error_ = std::string { "Failed to create window: " } + SDL_GetError();
        return false;
    }
    width_ = width;
    height_ = height;
    renderer_ = SDL_CreateRenderer(window_, nullptr);
    if (renderer_ == nullptr) {
        error_ = std::string { "Failed to create renderer: " } + SDL_GetError();
        destroy();
        return false;
    }
    if (!SDL_SetRenderVSync(renderer_, vsync ? 1 : 0)) {
        error_ = std::string { "Failed to set VSync: " } + SDL_GetError();
        destroy();
        return false;
    }
    return true;
}

void Renderer::clear(const unsigned char red, const unsigned char green, const unsigned char blue) const
{
    SDL_SetRenderDrawColor(renderer_, red, green, blue, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer_);
}

void Renderer::draw(const Texture& texture, const float x, const float y, const float scale) const
{
    if (renderer_ == nullptr || texture.nativeHandle() == nullptr || scale <= 0.0F) return;
    const SDL_FRect destination {
        x,
        y,
        static_cast<float>(texture.width()) * scale,
        static_cast<float>(texture.height()) * scale,
    };
    SDL_RenderTexture(renderer_, texture.nativeHandle(), nullptr, &destination);
}

void Renderer::present() const
{
    SDL_RenderPresent(renderer_);
}

int Renderer::width() const noexcept
{
    int currentWidth = width_;
    int currentHeight = height_;
    if (renderer_ != nullptr) SDL_GetCurrentRenderOutputSize(renderer_, &currentWidth, &currentHeight);
    return currentWidth;
}

int Renderer::height() const noexcept
{
    int currentWidth = width_;
    int currentHeight = height_;
    if (renderer_ != nullptr) SDL_GetCurrentRenderOutputSize(renderer_, &currentWidth, &currentHeight);
    return currentHeight;
}

void Renderer::destroy() noexcept
{
    if (renderer_ != nullptr) SDL_DestroyRenderer(renderer_);
    if (window_ != nullptr) SDL_DestroyWindow(window_);
    renderer_ = nullptr;
    window_ = nullptr;
    width_ = 0;
    height_ = 0;
}

} // namespace wg::engine
