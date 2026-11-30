
#pragma once

#include <vector>
#include <utility>

class Maze
{
public:
    static constexpr int WIDTH = 25;
    static constexpr int HEIGHT = 25;

    static constexpr float CELL_SIZE = 2.5f;
    static constexpr float WALL_HEIGHT = 4.0f;

    Maze();

    void generate(unsigned int seed = 0);

    bool isWalkable(int row, int col) const;
    bool canOccupy(float x, float z) const;

    std::pair<float, float> cellToWorld(
        int row,
        int col
    ) const;

    int worldToRow(float z) const;
    int worldToCol(float x) const;

    int getWidth() const;
    int getHeight() const;

    const std::vector<std::vector<int>>& getGrid() const;

private:
    std::vector<std::vector<int>> grid;

};
