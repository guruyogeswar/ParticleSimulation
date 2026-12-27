#pragma once

#include <glm/glm.hpp>
#include <vector>

class SpatialGrid
{
    private:
        float cellSize;
        int columns;
        int rows;

        std::vector<std::vector<int>> cells;
    
    public:

    SpatialGrid(float width,float height, float cellSize);

    int getCellIndex(glm::vec2 position) const;

    void clear();
    void insert(int particleIndex, glm::vec2 position);
    int countParticles() const;
    void getNearby(glm::vec2 position, std::vector<int>& result) const;
};