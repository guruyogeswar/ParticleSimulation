
#ifndef RANDOMIZER_HPP
#define RANDOMIZER_HPP

#include <random>

class Randomiser
{
private:
    std::mt19937 engine;

public:
    Randomiser(unsigned int seed);

    float genrand(float range_a, float range_b);
    int genrand(int range_a, int range_b);
};

#endif
