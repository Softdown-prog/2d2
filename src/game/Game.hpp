#pragma once

#include "engine/core/Application.hpp"

#include "engine/animation/Animator.hpp"
#include "engine/graphics/Camera.hpp"
#include "engine/world/TileMap.hpp"

#include <map>
#include <memory>
#include <string>
#include <unordered_map>

namespace wg::game {

class Game final : public engine::IApplicationLayer {
public:
    bool onInitialize(engine::Engine& engine) override;
    void onUpdate(float deltaTime) override;
    void onRender(engine::Renderer& renderer) override;
    void onShutdown() override;

private:
    using AnimationSet = std::map<engine::Direction, engine::Animation>;

    [[nodiscard]] bool loadAnimationSet(const std::string& state, AnimationSet& destination);
    [[nodiscard]] bool selectAnimation(engine::Direction direction);
    [[nodiscard]] std::shared_ptr<engine::Texture> currentTexture() const;

    engine::Engine* engine_ { nullptr };
    engine::TileMap map_;
    engine::Camera camera_;
    AnimationSet onFootAnimations_;
    AnimationSet mountedAnimations_;
    std::unordered_map<std::string, std::shared_ptr<engine::Texture>> frameTextures_;
    engine::Animator animator_;
    engine::Direction direction_ { engine::Direction::South };
    float x_ { 0.0F };
    float y_ { 0.0F };
    bool mounted_ { false };
    bool toggleWasDown_ { false };
};

} // namespace wg::game
