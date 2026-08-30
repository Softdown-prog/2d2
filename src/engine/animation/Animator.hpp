#pragma once

#include "engine/animation/Animation.hpp"

#include <cstddef>

namespace wg::engine {

class Animator final {
public:
    void play(const Animation& animation);
    void pause() noexcept { playing_ = false; }
    void resume() noexcept { if (animation_ != nullptr) playing_ = true; }
    void stop() noexcept;
    void setPlaybackRate(const float rate) noexcept { playbackRate_ = rate > 0.0F ? rate : 1.0F; }
    void update(float deltaTime);

    [[nodiscard]] const AnimationFrame* currentFrame() const noexcept;
    [[nodiscard]] const Animation* currentAnimation() const noexcept { return animation_; }
    [[nodiscard]] bool isPlaying() const noexcept { return playing_; }

private:
    const Animation* animation_ { nullptr };
    std::size_t frameIndex_ { 0 };
    float frameTime_ { 0.0F };
    float playbackRate_ { 1.0F };
    bool playing_ { false };
};

} // namespace wg::engine
