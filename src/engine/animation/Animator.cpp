#include "engine/animation/Animator.hpp"

namespace wg::engine {

void Animator::play(const Animation& animation)
{
    animation_ = &animation;
    frameIndex_ = 0;
    frameTime_ = 0.0F;
    playing_ = !animation.frames.empty();
}

void Animator::stop() noexcept
{
    animation_ = nullptr;
    frameIndex_ = 0;
    frameTime_ = 0.0F;
    playing_ = false;
}

void Animator::update(const float deltaTime)
{
    if (!playing_ || animation_ == nullptr || deltaTime <= 0.0F) return;

    const float duration = 1.0F / (animation_->fps * playbackRate_);
    frameTime_ += deltaTime;
    while (frameTime_ >= duration && playing_) {
        frameTime_ -= duration;
        if (frameIndex_ + 1 < animation_->frames.size()) {
            ++frameIndex_;
        } else if (animation_->loop) {
            frameIndex_ = 0;
        } else {
            playing_ = false;
        }
    }
}

const AnimationFrame* Animator::currentFrame() const noexcept
{
    if (animation_ == nullptr || animation_->frames.empty()) return nullptr;
    return &animation_->frames[frameIndex_];
}

} // namespace wg::engine
