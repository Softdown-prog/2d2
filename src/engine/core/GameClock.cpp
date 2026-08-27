#include "engine/core/GameClock.hpp"

namespace wg::engine {

void GameClock::reset()
{
    previousTime_ = Clock::now();
    deltaTime_ = 0.0F;
    elapsedTime_ = 0.0F;
}

float GameClock::tick()
{
    const auto now = Clock::now();
    deltaTime_ = std::chrono::duration<float>(now - previousTime_).count();
    previousTime_ = now;
    elapsedTime_ += deltaTime_;
    return deltaTime_;
}

} // namespace wg::engine
