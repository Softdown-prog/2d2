#include "engine/Engine.hpp"
#include "engine/core/Log.hpp"
#include "engine/graphics/Texture.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_scancode.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <memory>
#include <nlohmann/json.hpp>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

using json = nlohmann::json;

constexpr int chunkColumns = 64;
constexpr int chunkRows = 64;
constexpr float halfTileWidth = 17.0F;
constexpr float halfTileHeight = 9.0F;
constexpr float zoom = 0.55F;

struct Asset final {
    std::shared_ptr<wg::engine::Texture> texture;
    float anchorX { 0.0F };
    float anchorY { 0.0F };
    float scale { 1.0F };
};

struct Object final {
    int column { 0 };
    int row { 0 };
    std::string asset;
};

int cellIndex(const int column, const int row)
{
    return row * chunkColumns + column;
}

class MapEditor final {
public:
    bool initialize()
    {
        const wg::engine::WindowConfig window { "World Game Map Editor", 1280, 720, false, true };
        if (!engine_.initialize(window)) {
            wg::engine::log::error(engine_.error());
            return false;
        }
        editorDataRoot_ = std::filesystem::path { WG_EDITOR_DATA_ROOT };
        if (!loadAssets() || !loadSelectedChunk()) return false;
        wg::engine::log::info("Map editor ready: Ctrl+arrows chunk, PageUp/PageDown region, 1/2/3 terrain, T/R/B/F objects, Ctrl+S save, Esc close");
        return true;
    }

    void run()
    {
        bool running = true;
        while (running) {
            engine_.input().beginFrame();
            engine_.input().processEvents();
            if (engine_.input().quitRequested() || engine_.input().isKeyDown(SDL_SCANCODE_ESCAPE)) break;
            update();
            render();
        }
    }

    void shutdown() noexcept
    {
        assets_.clear();
        engine_.shutdown();
    }

private:
    bool loadAssets()
    {
        try {
            const auto worldPath = std::filesystem::path { WG_PROJECT_ROOT } / "data/world/world.json";
            const auto world = json::parse(std::ifstream { worldPath });
            regionSizeTiles_ = world.at("region_size_tiles").get<int>();
            if (world.at("chunk_size_tiles").get<int>() != chunkColumns) {
                throw std::runtime_error { "Map editor requires 64x64 chunks" };
            }
            for (const auto& region : world.at("regions")) regionIds_.push_back(region.at("id").get<std::string>());
            if (regionIds_.empty()) throw std::runtime_error { "World does not define editor regions" };
            const auto assetRoot = std::filesystem::path { WG_ASSET_ROOT };
            for (const auto& [name, value] : world.at("assets").items()) {
                const auto path = (assetRoot / value.at("file").get<std::string>()).string();
                auto texture = engine_.assets().loadTexture(engine_.renderer(), path, path);
                if (!texture) {
                    wg::engine::log::error(engine_.assets().error());
                    return false;
                }
                const auto& anchor = value.at("anchor");
                assets_.emplace(name, Asset {std::move(texture), anchor.at(0).get<float>(),
                                             anchor.at(1).get<float>(), value.value("scale", 1.0F)});
            }
            loadTerrainCatalog(assetRoot);
            return true;
        } catch (const std::exception& exception) {
            wg::engine::log::error(std::string { "Could not load editor assets: " } + exception.what());
            return false;
        }
    }

    void loadTerrainCatalog(const std::filesystem::path& assetRoot)
    {
        const auto terrainRoot = assetRoot / "terrain";
        for (const auto& entry : std::filesystem::recursive_directory_iterator { terrainRoot }) {
            if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
            const auto metadata = json::parse(std::ifstream { entry.path() });
            if (metadata.value("type", "") != "Tile") continue;

            const auto id = metadata.at("id").get<std::string>();
            const auto category = metadata.at("category").get<std::string>();
            const auto& origin = metadata.at("origin");
            const auto texturePath = entry.path().parent_path() / metadata.at("file").get<std::string>();
            auto texture = engine_.assets().loadTexture(engine_.renderer(), texturePath.string(), texturePath.string());
            if (!texture) throw std::runtime_error { engine_.assets().error() };
            assets_.insert_or_assign(id, Asset {std::move(texture), origin.at("x").get<float>(),
                                                origin.at("y").get<float>(), 0.75F});
            terrainCatalog_[category].push_back(id);
        }
        for (auto& [category, entries] : terrainCatalog_) std::ranges::sort(entries);
        wg::engine::log::info("Terrain catalog loaded: "
            + std::to_string(terrainCatalog_["terrain/grass"].size()) + " grass, "
            + std::to_string(terrainCatalog_["terrain/dirt"].size()) + " dirt, "
            + std::to_string(terrainCatalog_["terrain/path"].size()) + " path, "
            + std::to_string(terrainCatalog_["terrain/transition"].size()) + " transitions");
    }

