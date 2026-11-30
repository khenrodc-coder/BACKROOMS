
#include "Maze.h"

#include <algorithm>
#include <random>
#include <chrono>
#include <cmath>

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

    const int roomCount = 9;

    for (int i = 0; i < roomCount; ++i)
    {
        int roomHeight = randomInt(6, 10);
        int roomWidth = randomInt(6, 10);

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
            {0.0f, -radius}};

    for (const auto &offset : offsets)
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

const std::vector<std::vector<int>> &Maze::getGrid() const
{
    return grid;
}
