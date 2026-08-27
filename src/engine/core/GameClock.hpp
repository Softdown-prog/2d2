#pragma once

#include <chrono>

namespace wg::engine {

class GameClock final {
public:
    void reset();
    float tick();

    [[nodiscard]] float deltaTime() const noexcept { return deltaTime_; }
    [[nodiscard]] float elapsedTime() const noexcept { return elapsedTime_; }

private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point previousTime_ {};
    float deltaTime_ { 0.0F };
    float elapsedTime_ { 0.0F };
};

} // namespace wg::engine