    bool loadSelectedChunk()
    {
        try {
            chunkPath_ = selectedChunkPath();
            terrain_.assign(chunkColumns * chunkRows, "grass");
            objects_.clear();
            dirty_ = false;
            if (!std::filesystem::exists(chunkPath_)) {
                wg::engine::log::info("Opened new blank chunk: " + chunkPath_.string());
                return true;
            }
            const auto chunk = json::parse(std::ifstream { chunkPath_ });
            const auto fill = chunk.at("ground").at("fill").get<std::string>();
            if (!assets_.contains(fill)) throw std::runtime_error { "Unknown ground asset: " + fill };
            terrain_.assign(chunkColumns * chunkRows, fill);
            for (const auto& layer : chunk.value("overlays", json::array())) {
                const auto asset = layer.at("asset").get<std::string>();
                if (!assets_.contains(asset)) throw std::runtime_error { "Unknown overlay asset: " + asset };
                for (const auto& cell : layer.at("cells")) {
                    const int column = cell.at(0).get<int>();
                    const int row = cell.at(1).get<int>();
                    if (inside(column, row)) terrain_[cellIndex(column, row)] = asset;
                }
            }
            for (const auto& value : chunk.value("objects", json::array())) {
                const auto& cell = value.at("cell");
                const int column = cell.at(0).get<int>();
                const int row = cell.at(1).get<int>();
                const auto asset = value.at("asset").get<std::string>();
                if (inside(column, row) && assets_.contains(asset)) objects_.push_back({column, row, asset});
            }
            wg::engine::log::info("Opened chunk: " + chunkPath_.string());
            return true;
        } catch (const std::exception& exception) {
            wg::engine::log::error(std::string { "Could not load editor chunk: " } + exception.what());
            return false;
        }
    }

    void update()
    {
        const auto& input = engine_.input();
        if (input.isKeyDown(SDL_SCANCODE_1)) terrainBrush_ = "grass";
        if (input.isKeyDown(SDL_SCANCODE_2)) terrainBrush_ = "grass_alt";
        if (input.isKeyDown(SDL_SCANCODE_3)) terrainBrush_ = "path";
        if (input.isKeyDown(SDL_SCANCODE_T)) objectBrush_ = "tree";
        if (input.isKeyDown(SDL_SCANCODE_R)) objectBrush_ = "rock";
        if (input.isKeyDown(SDL_SCANCODE_B)) objectBrush_ = "bush";
        if (input.isKeyDown(SDL_SCANCODE_F)) objectBrush_ = "flowers";
        if (input.isKeyDown(SDL_SCANCODE_X)) objectBrush_.clear();

        const bool controlDown = input.isKeyDown(SDL_SCANCODE_LCTRL);
        const bool saveDown = controlDown && input.isKeyDown(SDL_SCANCODE_S);
        if (saveDown && !saveWasDown_) saveChunk();
        saveWasDown_ = saveDown;
        const bool leftPressed = keyPressed(SDL_SCANCODE_LEFT);
        const bool rightPressed = keyPressed(SDL_SCANCODE_RIGHT);
        const bool upPressed = keyPressed(SDL_SCANCODE_UP);
        const bool downPressed = keyPressed(SDL_SCANCODE_DOWN);
        const bool pageUpPressed = keyPressed(SDL_SCANCODE_PAGEUP);
        const bool pageDownPressed = keyPressed(SDL_SCANCODE_PAGEDOWN);
        if (controlDown && leftPressed) selectChunk(-1, 0, 0);
        if (controlDown && rightPressed) selectChunk(1, 0, 0);
        if (controlDown && upPressed) selectChunk(0, -1, 0);
        if (controlDown && downPressed) selectChunk(0, 1, 0);
        if (pageUpPressed) selectChunk(0, 0, -1);
        if (pageDownPressed) selectChunk(0, 0, 1);

        float mouseX = 0.0F;
        float mouseY = 0.0F;
        const auto buttons = SDL_GetMouseState(&mouseX, &mouseY);
        const auto [column, row] = screenToCell(mouseX, mouseY);
        hoveredColumn_ = column;
        hoveredRow_ = row;
        const bool leftDown = (buttons & SDL_BUTTON_LMASK) != 0;
        if (leftDown && inside(column, row)) {
            if (SDL_GetModState() & SDL_KMOD_SHIFT) paintObject(column, row);
            else {
                terrain_[cellIndex(column, row)] = terrainBrush_;
                dirty_ = true;
            }
        }
    }

