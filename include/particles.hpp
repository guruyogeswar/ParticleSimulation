#pragma once

#include <glm/glm.hpp>

struct Particle
{
    int particleID;

    float particleMass;
    float density;
    float radius;

    glm::vec2 position;
    glm::vec2 velocity;
    glm::vec2 acceleration;
};
