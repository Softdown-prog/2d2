#pragma once

#include "engine/graphics/Camera.hpp"
#include "engine/graphics/VisualEffects.hpp"
#include "engine/physics/PhysicsWorld.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace wg::engine {

class AssetManager;
class Renderer;
class Texture;

struct WorldSprite {
    std::shared_ptr<Texture> texture;
    float worldX { 0.0F };
    float worldY { 0.0F };
    float anchorX { 0.0F };
    float anchorY { 0.0F };
    float scale { 1.0F };
    float sortY { 0.0F };
    VisualEffectState visualEffects {};
    float screenOffsetX { 0.0F };
    float screenOffsetY { 0.0F };
};

class TileMap final {
public:
    [[nodiscard]] bool loadWorld(const Renderer& renderer, AssetManager& assets, const std::string& worldPath,
                                 const std::string& assetRoot);
    void configureCamera(Camera& camera) const noexcept;
    void updateStreaming(const Camera& camera);
    void drawGround(const Renderer& renderer, const Camera& camera, float elapsedSeconds) const;
    [[nodiscard]] std::vector<WorldSprite> visibleObjects(const Camera& camera) const;
    [[nodiscard]] const std::vector<physics::Aabb>& staticColliders() const noexcept { return staticColliders_; }
    static void drawSprite(const Renderer& renderer, const Camera& camera, const WorldSprite& sprite,
                           float elapsedSeconds);
    void clear() noexcept;
    [[nodiscard]] const std::string& error() const noexcept { return error_; }

private:
    struct AssetDefinition {
        std::shared_ptr<Texture> texture;
        float anchorX { 128.0F };
        float anchorY { 128.0F };
        float scale { 1.0F };
        bool hasCollider { false };
        float colliderOffsetX { 0.0F };
        float colliderOffsetY { 0.0F };
        float colliderWidth { 0.0F };
        float colliderHeight { 0.0F };
        VisualEffectState visualEffects {};
    };

    struct ChunkDefinition {
        std::string path;
        int originColumn { 0 };
        int originRow { 0 };
        int columns { 0 };
        int rows { 0 };
        bool loaded { false };
        std::vector<WorldSprite> ground;
        std::vector<WorldSprite> objects;
    };

    [[nodiscard]] bool loadChunk(ChunkDefinition& chunk);
    [[nodiscard]] bool isNearCamera(const ChunkDefinition& chunk, const Camera& camera) const noexcept;
    [[nodiscard]] ScreenPoint gridToWorld(int column, int row) const noexcept;
    [[nodiscard]] WorldSprite makeSprite(const AssetDefinition& asset, int column, int row) const;

    float halfTileWidth_ { 32.0F };
    float halfTileHeight_ { 16.0F };
    float topDownTileWidth_ { 32.0F };
    float topDownTileHeight_ { 32.0F };
    std::unordered_map<std::string, AssetDefinition> assetDefinitions_;
    std::vector<ChunkDefinition> chunks_;
    std::vector<physics::Aabb> staticColliders_;
    std::string error_;
};

} // namespace wg::engine
