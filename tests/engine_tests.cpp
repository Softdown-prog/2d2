#include "engine/animation/Animation.hpp"
#include "engine/animation/Animator.hpp"
#include "engine/graphics/Camera.hpp"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <unordered_map>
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

    Camera camera;
    camera.setViewport(1280, 720);
    camera.follow(100.0F, 50.0F);
    const auto center = camera.worldToScreen(100.0F, 50.0F);
    expect(center.x == 640.0F && center.y == 360.0F, "camera centers its follow target");
    expect(camera.isVisible(100.0F, 50.0F), "camera accepts its centre as visible");
    expect(!camera.isVisible(-1000.0F, -1000.0F), "camera culls distant world points");

    const auto world = nlohmann::json::parse(std::ifstream { std::string { WG_PROJECT_ROOT } + "/data/world/world.json" });
    expect(world.at("tile_size_meters") == 2, "world keeps a two-metre tile scale");
    expect(world.at("regions").size() == 4, "world declares four regions");
    expect(world.at("chunk_size_tiles") == 64, "world uses 64-tile chunk coordinates");
    const auto editorChunk = nlohmann::json::parse(std::ifstream {
        std::string { WG_PROJECT_ROOT } + "/tools/map_editor/data/regions/region_00/chunks/000_000.json" });
    expect(editorChunk.at("ground").at("fill") == "grass", "editor's starter chunk has a terrain fill");

    std::unordered_map<std::string, int> terrainAssetsByCategory;
    const auto terrainRoot = std::filesystem::path { WG_PROJECT_ROOT } / "assets/terrain";
    for (const auto& entry : std::filesystem::recursive_directory_iterator { terrainRoot }) {
        if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
        const auto metadata = nlohmann::json::parse(std::ifstream { entry.path() });
        if (metadata.value("type", "") == "Tile") ++terrainAssetsByCategory[metadata.at("category").get<std::string>()];
    }
    expect(terrainAssetsByCategory["terrain/grass"] >= 16, "editor catalog finds grass tiles");
    expect(terrainAssetsByCategory["terrain/dirt"] >= 8, "editor catalog finds dirt tiles");
    expect(terrainAssetsByCategory["terrain/path"] >= 22, "editor catalog finds path tiles");
    expect(terrainAssetsByCategory["terrain/transition"] >= 31, "editor catalog finds terrain transitions");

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
