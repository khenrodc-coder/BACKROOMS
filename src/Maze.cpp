
#include "Maze.h"

#include <algorithm>
#include <random>
#include <chrono>
#include <cmath>
#include <iostream>

Maze::Maze()
{
    grid.resize(
        HEIGHT,
        std::vector<int>(WIDTH, 0));
}

void Maze::generate(unsigned int seed)
{
    // Reset the map. Zero = wall, one = walkable.
    grid.assign(
        HEIGHT,
        std::vector<int>(WIDTH, 0));
    obstacles.clear();

    // Random seed.
    if (seed == 0)
    {
        seed = static_cast<unsigned int>(
            std::chrono::high_resolution_clock::now()
                .time_since_epoch()
                .count());
    }

    std::mt19937 rng(seed);

    auto randomInt = [&](int minimum, int maximum)
    {
        std::uniform_int_distribution<int> distribution(
            minimum, maximum);
        return distribution(rng);
    };

    // Carve a rectangular area into an open room.
    auto carveRoom = [&](int row, int col, int height, int width)
    {
        for (int r = row; r < row + height; ++r)
        {
            for (int c = col; c < col + width; ++c)
            {
                if (r > 0 && r < HEIGHT - 1 &&
                    c > 0 && c < WIDTH - 1)
                {
                    grid[r][c] = 1;
                }
            }
        }
    };

    // --------------------------------------------------------
    // 1. Create large open office areas.
    // --------------------------------------------------------

    const int roomCount = 12;

    for (int i = 0; i < roomCount; ++i)
    {
        int roomHeight = randomInt(8, 12);
        int roomWidth = randomInt(8, 12);

        int row = randomInt(
            1,
            HEIGHT - roomHeight - 2);

        int col = randomInt(
            1,
            WIDTH - roomWidth - 2);

        carveRoom(
            row,
            col,
            roomHeight,
            roomWidth);
    }

    // --------------------------------------------------------
    // 2. Create irregular office corridors.
    // --------------------------------------------------------

    // These shorter corridors create winding connections
    // instead of a full-map grid pattern.

    for (int i = 0; i < 12; ++i)
    {
        int row = randomInt(3, HEIGHT - 4);
        int col = randomInt(3, WIDTH - 4);

        // Each route consists of alternating horizontal
        // and vertical corridor sections.
        const int segmentCount = 5;

        for (int segment = 0;
             segment < segmentCount;
             ++segment)
        {
            int thickness = randomInt(2, 3);
            int distance = randomInt(5, 10);

            if (segment % 2 == 0)
            {
                // Horizontal section.
                int direction =
                    randomInt(0, 1) == 0 ? -1 : 1;

                int nextCol = std::clamp(
                    col + direction * distance,
                    2,
                    WIDTH - 3);

                int startCol = std::min(col, nextCol);
                int corridorLength =
                    std::abs(nextCol - col) + 1;

                carveRoom(
                    row - thickness / 2,
                    startCol,
                    thickness,
                    corridorLength);

                col = nextCol;
            }
            else
            {
                // Vertical section.
                int direction =
                    randomInt(0, 1) == 0 ? -1 : 1;

                int nextRow = std::clamp(
                    row + direction * distance,
                    2,
                    HEIGHT - 3);

                int startRow = std::min(row, nextRow);
                int corridorLength =
                    std::abs(nextRow - row) + 1;

                carveRoom(
                    startRow,
                    col - thickness / 2,
                    corridorLength,
                    thickness);

                row = nextRow;
            }
        }
    }

    // --------------------------------------------------------
    // 3. Add smaller connecting office spaces.
    // --------------------------------------------------------

    for (int i = 0; i < 12; ++i)
    {
        int roomHeight = randomInt(3, 6);
        int roomWidth = randomInt(3, 6);

        int row = randomInt(
            1,
            HEIGHT - roomHeight - 2);

        int col = randomInt(
            1,
            WIDTH - roomWidth - 2);

        carveRoom(
            row,
            col,
            roomHeight,
            roomWidth);
    }

    // --------------------------------------------------------
    // 4. Add partial walls and partitions.
    // --------------------------------------------------------

    for (int i = 0; i < 22; ++i)
    {
        bool horizontal = randomInt(0, 1) == 0;

        int row = randomInt(2, HEIGHT - 3);
        int col = randomInt(2, WIDTH - 3);
        int length = randomInt(3, 7);

        if (horizontal)
        {
            for (int c = col;
                 c < std::min(col + length, WIDTH - 1);
                 ++c)
            {
                grid[row][c] = 0;
            }
        }
        else
        {
            for (int r = row;
                 r < std::min(row + length, HEIGHT - 1);
                 ++r)
            {
                grid[r][col] = 0;
            }
        }
    }

    // --------------------------------------------------------
    // 5. Reopen the starting area.
    // --------------------------------------------------------

    carveRoom(1, 1, 7, 7);

    // Ensure the starting cell is always accessible.
    grid[1][1] = 1;

    // --------------------------------------------------------
    // 6. Create several openings in the outer boundary.
    // --------------------------------------------------------

    // Keep corners closed, but create a few passages
    // through the outer wall for visual variation.
    for (int i = 0; i < 4; ++i)
    {
        int side = randomInt(0, 3);

        if (side == 0)
        {
            int col = randomInt(3, WIDTH - 4);
            grid[0][col] = 1;
        }
        else if (side == 1)
        {
            int col = randomInt(3, WIDTH - 4);
            grid[HEIGHT - 1][col] = 1;
        }
        else if (side == 2)
        {
            int row = randomInt(3, HEIGHT - 4);
            grid[row][0] = 1;
        }
        else
        {
            int row = randomInt(3, HEIGHT - 4);
            grid[row][WIDTH - 1] = 1;
        }
    }

    // --------------------------------------------------------
    // 7. Repair disconnected walkable areas.
    // --------------------------------------------------------

    auto markReachable = [&]()
    {
        std::vector<std::vector<bool>> reachable(
            HEIGHT,
            std::vector<bool>(WIDTH, false));

        std::vector<std::pair<int, int>> pending;

        pending.push_back({1, 1});
        reachable[1][1] = true;

        const int directions[4][2] =
            {
                {-1, 0},
                {1, 0},
                {0, -1},
                {0, 1}};

        while (!pending.empty())
        {
            auto current = pending.back();
            pending.pop_back();

            for (const auto &direction : directions)
            {
                int nextRow = current.first + direction[0];
                int nextCol = current.second + direction[1];

                if (nextRow < 0 || nextRow >= HEIGHT ||
                    nextCol < 0 || nextCol >= WIDTH)
                {
                    continue;
                }

                if (!reachable[nextRow][nextCol] &&
                    grid[nextRow][nextCol] == 1)
                {
                    reachable[nextRow][nextCol] = true;

                    pending.push_back({nextRow,
                                       nextCol});
                }
            }
        }

        return reachable;
    };

    // Connect isolated walkable cells to the nearest
    // area that is already reachable from the entrance.
    while (true)
    {
        auto reachable = markReachable();

        int isolatedRow = -1;
        int isolatedCol = -1;

        int nearestRow = -1;
        int nearestCol = -1;

        int shortestDistance = HEIGHT + WIDTH;

        // Find an isolated walkable cell.
        for (int row = 0; row < HEIGHT; ++row)
        {
            for (int col = 0; col < WIDTH; ++col)
            {
                if (grid[row][col] != 1 ||
                    reachable[row][col])
                {
                    continue;
                }

                isolatedRow = row;
                isolatedCol = col;
                break;
            }

            if (isolatedRow != -1)
                break;
        }

        // No isolated walkable areas remain.
        if (isolatedRow == -1)
            break;

        // Find the nearest reachable cell.
        for (int row = 0; row < HEIGHT; ++row)
        {
            for (int col = 0; col < WIDTH; ++col)
            {
                if (!reachable[row][col])
                    continue;

                int distance =
                    std::abs(row - isolatedRow) +
                    std::abs(col - isolatedCol);

                if (distance < shortestDistance)
                {
                    shortestDistance = distance;

                    nearestRow = row;
                    nearestCol = col;
                }
            }
        }

        // Carve a connecting passage.
        int row = isolatedRow;
        int col = isolatedCol;

        while (row != nearestRow)
        {
            grid[row][col] = 1;

            row += (nearestRow > row) ? 1 : -1;
        }

        while (col != nearestCol)
        {
            grid[row][col] = 1;

            col += (nearestCol > col) ? 1 : -1;
        }

        grid[nearestRow][nearestCol] = 1;
    }

    // ========================================================
    // ABANDONED OFFICE SUPPORT COLUMNS
    // ========================================================

    const int targetColumns = randomInt(14, 18);

    for (int attempt = 0;
         attempt < 400 && static_cast<int>(obstacles.size()) < targetColumns;
         ++attempt)
    {
        const int row = randomInt(9, HEIGHT - 4);
        const int col = randomInt(3, WIDTH - 4);

        // Keep columns away from walls and narrow passages.
        bool surroundedByOpenSpace = true;

        for (int r = row - 1; r <= row + 1; ++r)
        {
            for (int c = col - 1; c <= col + 1; ++c)
            {
                if (!isWalkable(r, c))
                {
                    surroundedByOpenSpace = false;
                    break;
                }
            }

            if (!surroundedByOpenSpace)
                break;
        }

        if (!surroundedByOpenSpace)
            continue;

        auto position = cellToWorld(row, col);

        // Offset the column from the navigation cell center.
        const float offsetX =
            randomInt(0, 1) == 0 ? -0.8f : 0.8f;

        const float offsetZ =
            randomInt(0, 1) == 0 ? -0.8f : 0.8f;

        MazeObstacle column;

        column.x = position.first + offsetX;
        column.z = position.second + offsetZ;

        column.halfWidth = 0.32f;
        column.halfDepth = 0.32f;
        column.height = 3.7f;

        // Prevent columns from overlapping one another.
        bool overlapsExisting = false;

        for (const MazeObstacle &existing : obstacles)
        {
            const float dx = column.x - existing.x;
            const float dz = column.z - existing.z;

            if (dx * dx + dz * dz < 4.0f)
            {
                overlapsExisting = true;
                break;
            }
        }

        if (overlapsExisting)
            continue;

        obstacles.push_back(column);
    }

    // ========================================================
    // ABANDONED OFFICE PARTITIONS
    // ========================================================

    const int targetPartitions = randomInt(10, 14);
    int generatedPartitions = 0;

    for (int attempt = 0;
         attempt < 350 &&
         generatedPartitions < targetPartitions;
         ++attempt)
    {
        const int row = randomInt(12, HEIGHT - 4);
        const int col = randomInt(3, WIDTH - 4);

        // Require open space around the partition.
        bool surroundedByOpenSpace = true;

        for (int r = row - 1; r <= row + 1; ++r)
        {
            for (int c = col - 1; c <= col + 1; ++c)
            {
                if (!isWalkable(r, c))
                {
                    surroundedByOpenSpace = false;
                    break;
                }
            }

            if (!surroundedByOpenSpace)
                break;
        }

        if (!surroundedByOpenSpace)
            continue;

        const auto position = cellToWorld(row, col);

        MazeObstacle partition;

        partition.x = position.first;
        partition.z = position.second;

        // Alternate between horizontal and vertical dividers.
        const bool horizontal = randomInt(0, 1) == 0;

        if (horizontal)
        {
            partition.halfWidth = 0.90f;
            partition.halfDepth = 0.13f;
        }
        else
        {
            partition.halfWidth = 0.13f;
            partition.halfDepth = 0.90f;
        }

        partition.height = 2.2f;

        // Avoid overlapping existing columns and partitions.
        bool overlapsExisting = false;

        for (const MazeObstacle &existing : obstacles)
        {
            const float overlapX =
                partition.halfWidth +
                existing.halfWidth +
                0.45f;

            const float overlapZ =
                partition.halfDepth +
                existing.halfDepth +
                0.45f;

            if (std::abs(partition.x - existing.x) < overlapX &&
                std::abs(partition.z - existing.z) < overlapZ)
            {
                overlapsExisting = true;
                break;
            }
        }

        if (overlapsExisting)
            continue;

        obstacles.push_back(partition);
        ++generatedPartitions;
    }

    std::cout
        << "[MAZE] Generated "
        << generatedPartitions
        << " office partitions."
        << std::endl;

    std::cout
        << "[MAZE] Generated "
        << obstacles.size()
        << " office support columns."
        << std::endl;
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
    int col) const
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
            HEIGHT / 2.0f - z / CELL_SIZE));
}

