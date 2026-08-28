#pragma once

namespace wg::engine {

struct ScreenPoint {
    float x { 0.0F };
    float y { 0.0F };
};

class Camera final {
public:
    void setViewport(int width, int height) noexcept;
    void follow(float worldX, float worldY) noexcept;

    [[nodiscard]] ScreenPoint worldToScreen(float worldX, float worldY) const noexcept;
    [[nodiscard]] bool isVisible(float worldX, float worldY, float padding = 0.0F) const noexcept;

private:
    float worldX_ { 0.0F };
    float worldY_ { 0.0F };
    float viewportWidth_ { 1280.0F };
    float viewportHeight_ { 720.0F };
};

} // namespace wg::engine
