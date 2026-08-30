#pragma once

namespace wg::engine {

struct ScreenPoint {
    float x { 0.0F };
    float y { 0.0F };
};

enum class ProjectionMode { TopDown, Axonometric, Oblique };

class Camera final {
public:
    void setViewport(int width, int height) noexcept;
    void setProjection(ProjectionMode mode, float halfTileWidth, float halfTileHeight) noexcept;
    void setZoom(float zoom) noexcept;
    void follow(float worldX, float worldY) noexcept;

    [[nodiscard]] ScreenPoint worldToScreen(float worldX, float worldY) const noexcept;
    [[nodiscard]] ScreenPoint screenToWorld(float screenX, float screenY) const noexcept;
    [[nodiscard]] bool isVisible(float worldX, float worldY, float padding = 0.0F) const noexcept;
    [[nodiscard]] float zoom() const noexcept { return zoom_; }
    [[nodiscard]] ProjectionMode projectionMode() const noexcept { return projectionMode_; }

private:
    float worldX_ { 0.0F };
    float worldY_ { 0.0F };
    float viewportWidth_ { 1280.0F };
    float viewportHeight_ { 720.0F };
    float horizontalScale_ { 32.0F };
    float verticalScale_ { 32.0F };
    float zoom_ { 1.0F };
    ProjectionMode projectionMode_ { ProjectionMode::TopDown };
};

} // namespace wg::engine