    void paintObject(const int column, const int row)
    {
        std::erase_if(objects_, [column, row](const Object& object) {
            return object.column == column && object.row == row;
        });
        if (!objectBrush_.empty()) objects_.push_back({column, row, objectBrush_});
        dirty_ = true;
    }

    void render()
    {
        auto& renderer = engine_.renderer();
        renderer.clear(28, 36, 48);
        std::vector<Object> sorted = objects_;
        std::ranges::sort(sorted, [](const Object& left, const Object& right) {
            return left.column + left.row < right.column + right.row;
        });
        for (int row = 0; row < chunkRows; ++row) {
            for (int column = 0; column < chunkColumns; ++column) {
                drawAsset(terrain_[cellIndex(column, row)], column, row);
            }
        }
        for (const auto& object : sorted) drawAsset(object.asset, object.column, object.row);
        drawSelection();
        renderer.present();
    }

    void drawAsset(const std::string& name, const int column, const int row)
    {
        const auto asset = assets_.find(name);
        if (asset == assets_.end()) return;
        const auto [x, y] = gridToScreen(column, row);
        const auto scale = asset->second.scale * zoom;
        engine_.renderer().draw(*asset->second.texture, x - asset->second.anchorX * scale,
                                y - asset->second.anchorY * scale, scale);
    }

    void drawSelection()
    {
        if (!inside(hoveredColumn_, hoveredRow_)) return;
        const auto [x, y] = gridToScreen(hoveredColumn_, hoveredRow_);
        auto* renderer = engine_.renderer().nativeHandle();
        SDL_SetRenderDrawColor(renderer, 255, 230, 90, SDL_ALPHA_OPAQUE);
        const float width = halfTileWidth * zoom;
        const float height = halfTileHeight * zoom;
        SDL_RenderLine(renderer, x, y - height, x + width, y);
        SDL_RenderLine(renderer, x + width, y, x, y + height);
        SDL_RenderLine(renderer, x, y + height, x - width, y);
        SDL_RenderLine(renderer, x - width, y, x, y - height);
    }

    bool saveChunk()
    {
        try {
            std::filesystem::create_directories(chunkPath_.parent_path());
            json overlays = json::array();
            const auto fill = terrain_.front();
            std::unordered_map<std::string, json> cellsByAsset;
            for (int row = 0; row < chunkRows; ++row) {
                for (int column = 0; column < chunkColumns; ++column) {
                    const auto& terrain = terrain_[cellIndex(column, row)];
                    if (terrain != fill) cellsByAsset[terrain].push_back({column, row});
                }
            }
            for (const auto& [asset, cells] : cellsByAsset) overlays.push_back({{"asset", asset}, {"cells", cells}});
            json objects = json::array();
            for (const auto& object : objects_) objects.push_back({{"asset", object.asset}, {"cell", {object.column, object.row}}});
            const json chunk = {{"format_version", 1}, {"ground", {{"fill", fill}}},
                                {"overlays", overlays}, {"objects", objects}};
            std::ofstream output { chunkPath_ };
            if (!output) throw std::runtime_error { "Could not open chunk file for writing" };
            output << chunk.dump(2) << '\n';
            dirty_ = false;
            wg::engine::log::info("Saved chunk: " + chunkPath_.string());
            return true;
        } catch (const std::exception& exception) {
            wg::engine::log::error(std::string { "Could not save editor chunk: " } + exception.what());
            return false;
        }
    }

