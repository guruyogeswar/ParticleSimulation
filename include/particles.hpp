#pragma once

#include <glm/glm.hpp>

struct Particle
{
    int particleID;
    float density;
    float radius;
    float mass;

    glm::vec2 position;
    glm::vec2 velocity;
    glm::vec2 acceleration;
};
