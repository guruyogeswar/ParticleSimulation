#pragma once

#include <vector>

#include "particles.hpp"
#include "randomiser.hpp"
#include "world.hpp"

class ParticleSystem
{
private:
    std::vector<Particle> particles;

public:
    void initialize(
        Randomiser& randomiser,
        World& world,
        int count
    );

    std::vector<Particle>& getParticles();

    const std::vector<Particle>& getParticles() const;
};