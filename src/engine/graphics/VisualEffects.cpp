#include "engine/graphics/VisualEffects.hpp"

#include <algorithm>
#include <cmath>

namespace wg::engine {

namespace {

constexpr float pi = 3.14159265358979323846F;

float clamp01(const float value) noexcept
{
    return std::clamp(value, 0.0F, 1.0F);
}

float pulse(const float elapsedSeconds, const float frequency) noexcept
{
    return (std::sin(elapsedSeconds * frequency * 2.0F * pi) + 1.0F) * 0.5F;
}

void blendTowards(ColorRgba& current, const ColorRgba target, const float amount) noexcept
{
    const float t = clamp01(amount);
    current.red += (target.red - current.red) * t;
    current.green += (target.green - current.green) * t;
    current.blue += (target.blue - current.blue) * t;
}

} // namespace

SpriteVisualStyle VisualEffects::compose(const VisualEffectState& state, const float elapsedSeconds) noexcept
{
    SpriteVisualStyle style {};

    const float damage = clamp01(state.damageFlash);
    blendTowards(style.tint, {1.0F, 0.15F, 0.15F, 1.0F}, damage);

    const float frozen = clamp01(state.frozen);
    blendTowards(style.tint, {0.38F, 0.72F, 1.0F, 1.0F}, frozen);

    const float poison = clamp01(state.poisoned) * (0.55F + 0.45F * pulse(elapsedSeconds, 1.8F));
    blendTowards(style.tint, {0.43F, 1.0F, 0.33F, 1.0F}, poison);

    style.opacity = 1.0F - clamp01(state.invisibility) * 0.72F;

    const float magic = clamp01(state.magicalGlow);
    const float lava = clamp01(state.lavaMotion);
    style.glowColor = lava > magic ? ColorRgba {1.0F, 0.28F, 0.04F, 1.0F}
                                  : ColorRgba {0.48F, 0.74F, 1.0F, 1.0F};
    style.glowStrength = std::max(magic * (0.6F + 0.4F * pulse(elapsedSeconds, 2.2F)),
                                  lava * (0.5F + 0.5F * pulse(elapsedSeconds, 3.4F)));

    const float water = clamp01(state.waterMotion);
    style.offsetX = std::sin(elapsedSeconds * 2.0F * pi * 1.2F) * water * 1.5F;
    style.offsetX += std::sin(elapsedSeconds * 2.0F * pi * 2.0F) * lava * 0.8F;
    style.offsetY = std::sin(elapsedSeconds * 2.0F * pi * 4.0F) * clamp01(state.magicDistortion) * 1.4F;

    const float outline = clamp01(state.selectedOutline);
    style.outlineColor = {1.0F, 0.86F, 0.16F, outline};
    style.outlineThickness = outline * 2.0F;
    return style;
}

SceneVisualStyle VisualEffects::composeScene(const float nightAmount, const float fogAmount) noexcept
{
    SceneVisualStyle style {};
    style.nightOpacity = clamp01(nightAmount) * 0.62F;
    style.fogOpacity = clamp01(fogAmount) * 0.48F;
    return style;
}

} // namespace wg::engine
