#pragma once

namespace wg::engine {

struct ColorRgba final {
    float red { 1.0F };
    float green { 1.0F };
    float blue { 1.0F };
    float alpha { 1.0F };
};

// Effect inputs are intentionally renderer-independent. Gameplay can set these
// values without knowing whether the final renderer is SDL, SDL GPU, or another
// backend.
struct VisualEffectState final {
    float damageFlash { 0.0F };       // 0..1, fades after a hit.
    float frozen { 0.0F };            // 0..1, blue/cold tint.
    float poisoned { 0.0F };          // 0..1, green pulse.
    float invisibility { 0.0F };      // 0..1, alpha reduction.
    float magicalGlow { 0.0F };       // 0..1, emissive halo.
    float waterMotion { 0.0F };       // 0..1, horizontal wave.
    float lavaMotion { 0.0F };        // 0..1, warm pulse and wave.
    float magicDistortion { 0.0F };   // 0..1, oscillating displacement.
    float selectedOutline { 0.0F };   // 0..1, selection contour.
};

struct SpriteVisualStyle final {
    ColorRgba tint {};
    float opacity { 1.0F };
    ColorRgba glowColor {};
    float glowStrength { 0.0F };
    ColorRgba outlineColor {};
    float outlineThickness { 0.0F };
    float offsetX { 0.0F };
    float offsetY { 0.0F };
};

struct SceneVisualStyle final {
    ColorRgba nightColor { 10.0F / 255.0F, 20.0F / 255.0F, 54.0F / 255.0F, 1.0F };
    float nightOpacity { 0.0F };
    ColorRgba fogColor { 148.0F / 255.0F, 174.0F / 255.0F, 190.0F / 255.0F, 1.0F };
    float fogOpacity { 0.0F };
};

class VisualEffects final {
public:
    [[nodiscard]] static SpriteVisualStyle compose(const VisualEffectState& state, float elapsedSeconds) noexcept;
    [[nodiscard]] static SceneVisualStyle composeScene(float nightAmount, float fogAmount) noexcept;
};

} // namespace wg::engine
