#include "engine/animation/Animation.hpp"

#include <fstream>
#include <nlohmann/json.hpp>

namespace wg::engine {

std::optional<Direction> directionFromString(const std::string& value)
{
    if (value == "n") return Direction::North;
    if (value == "ne") return Direction::NorthEast;
    if (value == "e") return Direction::East;
    if (value == "se") return Direction::SouthEast;
    if (value == "s") return Direction::South;
    if (value == "sw") return Direction::SouthWest;
    if (value == "w") return Direction::West;
    if (value == "nw") return Direction::NorthWest;
    return std::nullopt;
}

const char* toString(const Direction direction) noexcept
{
    switch (direction) {
    case Direction::North: return "n";
    case Direction::NorthEast: return "ne";
    case Direction::East: return "e";
    case Direction::SouthEast: return "se";
    case Direction::South: return "s";
    case Direction::SouthWest: return "sw";
    case Direction::West: return "w";
    case Direction::NorthWest: return "nw";
    }
    return "s";
}

std::optional<Animation> Animation::fromJson(const nlohmann::json& json, std::string& error)
{
    error.clear();
    try {
        Animation animation;
        animation.character = json.at("character").get<std::string>();
        animation.variant = json.at("variant").get<std::string>();
        animation.name = json.at("animation").get<std::string>();
        const auto direction = directionFromString(json.at("direction").get<std::string>());
        if (!direction) {
            error = "Animation has an unsupported direction";
            return std::nullopt;
        }
        animation.direction = *direction;
        animation.fps = json.at("fps").get<float>();
        animation.loop = json.value("loop", true);
        const auto& canvas = json.at("canvas");
        animation.canvasWidth = canvas.at("width").get<int>();
        animation.canvasHeight = canvas.at("height").get<int>();
        const auto& origin = json.at("origin");
        animation.originX = origin.at("x").get<float>();
        animation.originY = origin.at("y").get<float>();

        for (const auto& frameJson : json.at("frames")) {
            animation.frames.push_back({
                frameJson.at("index").get<int>(),
                frameJson.at("file").get<std::string>(),
                frameJson.value("offset_x", 0.0F),
                frameJson.value("offset_y", 0.0F),
                frameJson.value("scale", 1.0F),
            });
        }
        if (animation.fps <= 0.0F || animation.frames.empty()) {
            error = "Animation requires positive fps and at least one frame";
            return std::nullopt;
        }
        return animation;
    } catch (const nlohmann::json::exception& exception) {
        error = std::string { "Invalid animation JSON: " } + exception.what();
        return std::nullopt;
    }
}

std::optional<Animation> Animation::fromJsonFile(const std::string& path, std::string& error)
{
    std::ifstream file { path };
    if (!file) {
        error = "Could not open animation: " + path;
        return std::nullopt;
    }
    try {
        return fromJson(nlohmann::json::parse(file), error);
    } catch (const nlohmann::json::exception& exception) {
        error = std::string { "Invalid animation file '" } + path + "': " + exception.what();
        return std::nullopt;
    }
}

} // namespace wg::engine
