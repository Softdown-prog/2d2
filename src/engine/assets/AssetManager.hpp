#pragma once

#include "engine/graphics/Texture.hpp"

#include <memory>
#include <string>
#include <unordered_map>

namespace wg::engine {

class Renderer;

class AssetManager final {
public:
    [[nodiscard]] std::shared_ptr<Texture> loadTexture(const Renderer& renderer, const std::string& key, const std::string& path);
    [[nodiscard]] std::shared_ptr<Texture> getTexture(const std::string& key) const;
    void clear() noexcept;
    [[nodiscard]] const std::string& error() const noexcept { return error_; }

private:
    std::unordered_map<std::string, std::shared_ptr<Texture>> textures_;
    std::string error_;
};

} // namespace wg::engine
