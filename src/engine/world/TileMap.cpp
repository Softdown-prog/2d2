#include "engine/world/TileMap.hpp"

#include "engine/assets/AssetManager.hpp"
#include "engine/graphics/Renderer.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>

namespace wg::engine {

namespace {

using json = nlohmann::json;

std::pair<int, int> cellFromJson(const json& cell)
{
    return {cell.at(0).get<int>(), cell.at(1).get<int>()};
}

} // namespace

bool TileMap::loadWorld(const Renderer& renderer, AssetManager& assets, const std::string& worldPath,
                        const std::string& assetRoot)
{
    clear();
    try {
        const auto world = json::parse(std::ifstream { worldPath });
        const auto& grid = world.at("grid");
        halfTileWidth_ = grid.at("half_tile_width").get<float>();
        halfTileHeight_ = grid.at("half_tile_height").get<float>();
        topDownTileWidth_ = grid.value("top_down_tile_width", 32.0F);
        topDownTileHeight_ = grid.value("top_down_tile_height", 32.0F);
        if (halfTileWidth_ <= 0.0F || halfTileHeight_ <= 0.0F
            || topDownTileWidth_ <= 0.0F || topDownTileHeight_ <= 0.0F) {
            error_ = "World tile dimensions must be positive";
            return false;
        }

        for (const auto& [name, value] : world.at("assets").items()) {
            const auto path = (std::filesystem::path { assetRoot } / value.at("file").get<std::string>()).string();
            auto texture = assets.loadTexture(renderer, path, path);
            if (!texture) {
                error_ = assets.error();
                return false;
            }
            const auto& anchor = value.at("anchor");
            AssetDefinition definition {std::move(texture), anchor.at(0).get<float>(),
                                        anchor.at(1).get<float>(), value.value("scale", 1.0F)};
            if (value.contains("visual_effects")) {
                const auto& effects = value.at("visual_effects");
                definition.visualEffects = {
                    effects.value("damage_flash", 0.0F), effects.value("frozen", 0.0F),
                    effects.value("poisoned", 0.0F), effects.value("invisibility", 0.0F),
                    effects.value("magical_glow", 0.0F), effects.value("water_motion", 0.0F),
                    effects.value("lava_motion", 0.0F), effects.value("magic_distortion", 0.0F),
                    effects.value("selected_outline", 0.0F),
                };
            }
            if (value.contains("collision")) {
                const auto& collision = value.at("collision");
                const auto& offset = collision.at("offset");
                const auto& size = collision.at("size");
                definition.hasCollider = true;
                definition.colliderOffsetX = offset.at(0).get<float>();
                definition.colliderOffsetY = offset.at(1).get<float>();
                definition.colliderWidth = size.at(0).get<float>();
                definition.colliderHeight = size.at(1).get<float>();
                if (definition.colliderWidth <= 0.0F || definition.colliderHeight <= 0.0F) {
                    error_ = "Asset collision dimensions must be positive";
                    return false;
                }
            }
            assetDefinitions_.emplace(name, std::move(definition));
        }

        const auto worldDirectory = std::filesystem::path { worldPath }.parent_path();
        for (const auto& region : world.at("regions")) {
            const auto regionPath = worldDirectory / region.at("path").get<std::string>();
            const auto regionData = json::parse(std::ifstream { regionPath });
            for (const auto& chunk : regionData.value("chunks", json::array())) {
                const auto [originColumn, originRow] = cellFromJson(chunk.at("origin"));
                const auto [columns, rows] = cellFromJson(chunk.at("size"));
                if (columns <= 0 || rows <= 0) {
                    error_ = "Chunk dimensions must be positive";
                    return false;
                }
                chunks_.push_back({(regionPath.parent_path() / chunk.at("path").get<std::string>()).string(),
                                   originColumn, originRow, columns, rows});
            }
        }
        if (chunks_.empty()) {
            error_ = "World has no chunks";
            return false;
        }
        return true;
    } catch (const std::exception& exception) {
        error_ = std::string { "Could not load world '" } + worldPath + "': " + exception.what();
        clear();
        return false;
    }
}

void TileMap::configureCamera(Camera& camera) const noexcept
{
    camera.setProjection(ProjectionMode::TopDown, topDownTileWidth_, topDownTileHeight_);
}

void TileMap::updateStreaming(const Camera& camera)
{
    for (auto& chunk : chunks_) {
        if (!chunk.loaded && isNearCamera(chunk, camera) && !loadChunk(chunk)) return;
    }
}

bool TileMap::loadChunk(ChunkDefinition& chunk)
{
    try {
        const auto data = json::parse(std::ifstream { chunk.path });
        const auto& ground = data.at("ground");
        const auto groundAsset = assetDefinitions_.find(ground.at("fill").get<std::string>());
        if (groundAsset == assetDefinitions_.end()) {
            error_ = "Ground references an unknown asset";
            return false;
        }
        chunk.ground.reserve(static_cast<std::size_t>(chunk.columns * chunk.rows));
        for (int row = 0; row < chunk.rows; ++row) {
            for (int column = 0; column < chunk.columns; ++column) {
                chunk.ground.push_back(makeSprite(groundAsset->second, chunk.originColumn + column,
                                                  chunk.originRow + row));
            }
        }
        for (const auto& layer : data.value("overlays", json::array())) {
            const auto asset = assetDefinitions_.find(layer.at("asset").get<std::string>());
            if (asset == assetDefinitions_.end()) {
                error_ = "Overlay references an unknown asset";
                return false;
            }
            for (const auto& cell : layer.at("cells")) {
                const auto [column, row] = cellFromJson(cell);
                chunk.ground.push_back(makeSprite(asset->second, chunk.originColumn + column,
                                                  chunk.originRow + row));
            }
        }
        for (const auto& object : data.value("objects", json::array())) {
            const auto asset = assetDefinitions_.find(object.at("asset").get<std::string>());
            if (asset == assetDefinitions_.end()) {
                error_ = "Object layer references an unknown asset";
                return false;
            }
            const auto [column, row] = cellFromJson(object.at("cell"));
            const auto sprite = makeSprite(asset->second, chunk.originColumn + column,
                                           chunk.originRow + row);
            chunk.objects.push_back(sprite);
            if (asset->second.hasCollider) {
                staticColliders_.push_back({{sprite.worldX + asset->second.colliderOffsetX,
                                             sprite.worldY + asset->second.colliderOffsetY},
                                            {asset->second.colliderWidth * 0.5F,
                                             asset->second.colliderHeight * 0.5F}});
            }
        }
        chunk.loaded = true;
        return true;
    } catch (const std::exception& exception) {
        error_ = std::string { "Could not load chunk '" } + chunk.path + "': " + exception.what();
        return false;
    }
}

bool TileMap::isNearCamera(const ChunkDefinition& chunk, const Camera& camera) const noexcept
{
    const auto first = gridToWorld(chunk.originColumn, chunk.originRow);
    const auto last = gridToWorld(chunk.originColumn + chunk.columns - 1, chunk.originRow + chunk.rows - 1);
    const float centerX = (first.x + last.x) * 0.5F;
    const float centerY = (first.y + last.y) * 0.5F;
    const float extent = static_cast<float>(std::max(chunk.columns, chunk.rows))
        * std::max(topDownTileWidth_, topDownTileHeight_) * camera.zoom() + 256.0F;
    return camera.isVisible(centerX, centerY, extent);
}

void TileMap::drawGround(const Renderer& renderer, const Camera& camera, const float elapsedSeconds) const
{
    for (const auto& chunk : chunks_) {
        if (!chunk.loaded) continue;
        for (const auto& tile : chunk.ground) drawSprite(renderer, camera, tile, elapsedSeconds);
    }
}

std::vector<WorldSprite> TileMap::visibleObjects(const Camera& camera) const
{
    std::vector<WorldSprite> visible;
    for (const auto& chunk : chunks_) {
        if (!chunk.loaded) continue;
        for (const auto& object : chunk.objects) {
            if (camera.isVisible(object.worldX, object.worldY, 180.0F * object.scale)) visible.push_back(object);
        }
    }
    return visible;
}

void TileMap::drawSprite(const Renderer& renderer, const Camera& camera, const WorldSprite& sprite,
                         const float elapsedSeconds)
{
    if (!sprite.texture || !camera.isVisible(sprite.worldX, sprite.worldY, 180.0F * sprite.scale)) return;
    const auto screen = camera.worldToScreen(sprite.worldX, sprite.worldY);
    const float scale = sprite.scale * camera.zoom();
    renderer.draw(*sprite.texture, screen.x + sprite.screenOffsetX * camera.zoom() - sprite.anchorX * scale,
                  screen.y + sprite.screenOffsetY * camera.zoom() - sprite.anchorY * scale, scale,
                  VisualEffects::compose(sprite.visualEffects, elapsedSeconds));
}

void TileMap::clear() noexcept
{
    chunks_.clear();
    assetDefinitions_.clear();
    staticColliders_.clear();
    error_.clear();
}

ScreenPoint TileMap::gridToWorld(const int column, const int row) const noexcept
{
    return {static_cast<float>(column), static_cast<float>(row)};
}

WorldSprite TileMap::makeSprite(const AssetDefinition& asset, const int column, const int row) const
{
    const auto world = gridToWorld(column, row);
    return {asset.texture, world.x, world.y, asset.anchorX, asset.anchorY, asset.scale,
            world.y, asset.visualEffects};
}

} // namespace wg::engine
