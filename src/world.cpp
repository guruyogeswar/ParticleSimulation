
#include "world.hpp"

World::World(float width, float height)
    : width(width),
      height(height),
      gravity(0.0f, -9.81f)
{
}

float World::getWidth() const
{
    return width;
}

float World::getHeight() const
{
    return height;
}

glm::vec2 World::getGravity() const
{
    return gravity;
}