    void selectChunk(const int deltaColumn, const int deltaRow, const int deltaRegion)
    {
        const int nextRegion = std::clamp(selectedRegion_ + deltaRegion, 0, static_cast<int>(regionIds_.size()) - 1);
        const int lastChunk = (regionSizeTiles_ - 1) / chunkColumns;
        const int nextColumn = std::clamp(chunkColumn_ + deltaColumn, 0, lastChunk);
        const int nextRow = std::clamp(chunkRow_ + deltaRow, 0, lastChunk);
        if (nextRegion == selectedRegion_ && nextColumn == chunkColumn_ && nextRow == chunkRow_) return;
        if (dirty_ && !saveChunk()) return;
        selectedRegion_ = nextRegion;
        chunkColumn_ = nextColumn;
        chunkRow_ = nextRow;
        loadSelectedChunk();
    }

    [[nodiscard]] std::filesystem::path selectedChunkPath() const
    {
        std::ostringstream fileName;
        fileName << std::setw(3) << std::setfill('0') << chunkColumn_ << '_'
                 << std::setw(3) << std::setfill('0') << chunkRow_ << ".json";
        return editorDataRoot_ / "regions" / regionIds_.at(selectedRegion_) / "chunks" / fileName.str();
    }

    bool keyPressed(const SDL_Scancode key)
    {
        const bool down = engine_.input().isKeyDown(key);
        const bool wasDown = keyWasDown_[key];
        keyWasDown_[key] = down;
        return down && !wasDown;
    }

    [[nodiscard]] std::pair<float, float> gridToScreen(const int column, const int row)
    {
        const float centeredColumn = static_cast<float>(column) - static_cast<float>(chunkColumns - 1) * 0.5F;
        const float centeredRow = static_cast<float>(row) - static_cast<float>(chunkRows - 1) * 0.5F;
        return {static_cast<float>(engine_.renderer().width()) * 0.5F + (centeredColumn - centeredRow) * halfTileWidth * zoom,
                static_cast<float>(engine_.renderer().height()) * 0.5F + (centeredColumn + centeredRow) * halfTileHeight * zoom};
    }

    [[nodiscard]] std::pair<int, int> screenToCell(const float x, const float y)
    {
        const float centeredX = (x - static_cast<float>(engine_.renderer().width()) * 0.5F) / zoom;
        const float centeredY = (y - static_cast<float>(engine_.renderer().height()) * 0.5F) / zoom;
        const float column = (centeredX / halfTileWidth + centeredY / halfTileHeight) * 0.5F
            + static_cast<float>(chunkColumns - 1) * 0.5F;
        const float row = (centeredY / halfTileHeight - centeredX / halfTileWidth) * 0.5F
            + static_cast<float>(chunkRows - 1) * 0.5F;
        return {static_cast<int>(std::round(column)), static_cast<int>(std::round(row))};
    }

    static bool inside(const int column, const int row)
    {
        return column >= 0 && column < chunkColumns && row >= 0 && row < chunkRows;
    }

    wg::engine::Engine engine_;
    std::filesystem::path editorDataRoot_;
    std::filesystem::path chunkPath_;
    std::unordered_map<std::string, Asset> assets_;
    std::unordered_map<std::string, std::vector<std::string>> terrainCatalog_;
    std::vector<std::string> regionIds_;
    std::vector<std::string> terrain_;
    std::vector<Object> objects_;
    std::string terrainBrush_ { "grass_alt" };
    std::string objectBrush_ { "tree" };
    int hoveredColumn_ { -1 };
    int hoveredRow_ { -1 };
    int selectedRegion_ { 0 };
    int chunkColumn_ { 0 };
    int chunkRow_ { 0 };
    int regionSizeTiles_ { 0 };
    bool saveWasDown_ { false };
    bool dirty_ { false };
    std::unordered_map<SDL_Scancode, bool> keyWasDown_;
};

} // namespace

int main()
{
    MapEditor editor;
    if (!editor.initialize()) return 1;
    editor.run();
    editor.shutdown();
    return 0;
}
