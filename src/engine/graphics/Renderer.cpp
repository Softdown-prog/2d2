#include "engine/graphics/Renderer.hpp"

#include "engine/graphics/Texture.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace wg::engine {

namespace {

Uint8 toByte(const float value)
{
    return static_cast<Uint8>(std::lround(std::clamp(value, 0.0F, 1.0F) * 255.0F));
}

void setTextureModulation(SDL_Texture* texture, const ColorRgba color, const float opacity)
{
    SDL_SetTextureColorMod(texture, toByte(color.red), toByte(color.green), toByte(color.blue));
    SDL_SetTextureAlphaMod(texture, toByte(opacity * color.alpha));
}

} // namespace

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
    draw(texture, x, y, scale, {});
}

void Renderer::draw(const Texture& texture, const float x, const float y, const float scale,
                    const SpriteVisualStyle& style) const
{
    if (renderer_ == nullptr || texture.nativeHandle() == nullptr || scale <= 0.0F) return;
    const SDL_FRect destination {
        x + style.offsetX,
        y + style.offsetY,
        static_cast<float>(texture.width()) * scale,
        static_cast<float>(texture.height()) * scale,
    };
    const auto drawPass = [&](const float offsetX, const float offsetY, const ColorRgba color,
                              const float opacity) {
        SDL_FRect pass = destination;
        pass.x += offsetX;
        pass.y += offsetY;
        setTextureModulation(texture.nativeHandle(), color, opacity);
        SDL_RenderTexture(renderer_, texture.nativeHandle(), nullptr, &pass);
    };

    if (style.glowStrength > 0.0F) {
        constexpr std::array<SDL_FPoint, 8> haloOffsets {{
            {-1.0F, 0.0F}, {1.0F, 0.0F}, {0.0F, -1.0F}, {0.0F, 1.0F},
            {-0.7F, -0.7F}, {0.7F, -0.7F}, {-0.7F, 0.7F}, {0.7F, 0.7F},
        }};
        const float radius = 2.0F + style.glowStrength * 3.0F;
        for (const auto offset : haloOffsets) {
            drawPass(offset.x * radius, offset.y * radius, style.glowColor,
                     style.opacity * style.glowStrength * 0.18F);
        }
    }
    if (style.outlineThickness > 0.0F) {
        constexpr std::array<SDL_FPoint, 8> outlineOffsets {{
            {-1.0F, 0.0F}, {1.0F, 0.0F}, {0.0F, -1.0F}, {0.0F, 1.0F},
            {-0.7F, -0.7F}, {0.7F, -0.7F}, {-0.7F, 0.7F}, {0.7F, 0.7F},
        }};
        for (const auto offset : outlineOffsets) {
            drawPass(offset.x * style.outlineThickness, offset.y * style.outlineThickness,
                     style.outlineColor, style.opacity);
        }
    }
    drawPass(0.0F, 0.0F, style.tint, style.opacity);
    setTextureModulation(texture.nativeHandle(), {}, 1.0F);
}

void Renderer::drawSceneOverlays(const SceneVisualStyle& style) const
{
    if (renderer_ == nullptr) return;
    const SDL_FRect viewport {0.0F, 0.0F, static_cast<float>(width()), static_cast<float>(height())};
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    const auto drawOverlay = [&](const ColorRgba color, const float opacity) {
        if (opacity <= 0.0F) return;
        SDL_SetRenderDrawColor(renderer_, toByte(color.red), toByte(color.green), toByte(color.blue),
                               toByte(opacity * color.alpha));
        SDL_RenderFillRect(renderer_, &viewport);
    };
    drawOverlay(style.nightColor, style.nightOpacity);
    drawOverlay(style.fogColor, style.fogOpacity);
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_NONE);
}

void Renderer::setWindowTitle(const std::string& title) const
{
    if (window_ != nullptr) SDL_SetWindowTitle(window_, title.c_str());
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
