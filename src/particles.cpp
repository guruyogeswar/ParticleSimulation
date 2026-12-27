#include "particles.hpp"
#include <iostream>
#include <glm/glm.hpp>
using namespace std;
using namespace glm;

void particle()
{
    Particle p1;

    p1.particleID = 1;
    p1.particleMass = 5.0f;
    p1.density = 2.0f;
    p1.radius = 1.0f;

    p1.position = vec2(10.0f, 20.0f);
    p1.velocity = vec2(0.0f, 0.0f);
    p1.acceleration = vec2(0.0f, 0.0f);

    cout << "x = " << p1.position.x << ", " << "y = " << p1.position.y << '\n';
}

