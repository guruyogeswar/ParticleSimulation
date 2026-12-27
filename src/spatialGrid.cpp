#include "spatialGrid.hpp"

#include <algorithm>

SpatialGrid::SpatialGrid(float width,float height,float cellSize)
            :cellSize(cellSize),
            columns(width/cellSize),
            rows(height/cellSize)
{
    cells.resize(columns * rows);
}

int SpatialGrid::getCellIndex(glm::vec2 position) const
{
    int col = position.x/cellSize;
    int row = position.y/cellSize;

    // Particles can be pushed slightly outside the world.
    col = std::clamp(col, 0, columns - 1);
    row = std::clamp(row, 0, rows - 1);

    int index = row * columns + col;

    return index;
}

void SpatialGrid::clear()
{
    for (auto& cell: cells)
    {
        cell.clear();
    }
}

void SpatialGrid::insert(int particleIndex, glm::vec2 position)
{
    int index = getCellIndex(position);
    cells[index].push_back(particleIndex);
}

int SpatialGrid::countParticles() const
{
    int total = 0;

    for (const auto& cell : cells)
    {
        total += cell.size();
    }

    return total;
}

void SpatialGrid::getNearby(glm::vec2 position, std::vector<int>& result) const
{
    result.clear();                         // start with an empty list

    int index = getCellIndex(position);     // which box am I in?
    int row = index / columns;              // that box's row
    int col = index % columns;              // that box's column

    for (int r = row - 1; r <= row + 1; r++)
    {
        for (int c = col - 1; c <= col + 1; c++)
        {
            if (r < 0 || r >= rows)
                continue;

            if (c < 0 || c >= columns)
                continue;

            int boxNumber = r * columns + c;

            for (int particle : cells[boxNumber])
            {
                result.push_back(particle);
            }
        }
    }
}