
#include "Maze.h"

#include <algorithm>
#include <random>
#include <chrono>
#include <cmath>

Maze::Maze()
{
    grid.resize(
        HEIGHT,
        std::vector<int>(WIDTH, 0)
    );
}

void Maze::generate(unsigned int seed)
{
    // Reset the entire maze.
    grid.assign(
        HEIGHT,
        std::vector<int>(WIDTH, 0)
    );

    // Random seed.
    if (seed == 0)
    {
        seed = static_cast<unsigned int>(
            std::chrono::high_resolution_clock::now()
                .time_since_epoch()
                .count()
        );
    }

    std::mt19937 rng(seed);

    struct Cell
    {
        int row;
        int col;
    };

    std::vector<Cell> stack;

    // Starting position.
    grid[1][1] = 1;
    stack.push_back({1, 1});

    const int directions[4][2] =
    {
        {-2, 0},
        {2, 0},
        {0, -2},
        {0, 2}
    };

    while (!stack.empty())
    {
        Cell current = stack.back();

        std::vector<Cell> available;

        // Find unvisited neighboring cells.
        for (const auto& direction : directions)
        {
            int nextRow = current.row + direction[0];
            int nextCol = current.col + direction[1];

            if (nextRow <= 0 ||
                nextRow >= HEIGHT - 1 ||
                nextCol <= 0 ||
                nextCol >= WIDTH - 1)
            {
                continue;
            }

            if (grid[nextRow][nextCol] == 0)
            {
                available.push_back({
                    nextRow,
                    nextCol
                });
            }
        }

        if (available.empty())
        {
            stack.pop_back();
            continue;
        }

        // Randomly select a neighboring cell.
        std::uniform_int_distribution<int> distribution(
            0,
            static_cast<int>(available.size()) - 1
        );

        Cell next = available[distribution(rng)];

        // Open the wall between the cells.
        int middleRow = (current.row + next.row) / 2;
        int middleCol = (current.col + next.col) / 2;

        grid[middleRow][middleCol] = 1;
        grid[next.row][next.col] = 1;

        stack.push_back(next);
    }

    // Ensure the entrance area is open.
    grid[1][1] = 1;
}

bool Maze::isWalkable(int row, int col) const
{
    if (row < 0 ||
        row >= HEIGHT ||
        col < 0 ||
        col >= WIDTH)
    {
        return false;
    }

    return grid[row][col] == 1;
}

std::pair<float, float> Maze::cellToWorld(
    int row,
    int col
) const
{
    float x =
        (static_cast<float>(col) - WIDTH / 2.0f) *
        CELL_SIZE;

    float z =
        (HEIGHT / 2.0f - static_cast<float>(row)) *
        CELL_SIZE;

    return {x, z};
}

int Maze::worldToRow(float z) const
{
    return static_cast<int>(
        std::round(
            HEIGHT / 2.0f - z / CELL_SIZE
        )
    );
}

int Maze::worldToCol(float x) const
{
    return static_cast<int>(
        std::round(
            x / CELL_SIZE + WIDTH / 2.0f
        )
    );
}

bool Maze::canOccupy(float x, float z) const
{
    // Player collision radius.
    const float radius = 0.35f;

    // Check the center and four corners of the player.
    const float offsets[5][2] =
    {
        {0.0f, 0.0f},
        {radius, 0.0f},
        {-radius, 0.0f},
        {0.0f, radius},
        {0.0f, -radius}
    };

    for (const auto& offset : offsets)
    {
        int row = worldToRow(z + offset[1]);
        int col = worldToCol(x + offset[0]);

        if (!isWalkable(row, col))
        {
            return false;
        }
    }

    return true;
}

int Maze::getWidth() const
{
    return WIDTH;
}

int Maze::getHeight() const
{
    return HEIGHT;
}

const std::vector<std::vector<int>>& Maze::getGrid() const
{
    return grid;
}
