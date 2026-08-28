#include "engine/graphics/Camera.hpp"

namespace wg::engine {

void Camera::setViewport(const int width, const int height) noexcept
{
    viewportWidth_ = static_cast<float>(width);
    viewportHeight_ = static_cast<float>(height);
}

void Camera::follow(const float worldX, const float worldY) noexcept
{
    worldX_ = worldX;
    worldY_ = worldY;
}

ScreenPoint Camera::worldToScreen(const float worldX, const float worldY) const noexcept
{
    return {worldX - worldX_ + viewportWidth_ * 0.5F, worldY - worldY_ + viewportHeight_ * 0.5F};
}

bool Camera::isVisible(const float worldX, const float worldY, const float padding) const noexcept
{
    const auto screen = worldToScreen(worldX, worldY);
    return screen.x >= -padding && screen.x <= viewportWidth_ + padding
        && screen.y >= -padding && screen.y <= viewportHeight_ + padding;
}

} // namespace wg::engine
