
#pragma once

#include <glm/glm.hpp>
#include <cmath>

#include "particles.hpp"

// ==================================================
// COLLISION INFORMATION
// ==================================================

struct CollisionInfo
{
    glm::vec2 normal;
    float penetration;
};

// ==================================================
// COLLISION DETECTION
// ==================================================

inline bool checkCollision(
    const Particle& a,
    const Particle& b,
    CollisionInfo& info
)
{
    // Calculate distance between particle centers.
    float dx = b.position.x - a.position.x;
    float dy = b.position.y - a.position.y;

    float distanceSquared = dx * dx + dy * dy;

    // Combined radii.
    float radiusSum = a.radius + b.radius;

    // No collision.
    if (distanceSquared >= radiusSum * radiusSum)
        return false;

    float distance = std::sqrt(distanceSquared);

    // Calculate collision normal.
    if (distance > 0.000001f)
    {
        info.normal = glm::vec2(
            dx / distance,
            dy / distance
        );
    }
    else
    {
        // Avoid division by zero.
        info.normal = glm::vec2(1.0f, 0.0f);
    }

    // Calculate penetration depth.
    info.penetration = radiusSum - distance;

    return true;
}

// ==================================================
// POSITIONAL CORRECTION
// ==================================================

inline void resolvePenetration(
    Particle& a,
    Particle& b,
    const CollisionInfo& info
)
{
    float totalmass = a.mass + b.mass;
    float ashare = a.mass/totalmass;
    float bshare = b.mass/totalmass;

    a.position -= info.normal * (info.penetration * bshare);
    b.position += info.normal * (info.penetration * ashare);
}

// ==================================================
// COLLISION RESPONSE
// ==================================================

inline void resolveCollision(
    Particle& a,
    Particle& b,
    const CollisionInfo& info
)
{
    // Coefficient of restitution.
    // 1.0 = perfectly elastic.
    // 0.0 = no relative normal rebound.
    const float restitution = 0.8f;

    // Calculate relative velocity.
    glm::vec2 relativeVelocity =
        b.velocity - a.velocity;

    // Velocity along collision normal.
    float velocityAlongNormal =
        glm::dot(relativeVelocity, info.normal);

    // Already separating: no impulse required.
    if (velocityAlongNormal > 0.0f)
        return;

    float inversemasssum = (1.0f/a.mass)+(1.0f/b.mass);

    // Equal masses, assuming unit mass for both.
    float impulseMagnitude =
        -(1.0f + restitution) * velocityAlongNormal / inversemasssum;

    // Calculate impulse vector.
    glm::vec2 impulse =
        impulseMagnitude * info.normal;

    // Apply impulse.
    a.velocity -= impulse/a.mass;
    b.velocity += impulse/b.mass;
}
