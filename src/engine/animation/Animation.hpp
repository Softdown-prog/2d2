#pragma once

#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

namespace wg::engine {

enum class Direction { North, NorthEast, East, SouthEast, South, SouthWest, West, NorthWest };

[[nodiscard]] std::optional<Direction> directionFromString(const std::string& value);
[[nodiscard]] const char* toString(Direction direction) noexcept;

struct AnimationFrame {
    int index { 0 };
    std::string file;
    float offsetX { 0.0F };
    float offsetY { 0.0F };
    float scale { 1.0F };
};

struct Animation {
    std::string character;
    std::string variant;
    std::string name;
    Direction direction { Direction::South };
    float fps { 1.0F };
    bool loop { true };
    int canvasWidth { 0 };
    int canvasHeight { 0 };
    float originX { 0.0F };
    float originY { 0.0F };
    std::vector<AnimationFrame> frames;

    [[nodiscard]] static std::optional<Animation> fromJson(const nlohmann::json& json, std::string& error);
    [[nodiscard]] static std::optional<Animation> fromJsonFile(const std::string& path, std::string& error);
};

} // namespace wg::engine
