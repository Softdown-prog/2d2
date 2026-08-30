#pragma once

#include "engine/core/Application.hpp"

#include "engine/animation/Animator.hpp"
#include "engine/graphics/Camera.hpp"
#include "engine/graphics/VisualEffects.hpp"
#include "engine/physics/PhysicsWorld.hpp"
#include "engine/world/TileMap.hpp"
#include "game/rpg/Rpg.hpp"
#include "game/scripting/ScriptRuntime.hpp"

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
    enum class MovementState { Idle, Walk, Run };

    [[nodiscard]] bool loadAnimationSet(const std::string& state, AnimationSet& destination);
    void synchronizeMapColliders();
    [[nodiscard]] const engine::Animation* animationFor(engine::Direction direction) const;
    [[nodiscard]] bool selectAnimation(engine::Direction direction);
    [[nodiscard]] std::shared_ptr<engine::Texture> currentTexture() const;

    engine::Engine* engine_ { nullptr };
    engine::TileMap map_;
    engine::Camera camera_;
    engine::physics::PhysicsWorld physics_;
    engine::physics::KinematicBody heroBody_;
    scripting::ScriptRuntime scripts_;
    rpg::RpgSystems rpgSystems_;
    rpg::Character hero_ { 1 };
    AnimationSet onFootAnimations_;
    AnimationSet mountedAnimations_;
    std::unordered_map<std::string, std::shared_ptr<engine::Texture>> frameTextures_;
    engine::Animator animator_;
    engine::Direction direction_ { engine::Direction::South };
    MovementState movementState_ { MovementState::Idle };
    float physicsAccumulator_ { 0.0F };
    float visualElapsedSeconds_ { 0.0F };
    std::size_t synchronizedMapColliderCount_ { 0 };
    engine::VisualEffectState heroVisualEffects_ {0.0F, 0.0F, 0.0F, 0.0F, 0.0F,
                                                   0.0F, 0.0F, 0.0F, 1.0F};
    float nightAmount_ { 0.0F };
    float fogAmount_ { 0.0F };
    bool mounted_ { false };
    bool toggleWasDown_ { false };
};

} // namespace wg::game
