#pragma once

#include <glm/glm.hpp>

class World
{
private:
    float width;
    float height;

    glm::vec2 gravity;

public:
    World(float width, float height);

    float getWidth() const;
    float getHeight() const;

    glm::vec2 getGravity() const;
};
