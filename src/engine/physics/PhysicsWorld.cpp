#include "engine/physics/PhysicsWorld.hpp"

#include <cmath>

namespace wg::engine::physics {

namespace {

constexpr float contactEpsilon = 0.0001F;

} // namespace

bool Aabb::intersects(const Aabb& other) const noexcept
{
    return std::abs(center.x - other.center.x) + contactEpsilon < halfExtents.x + other.halfExtents.x
        && std::abs(center.y - other.center.y) + contactEpsilon < halfExtents.y + other.halfExtents.y;
}

std::size_t PhysicsWorld::addStaticCollider(const Aabb& collider)
{
    staticColliders_.push_back(collider);
    return staticColliders_.size() - 1;
}

void PhysicsWorld::removeStaticCollider(const std::size_t id)
{
    if (id >= staticColliders_.size()) return;
    staticColliders_.erase(staticColliders_.begin() + static_cast<std::ptrdiff_t>(id));
}

void PhysicsWorld::move(KinematicBody& body, const float fixedDeltaSeconds) const noexcept
{
    if (fixedDeltaSeconds <= 0.0F) return;
    resolveHorizontal(body, body.velocity.x * fixedDeltaSeconds);
    resolveVertical(body, body.velocity.y * fixedDeltaSeconds);
}

void PhysicsWorld::clear() noexcept
{
    staticColliders_.clear();
}

void PhysicsWorld::resolveHorizontal(KinematicBody& body, const float displacement) const noexcept
{
    body.position.x += displacement;
    if (displacement == 0.0F) return;
    for (const auto& collider : staticColliders_) {
        if (!body.bounds().intersects(collider)) continue;
        body.position.x = displacement > 0.0F
            ? collider.center.x - collider.halfExtents.x - body.halfExtents.x
            : collider.center.x + collider.halfExtents.x + body.halfExtents.x;
        body.velocity.x = 0.0F;
    }
}

void PhysicsWorld::resolveVertical(KinematicBody& body, const float displacement) const noexcept
{
    body.position.y += displacement;
    if (displacement == 0.0F) return;
    for (const auto& collider : staticColliders_) {
        if (!body.bounds().intersects(collider)) continue;
        body.position.y = displacement > 0.0F
            ? collider.center.y - collider.halfExtents.y - body.halfExtents.y
            : collider.center.y + collider.halfExtents.y + body.halfExtents.y;
        body.velocity.y = 0.0F;
    }
}

} // namespace wg::engine::physics
