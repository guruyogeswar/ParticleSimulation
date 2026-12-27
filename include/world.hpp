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
    
    float dt = 1.0f/60.0f;

    float getWidth() const;
    float getHeight() const;

    glm::vec2 getGravity() const;
};