int Maze::worldToCol(float x) const
{
    return static_cast<int>(
        std::round(
            x / CELL_SIZE + WIDTH / 2.0f));
}
bool Maze::isObstacleAt(float x, float z) const
{
    for (const MazeObstacle &obstacle : obstacles)
    {
        const bool insideX =
            std::abs(x - obstacle.x) <= obstacle.halfWidth;

        const bool insideZ =
            std::abs(z - obstacle.z) <= obstacle.halfDepth;

        if (insideX && insideZ)
            return true;
    }

    return false;
}

bool Maze::canOccupy(float x, float z) const
{
    // Player and enemy collision radius.
    const float radius = 0.35f;

    // Check the center and four cardinal directions.
    const float offsets[5][2] =
        {
            {0.0f, 0.0f},
            {radius, 0.0f},
            {-radius, 0.0f},
            {0.0f, radius},
            {0.0f, -radius}};

    for (const auto &offset : offsets)
    {
        const float checkX = x + offset[0];
        const float checkZ = z + offset[1];

        const int row = worldToRow(checkZ);
        const int col = worldToCol(checkX);

        if (!isWalkable(row, col))
            return false;

        if (isObstacleAt(checkX, checkZ))
            return false;
    }

    // Also prevent the player's collision radius
    // from overlapping the edges of an obstacle.
    for (const MazeObstacle &obstacle : obstacles)
    {
        const float closestX = std::clamp(
            x,
            obstacle.x - obstacle.halfWidth,
            obstacle.x + obstacle.halfWidth);

        const float closestZ = std::clamp(
            z,
            obstacle.z - obstacle.halfDepth,
            obstacle.z + obstacle.halfDepth);

        const float dx = x - closestX;
        const float dz = z - closestZ;

        if (dx * dx + dz * dz < radius * radius)
            return false;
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

const std::vector<std::vector<int>> &Maze::getGrid() const
{
    return grid;
}
const std::vector<MazeObstacle> &Maze::getObstacles() const
{
    return obstacles;
}
