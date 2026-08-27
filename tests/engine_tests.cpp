#include "engine/animation/Animation.hpp"
#include "engine/animation/Animator.hpp"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

int failures = 0;

void expect(const bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

wg::engine::Animation animation(const bool loop)
{
    wg::engine::Animation result;
    result.fps = 2.0F;
    result.loop = loop;
    result.frames = {{1, "one.png", 0.0F, 0.0F, 1.0F}, {2, "two.png", 0.0F, 0.0F, 1.0F}};
    return result;
}

} // namespace

int main()
{
    using namespace wg::engine;
    expect(directionFromString("se") == Direction::SouthEast, "direction se parses");
    expect(!directionFromString("up"), "unsupported direction is rejected");
    expect(std::string { toString(Direction::NorthWest) } == "nw", "direction serializes");

    const nlohmann::json json = {
        {"character", "hero_01"}, {"variant", "mounted"}, {"animation", "ride"},
        {"direction", "se"}, {"fps", 8}, {"loop", true},
        {"canvas", {{"width", 256}, {"height", 256}}},
        {"origin", {{"x", 128}, {"y", 224}}},
        {"frames", {{{"index", 1}, {"file", "hero.png"}, {"offset_x", 0}, {"offset_y", 0}, {"scale", 0.1}}}}
    };
    std::string error;
    const auto parsed = Animation::fromJson(json, error);
    expect(parsed.has_value(), "animation JSON parses: " + error);
    expect(parsed && parsed->direction == Direction::SouthEast, "parsed direction is retained");
    expect(parsed && parsed->frames.size() == 1, "parsed frame is retained");

    auto looping = animation(true);
    Animator animator;
    animator.play(looping);
    animator.update(0.5F);
    expect(animator.currentFrame()->index == 2, "animator advances from elapsed frame time");
    animator.update(0.5F);
    expect(animator.currentFrame()->index == 1, "looping animator returns to first frame");

    auto nonLooping = animation(false);
    animator.play(nonLooping);
    animator.update(1.5F);
    expect(animator.currentFrame()->index == 2, "non-looping animator stays at final frame");
    expect(!animator.isPlaying(), "non-looping animator stops at final frame");

    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
