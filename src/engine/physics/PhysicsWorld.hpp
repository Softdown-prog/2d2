#pragma once

#include <cstddef>
#include <vector>

namespace wg::engine::physics {

struct Vector2 {
    float x { 0.0F };
    float y { 0.0F };
};

// Axis-aligned box in the same projected world units used by Camera and TileMap.
struct Aabb {
    Vector2 center;
    Vector2 halfExtents;

    [[nodiscard]] bool intersects(const Aabb& other) const noexcept;
};

struct KinematicBody {
    Vector2 position;
    Vector2 velocity;
    Vector2 halfExtents {12.0F, 10.0F};

    [[nodiscard]] Aabb bounds() const noexcept { return {position, halfExtents}; }
};

// Top-down physics world. Static colliders are authored by world data later;
// kinematic bodies are moved with a fixed time step and slide on each axis.
class PhysicsWorld final {
public:
    [[nodiscard]] std::size_t addStaticCollider(const Aabb& collider);
    void removeStaticCollider(std::size_t id);
    void move(KinematicBody& body, float fixedDeltaSeconds) const noexcept;
    void clear() noexcept;

    [[nodiscard]] std::size_t colliderCount() const noexcept { return staticColliders_.size(); }

private:
    void resolveHorizontal(KinematicBody& body, float displacement) const noexcept;
    void resolveVertical(KinematicBody& body, float displacement) const noexcept;

    std::vector<Aabb> staticColliders_;
};

} // namespace wg::engine::physics
