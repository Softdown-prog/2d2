#include "engine/graphics/Camera.hpp"

#include <algorithm>

namespace wg::engine {

void Camera::setViewport(const int width, const int height) noexcept
{
    viewportWidth_ = static_cast<float>(width);
    viewportHeight_ = static_cast<float>(height);
}

void Camera::setProjection(const ProjectionMode mode, const float halfTileWidth, const float halfTileHeight) noexcept
{
    projectionMode_ = mode;
    horizontalScale_ = std::max(halfTileWidth, 1.0F);
    verticalScale_ = std::max(halfTileHeight, 1.0F);
}

void Camera::setZoom(const float zoom) noexcept
{
    zoom_ = std::clamp(zoom, 0.35F, 3.0F);
}

void Camera::follow(const float worldX, const float worldY) noexcept
{
    worldX_ = worldX;
    worldY_ = worldY;
}

ScreenPoint Camera::worldToScreen(const float worldX, const float worldY) const noexcept
{
    const float localX = worldX - worldX_;
    const float localY = worldY - worldY_;
    if (projectionMode_ == ProjectionMode::TopDown) {
        return {localX * horizontalScale_ * zoom_ + viewportWidth_ * 0.5F,
                localY * verticalScale_ * zoom_ + viewportHeight_ * 0.5F};
    }
    if (projectionMode_ == ProjectionMode::Oblique) {
        return {(localX + localY * 0.5F) * horizontalScale_ * 2.0F * zoom_ + viewportWidth_ * 0.5F,
                localY * verticalScale_ * 2.0F * zoom_ + viewportHeight_ * 0.5F};
    }
    return {(localX - localY) * horizontalScale_ * zoom_ + viewportWidth_ * 0.5F,
            (localX + localY) * verticalScale_ * zoom_ + viewportHeight_ * 0.5F};
}

ScreenPoint Camera::screenToWorld(const float screenX, const float screenY) const noexcept
{
    const float localX = (screenX - viewportWidth_ * 0.5F) / zoom_;
    const float localY = (screenY - viewportHeight_ * 0.5F) / zoom_;
    if (projectionMode_ == ProjectionMode::TopDown) {
        return {worldX_ + localX / horizontalScale_, worldY_ + localY / verticalScale_};
    }
    if (projectionMode_ == ProjectionMode::Oblique) {
        const float worldY = localY / (verticalScale_ * 2.0F);
        return {worldX_ + localX / (horizontalScale_ * 2.0F) - worldY * 0.5F, worldY_ + worldY};
    }
    const float horizontal = localX / horizontalScale_;
    const float vertical = localY / verticalScale_;
    return {worldX_ + (horizontal + vertical) * 0.5F, worldY_ + (vertical - horizontal) * 0.5F};
}

bool Camera::isVisible(const float worldX, const float worldY, const float padding) const noexcept
{
    const auto screen = worldToScreen(worldX, worldY);
    return screen.x >= -padding && screen.x <= viewportWidth_ + padding
        && screen.y >= -padding && screen.y <= viewportHeight_ + padding;
}

} // namespace wg::engine
