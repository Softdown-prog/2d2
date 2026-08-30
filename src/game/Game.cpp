#include "game/Game.hpp"

#include "engine/animation/Animation.hpp"
#include "engine/core/Log.hpp"

#include <SDL3/SDL_scancode.h>

#include <array>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <utility>

namespace wg::game {

namespace {

constexpr float onFootWalkSpeed = 4.5F;
constexpr float onFootRunSpeed = 6.5F;
constexpr float mountedWalkSpeed = 7.0F;
constexpr float mountedRunSpeed = 9.0F;
constexpr float runAnimationRate = 1.45F;
constexpr float physicsStepSeconds = 1.0F / 60.0F;
constexpr float maximumPhysicsFrameSeconds = 0.25F;
const std::array directions { engine::Direction::North, engine::Direction::NorthEast,
                              engine::Direction::East, engine::Direction::SouthEast,
                              engine::Direction::South, engine::Direction::SouthWest,
                              engine::Direction::West, engine::Direction::NorthWest };

const char* directionName(const engine::Direction direction)
{
    return engine::toString(direction);
}

engine::Direction directionFromInput(const int horizontal, const int vertical)
{
    if (horizontal > 0 && vertical < 0) return engine::Direction::NorthEast;
    if (horizontal > 0 && vertical > 0) return engine::Direction::SouthEast;
    if (horizontal < 0 && vertical > 0) return engine::Direction::SouthWest;
    if (horizontal < 0 && vertical < 0) return engine::Direction::NorthWest;
    if (horizontal > 0) return engine::Direction::East;
    if (horizontal < 0) return engine::Direction::West;
    return vertical > 0 ? engine::Direction::South : engine::Direction::North;
}

std::array<engine::Direction, 2> fallbackDirections(const engine::Direction direction)
{
    using engine::Direction;
    switch (direction) {
    case Direction::NorthEast: return {Direction::North, Direction::East};
    case Direction::SouthEast: return {Direction::South, Direction::East};
    case Direction::SouthWest: return {Direction::South, Direction::West};
    case Direction::NorthWest: return {Direction::North, Direction::West};
    default: return {Direction::South, Direction::South};
    }
}

engine::physics::Vector2 worldDirectionFromScreenInput(const int horizontal, const int vertical)
{
    const float worldX = static_cast<float>(horizontal);
    const float worldY = static_cast<float>(vertical);
    const float length = std::sqrt(worldX * worldX + worldY * worldY);
    return length > 0.0F ? engine::physics::Vector2 {worldX / length, worldY / length}
                         : engine::physics::Vector2 {};
}

} // namespace

bool Game::onInitialize(engine::Engine& runtime)
{
    engine_ = &runtime;
    const std::filesystem::path assetRoot { WG_ASSET_ROOT };
    const auto scriptPath = std::filesystem::path { WG_PROJECT_ROOT } / "data/scripts/hero_01.lua";
    if (!scripts_.initialize() || !scripts_.loadFile(scriptPath)) {
        engine::log::error(scripts_.error());
        return false;
    }
    const auto stats = scripts_.createCharacterStats("create_hero_01_stats");
    if (!stats) {
        engine::log::error(scripts_.error());
        return false;
    }
    hero_.attributes().setBase(rpg::Attribute::MaximumHp, static_cast<float>(stats->maximumHp));
    hero_.attributes().setBase(rpg::Attribute::MaximumMana, static_cast<float>(stats->maximumMana));
    hero_.attributes().setBase(rpg::Attribute::Attack, static_cast<float>(stats->attack));
    hero_.attributes().setBase(rpg::Attribute::Defense, static_cast<float>(stats->defense));
    hero_.attributes().setBase(rpg::Attribute::MagicPower, static_cast<float>(stats->magicPower));
    hero_.attributes().setBase(rpg::Attribute::MagicDefense, static_cast<float>(stats->magicDefense));
    hero_.resources() = {static_cast<float>(stats->hp), static_cast<float>(stats->mana)};
    hero_.clampResources();
    const auto worldPath = (std::filesystem::path { WG_PROJECT_ROOT } / "data/world/world.json").string();
    if (!map_.loadWorld(runtime.renderer(), runtime.assets(), worldPath, assetRoot.string())) {
        engine::log::error(map_.error());
        return false;
    }
    map_.configureCamera(camera_);
    camera_.setViewport(runtime.renderer().width(), runtime.renderer().height());
    heroBody_.position = {0.0F, 0.0F};
    heroBody_.velocity = {0.0F, 0.0F};
    heroBody_.halfExtents = {0.35F, 0.35F};
    physicsAccumulator_ = 0.0F;
    synchronizedMapColliderCount_ = 0;
    camera_.follow(heroBody_.position.x, heroBody_.position.y);
    map_.updateStreaming(camera_);
    synchronizeMapColliders();
    if (!loadAnimationSet("on_foot", onFootAnimations_) || !loadAnimationSet("mounted", mountedAnimations_)) {
        return false;
    }
    if (!selectAnimation(direction_)) return false;

    engine::log::info("RPG hero initialized from Lua: HP " + std::to_string(static_cast<int>(hero_.resources().hp)) + "/"
                      + std::to_string(static_cast<int>(hero_.attributes().effective(rpg::Attribute::MaximumHp)))
                      + ", mana " + std::to_string(static_cast<int>(hero_.resources().mana)) + "/"
                      + std::to_string(static_cast<int>(hero_.attributes().effective(rpg::Attribute::MaximumMana))));
    engine::log::info("Map scene initialized: arrows move, Shift runs, M toggles mounted state, Q/E zoom camera");
    return true;
}

bool Game::loadAnimationSet(const std::string& state, AnimationSet& destination)
{
    destination.clear();
    const std::filesystem::path animationRoot = std::filesystem::path { WG_ASSET_ROOT }
        / "characters/hero_01" / state / (state == "mounted" ? "ride" : "walk");
    for (const auto direction : directions) {
        const auto directory = animationRoot / directionName(direction);
        const auto filename = "hero_01_" + state + "_" + (state == "mounted" ? "ride" : "walk")
            + "_" + directionName(direction) + ".json";
        if (!std::filesystem::exists(directory / filename)) continue;
        std::string error;
        auto animation = engine::Animation::fromJsonFile((directory / filename).string(), error);
        if (!animation) {
            engine::log::error(error);
            return false;
        }
        for (const auto& frame : animation->frames) {
            const auto texturePath = (directory / frame.file).string();
            auto texture = engine_->assets().loadTexture(engine_->renderer(), texturePath, texturePath);
            if (!texture) {
                engine::log::error(engine_->assets().error());
                return false;
            }
            frameTextures_[frame.file] = std::move(texture);
        }
        destination.emplace(direction, std::move(*animation));
    }
    if (!destination.empty()) return true;
    engine::log::error("No usable animations found under: " + animationRoot.string());
    return false;
}

void Game::synchronizeMapColliders()
{
    const auto& colliders = map_.staticColliders();
    while (synchronizedMapColliderCount_ < colliders.size()) {
        static_cast<void>(physics_.addStaticCollider(colliders[synchronizedMapColliderCount_]));
        ++synchronizedMapColliderCount_;
    }
}

const engine::Animation* Game::animationFor(const engine::Direction direction) const
{
    const auto& animations = mounted_ ? mountedAnimations_ : onFootAnimations_;
    if (const auto direct = animations.find(direction); direct != animations.end()) return &direct->second;
    for (const auto fallback : fallbackDirections(direction)) {
        if (const auto candidate = animations.find(fallback); candidate != animations.end()) return &candidate->second;
    }
    if (const auto south = animations.find(engine::Direction::South); south != animations.end()) return &south->second;
    return animations.empty() ? nullptr : &animations.begin()->second;
}

bool Game::selectAnimation(const engine::Direction direction)
{
    const auto* animation = animationFor(direction);
    if (animation == nullptr) {
        engine::log::error("No animation for selected direction");
        return false;
    }
    direction_ = direction;
    animator_.play(*animation);
    animator_.setPlaybackRate(movementState_ == MovementState::Run ? runAnimationRate : 1.0F);
    if (movementState_ == MovementState::Idle) animator_.pause();
    return true;
}

void Game::onUpdate(const float deltaTime)
{
    visualElapsedSeconds_ += std::max(deltaTime, 0.0F);
    rpgSystems_.conditions.tick(hero_, deltaTime);
    const auto& input = engine_->input();
    const float zoomDirection = static_cast<float>(input.isKeyDown(SDL_SCANCODE_E))
        - static_cast<float>(input.isKeyDown(SDL_SCANCODE_Q));
    if (zoomDirection != 0.0F) camera_.setZoom(camera_.zoom() + zoomDirection * deltaTime);
    const int horizontal = static_cast<int>(input.isKeyDown(SDL_SCANCODE_RIGHT))
        - static_cast<int>(input.isKeyDown(SDL_SCANCODE_LEFT));
    const int vertical = static_cast<int>(input.isKeyDown(SDL_SCANCODE_DOWN))
        - static_cast<int>(input.isKeyDown(SDL_SCANCODE_UP));
    const bool isMoving = horizontal != 0 || vertical != 0;
    const bool isRunning = input.isKeyDown(SDL_SCANCODE_LSHIFT) || input.isKeyDown(SDL_SCANCODE_RSHIFT);
    const bool toggleDown = input.isKeyDown(SDL_SCANCODE_M);
    bool mountChanged = false;
    if (toggleDown && !toggleWasDown_) {
        mounted_ = !mounted_;
        mountChanged = true;
    }
    toggleWasDown_ = toggleDown;

    const auto requestedState = !isMoving ? MovementState::Idle
        : isRunning ? MovementState::Run : MovementState::Walk;
    const auto requestedDirection = isMoving ? directionFromInput(horizontal, vertical) : direction_;
    if (mountChanged || requestedState != movementState_ || requestedDirection != direction_) {
        movementState_ = requestedState;
        if (!selectAnimation(requestedDirection)) return;
    }

    if (!isMoving) {
        heroBody_.velocity = {0.0F, 0.0F};
        map_.updateStreaming(camera_);
        synchronizeMapColliders();
        return;
    }
    const float speed = mounted_ ? (isRunning ? mountedRunSpeed : mountedWalkSpeed)
                                 : (isRunning ? onFootRunSpeed : onFootWalkSpeed);
    const auto movementDirection = worldDirectionFromScreenInput(horizontal, vertical);
    heroBody_.velocity = {movementDirection.x * speed, movementDirection.y * speed};
    physicsAccumulator_ += std::min(deltaTime, maximumPhysicsFrameSeconds);
    map_.updateStreaming(camera_);
    synchronizeMapColliders();
    while (physicsAccumulator_ >= physicsStepSeconds) {
        physics_.move(heroBody_, physicsStepSeconds);
        physicsAccumulator_ -= physicsStepSeconds;
    }
    animator_.update(deltaTime);
    camera_.follow(heroBody_.position.x, heroBody_.position.y);
    map_.updateStreaming(camera_);
    synchronizeMapColliders();
}

std::shared_ptr<engine::Texture> Game::currentTexture() const
{
    const auto* frame = animator_.currentFrame();
    if (frame == nullptr) return nullptr;
    const auto texture = frameTextures_.find(frame->file);
    return texture == frameTextures_.end() ? nullptr : texture->second;
}

void Game::onRender(engine::Renderer& renderer)
{
    camera_.setViewport(renderer.width(), renderer.height());
    map_.drawGround(renderer, camera_, visualElapsedSeconds_);
    auto sprites = map_.visibleObjects(camera_);
    if (const auto texture = currentTexture()) {
        const auto* frame = animator_.currentFrame();
        const auto* animation = animator_.currentAnimation();
        if (frame != nullptr && animation != nullptr) {
            sprites.push_back({texture, heroBody_.position.x, heroBody_.position.y,
                               animation->originX, animation->originY, frame->scale,
                               heroBody_.position.y, heroVisualEffects_,
                               frame->offsetX, frame->offsetY});
        }
    }
    std::ranges::sort(sprites, {}, &engine::WorldSprite::sortY);
    for (const auto& sprite : sprites) engine::TileMap::drawSprite(renderer, camera_, sprite,
                                                                     visualElapsedSeconds_);
    renderer.drawSceneOverlays(engine::VisualEffects::composeScene(nightAmount_, fogAmount_));
}

void Game::onShutdown()
{
    frameTextures_.clear();
    map_.clear();
    physics_.clear();
    synchronizedMapColliderCount_ = 0;
    scripts_.shutdown();
    engine_ = nullptr;
    engine::log::info("Prototype scene shutdown");
}

} // namespace wg::game
