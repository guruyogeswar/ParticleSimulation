
#include "particleSystem.hpp"

void ParticleSystem::initialize(
    Randomiser& randomiser,
    World& world,
    int count
)
{
    particles.resize(count);
    float width = world.getWidth();
    float height = world.getHeight();

    for (int i = 0; i < particles.size(); i++)
    {
        particles[i].particleID = i + 1;

        particles[i].density = randomiser.genrand(1.0f, 10.0f);
        particles[i].radius = randomiser.genrand(1.0f, 10.0f);
        
        float radius = particles[i].radius;

        particles[i].mass = particles[i].density * (22.0f/7.0f) * radius * radius;

        particles[i].position = glm::vec2(
            randomiser.genrand(radius, width - radius),
            randomiser.genrand(radius, height - radius)
        );

        particles[i].velocity = glm::vec2(
            randomiser.genrand(-60.0f, 60.0f),
            randomiser.genrand(-60.0f, 60.0f)
        );

        particles[i].acceleration = glm::vec2(0.0f, -9.8f);
    }
}

std::vector<Particle>& ParticleSystem::getParticles()
{
    return particles;
}

const std::vector<Particle>& ParticleSystem::getParticles() const
{
    return particles;
}