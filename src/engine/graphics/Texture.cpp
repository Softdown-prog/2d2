#include "engine/graphics/Texture.hpp"

#include "engine/graphics/Renderer.hpp"

#include <SDL3_image/SDL_image.h>
#include <utility>

namespace wg::engine {

Texture::~Texture()
{
    reset();
}

Texture::Texture(Texture&& other) noexcept
    : texture_(std::exchange(other.texture_, nullptr)), width_(std::exchange(other.width_, 0)),
      height_(std::exchange(other.height_, 0)), error_(std::move(other.error_))
{
}

Texture& Texture::operator=(Texture&& other) noexcept
{
    if (this != &other) {
        reset();
        texture_ = std::exchange(other.texture_, nullptr);
        width_ = std::exchange(other.width_, 0);
        height_ = std::exchange(other.height_, 0);
        error_ = std::move(other.error_);
    }
    return *this;
}

bool Texture::load(const Renderer& renderer, const std::string& path)
{
    reset();
    error_.clear();
    texture_ = IMG_LoadTexture(renderer.nativeHandle(), path.c_str());
    if (texture_ == nullptr) {
        error_ = "Failed to load texture '" + path + "': " + SDL_GetError();
        return false;
    }
    float textureWidth = 0.0F;
    float textureHeight = 0.0F;
    if (!SDL_GetTextureSize(texture_, &textureWidth, &textureHeight)) {
        error_ = "Loaded texture has no readable dimensions: " + path;
        reset();
        return false;
    }
    width_ = static_cast<int>(textureWidth);
    height_ = static_cast<int>(textureHeight);
    return true;
}

void Texture::reset() noexcept
{
    if (texture_ != nullptr) SDL_DestroyTexture(texture_);
    texture_ = nullptr;
    width_ = 0;
    height_ = 0;
}

} // namespace wg::engine
