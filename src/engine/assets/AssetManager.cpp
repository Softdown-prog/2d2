#include "engine/assets/AssetManager.hpp"

#include "engine/graphics/Renderer.hpp"

namespace wg::engine {

std::shared_ptr<Texture> AssetManager::loadTexture(const Renderer& renderer, const std::string& key, const std::string& path)
{
    if (const auto found = textures_.find(key); found != textures_.end()) return found->second;

    auto texture = std::make_shared<Texture>();
    if (!texture->load(renderer, path)) {
        error_ = texture->error();
        return nullptr;
    }
    textures_.emplace(key, texture);
    return texture;
}

std::shared_ptr<Texture> AssetManager::getTexture(const std::string& key) const
{
    if (const auto found = textures_.find(key); found != textures_.end()) return found->second;
    return nullptr;
}

void AssetManager::clear() noexcept
{
    textures_.clear();
}

} // namespace wg::engine
