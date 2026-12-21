
#include "randomiser.hpp"

Randomiser::Randomiser(unsigned int seed)
    : engine(seed)
{
}

float Randomiser::genrand(float range_a, float range_b)
{
    std::uniform_real_distribution<float> distribution(range_a, range_b);
    return distribution(engine);
}

int Randomiser::genrand(int range_a, int range_b)
{
    std::uniform_int_distribution<int> distribution(range_a, range_b);
    return distribution(engine);
}
