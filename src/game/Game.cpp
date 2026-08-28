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

constexpr float onFootSpeed = 220.0F;
constexpr float mountedSpeed = 340.0F;
const std::array directions { engine::Direction::North, engine::Direction::East,
                              engine::Direction::South, engine::Direction::West };

const char* directionName(const engine::Direction direction)
{
    return engine::toString(direction);
}

} // namespace

bool Game::onInitialize(engine::Engine& runtime)
{
    engine_ = &runtime;
    const std::filesystem::path assetRoot { WG_ASSET_ROOT };
    const auto worldPath = (std::filesystem::path { WG_PROJECT_ROOT } / "data/world/world.json").string();
    if (!map_.loadWorld(runtime.renderer(), runtime.assets(), worldPath, assetRoot.string())) {
        engine::log::error(map_.error());
        return false;
    }
    camera_.setViewport(runtime.renderer().width(), runtime.renderer().height());
    camera_.follow(x_, y_);
    map_.updateStreaming(camera_);
    if (!loadAnimationSet("on_foot", onFootAnimations_) || !loadAnimationSet("mounted", mountedAnimations_)) {
        return false;
    }
    if (!selectAnimation(direction_)) return false;

    engine::log::info("Map scene initialized: arrows move, M toggles mounted state");
    return true;
}

bool Game::loadAnimationSet(const std::string& state, AnimationSet& destination)
{
    const std::filesystem::path animationRoot = std::filesystem::path { WG_ASSET_ROOT }
        / "characters/hero_01" / state / (state == "mounted" ? "ride" : "walk");
    for (const auto direction : directions) {
        const auto directory = animationRoot / directionName(direction);
        const auto filename = "hero_01_" + state + "_" + (state == "mounted" ? "ride" : "walk")
            + "_" + directionName(direction) + ".json";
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
    return true;
}

bool Game::selectAnimation(const engine::Direction direction)
{
    const auto& animations = mounted_ ? mountedAnimations_ : onFootAnimations_;
    const auto animation = animations.find(direction);
    if (animation == animations.end()) {
        engine::log::error("No animation for selected direction");
        return false;
    }
    direction_ = direction;
    animator_.play(animation->second);
    return true;
}

void Game::onUpdate(const float deltaTime)
{
    const auto& input = engine_->input();
    const int horizontal = static_cast<int>(input.isKeyDown(SDL_SCANCODE_RIGHT))
        - static_cast<int>(input.isKeyDown(SDL_SCANCODE_LEFT));
    const int vertical = static_cast<int>(input.isKeyDown(SDL_SCANCODE_DOWN))
        - static_cast<int>(input.isKeyDown(SDL_SCANCODE_UP));
    const bool toggleDown = input.isKeyDown(SDL_SCANCODE_M);
    if (toggleDown && !toggleWasDown_) {
        mounted_ = !mounted_;
        if (!selectAnimation(direction_)) return;
    }
    toggleWasDown_ = toggleDown;

    if (horizontal == 0 && vertical == 0) {
        map_.updateStreaming(camera_);
        return;
    }
    const float length = std::sqrt(static_cast<float>(horizontal * horizontal + vertical * vertical));
    const float speed = mounted_ ? mountedSpeed : onFootSpeed;
    x_ += static_cast<float>(horizontal) / length * speed * deltaTime;
    y_ += static_cast<float>(vertical) / length * speed * deltaTime;
    const auto requestedDirection = horizontal > 0 ? engine::Direction::East
        : horizontal < 0 ? engine::Direction::West
        : vertical > 0 ? engine::Direction::South : engine::Direction::North;
    if (requestedDirection != direction_) (void)selectAnimation(requestedDirection);
    animator_.update(deltaTime);
    camera_.follow(x_, y_);
    map_.updateStreaming(camera_);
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
    map_.drawGround(renderer, camera_);
    auto sprites = map_.visibleObjects(camera_);
    if (const auto texture = currentTexture()) {
        const auto* frame = animator_.currentFrame();
        const auto* animation = animator_.currentAnimation();
        if (frame != nullptr && animation != nullptr) {
            sprites.push_back({texture, x_ + frame->offsetX, y_ + frame->offsetY,
                               animation->originX, animation->originY, frame->scale, y_});
        }
    }
    std::ranges::sort(sprites, {}, &engine::WorldSprite::sortY);
    for (const auto& sprite : sprites) engine::TileMap::drawSprite(renderer, camera_, sprite);
}

void Game::onShutdown()
{
    frameTextures_.clear();
    map_.clear();
    engine_ = nullptr;
    engine::log::info("Prototype scene shutdown");
}

} // namespace wg::game
