#include "BackroomsEntity.h"
#include "Maze.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <queue>

namespace
{
    constexpr float DETECTION_DISTANCE = 12.0f;
    constexpr float LOSE_DISTANCE = 19.0f;
    constexpr float ATTACK_DISTANCE = 1.45f;
    constexpr float PATROL_SPEED = 1.65f;
    constexpr float CHASE_SPEED = 3.25f;
    constexpr float ATTACK_INTERVAL = 1.35f;

    const int DIRECTIONS[4][2] =
        {
            {-1, 0},
            {1, 0},
            {0, -1},
            {0, 1}};
}

bool BackroomsEntity::initialize(
    const Maze &maze,
    const glm::vec3 &playerPosition,
    unsigned int seed)
{
    if (seed == 0)
    {
        seed = static_cast<unsigned int>(
            std::chrono::high_resolution_clock::now()
                .time_since_epoch()
                .count());
    }

    randomGenerator.seed(seed);
    path.clear();
    pathIndex = 0;
    pathRefreshTimer = 0.0f;
    attackCooldown = 0.0f;
    state = State::Patrol;
    active = false;

    const int playerRow = maze.worldToRow(playerPosition.z);
    const int playerCol = maze.worldToCol(playerPosition.x);

    std::vector<std::pair<int, int>> spawnCells;

    for (int row = 1; row < maze.getHeight() - 1; ++row)
    {
        for (int col = 1; col < maze.getWidth() - 1; ++col)
        {
            if (!maze.isWalkable(row, col))
                continue;

            const int manhattanDistance =
                std::abs(row - playerRow) + std::abs(col - playerCol);

            if (manhattanDistance >= 8)
                spawnCells.push_back({row, col});
        }
    }

    if (spawnCells.empty())
    {
        for (int row = 1; row < maze.getHeight() - 1; ++row)
        {
            for (int col = 1; col < maze.getWidth() - 1; ++col)
            {
                if (maze.isWalkable(row, col))
                    spawnCells.push_back({row, col});
            }
        }
    }

    if (spawnCells.empty())
        return false;

    std::uniform_int_distribution<std::size_t> pick(
        0, spawnCells.size() - 1);

    const auto spawn = spawnCells[pick(randomGenerator)];
    const auto world = maze.cellToWorld(spawn.first, spawn.second);

    position = glm::vec3(world.first, 0.0f, world.second);
    active = true;

    choosePatrolDestination(maze);

    return true;
}

// ============================================================
// STAGE 5.1 - WALL-AWARE ENEMY VISION
// ============================================================

bool BackroomsEntity::hasLineOfSight(
    const Maze &maze,
    const glm::vec3 &targetPosition) const
{
    int startRow = maze.worldToRow(position.z);
    int startCol = maze.worldToCol(position.x);

    int targetRow = maze.worldToRow(targetPosition.z);
    int targetCol = maze.worldToCol(targetPosition.x);

    int deltaRow = std::abs(targetRow - startRow);
    int deltaCol = std::abs(targetCol - startCol);

    int stepRow = startRow < targetRow ? 1 : -1;
    int stepCol = startCol < targetCol ? 1 : -1;

    int error = deltaCol - deltaRow;

    int currentRow = startRow;
    int currentCol = startCol;

    while (true)
    {
        // The player's destination cell does not block visibility.
        if (currentRow == targetRow &&
            currentCol == targetCol)
        {
            return true;
        }

        // Any wall between the enemy and player blocks vision.
        if (!maze.isWalkable(currentRow, currentCol))
            return false;

        int doubledError = 2 * error;

        if (doubledError > -deltaRow)
        {
            error -= deltaRow;
            currentCol += stepCol;
        }

        if (doubledError < deltaCol)
        {
            error += deltaCol;
            currentRow += stepRow;
        }
    }
}

bool BackroomsEntity::findPath(
    const Maze &maze,
    int startRow,
    int startCol,
    int targetRow,
    int targetCol,
    std::vector<std::pair<int, int>> &result) const
{
    result.clear();

    if (!maze.isWalkable(startRow, startCol) ||
        !maze.isWalkable(targetRow, targetCol))
    {
        return false;
    }

    using Cell = std::pair<int, int>;

    std::vector<std::vector<Cell>> parent(
        maze.getHeight(),
        std::vector<Cell>(maze.getWidth(), {-1, -1}));

    std::queue<Cell> open;
    open.push({startRow, startCol});
    parent[startRow][startCol] = {startRow, startCol};

    bool found = false;

    while (!open.empty())
    {
        const Cell current = open.front();
        open.pop();

        if (current.first == targetRow && current.second == targetCol)
        {
            found = true;
            break;
        }

        for (const auto &direction : DIRECTIONS)
        {
            const int nextRow = current.first + direction[0];
            const int nextCol = current.second + direction[1];

            if (!maze.isWalkable(nextRow, nextCol))
                continue;

            if (parent[nextRow][nextCol].first != -1)
                continue;

            parent[nextRow][nextCol] = current;
            open.push({nextRow, nextCol});
        }
    }

    if (!found)
        return false;

    Cell current{targetRow, targetCol};

    while (!(current.first == startRow &&
             current.second == startCol))
    {
        result.push_back(current);
        current = parent[current.first][current.second];
    }

    result.push_back({startRow, startCol});
    std::reverse(result.begin(), result.end());

    return true;
}

bool BackroomsEntity::choosePatrolDestination(const Maze &maze)
{
    const int startRow = maze.worldToRow(position.z);
    const int startCol = maze.worldToCol(position.x);

    std::vector<std::pair<int, int>> candidates;

    for (int row = 1; row < maze.getHeight() - 1; ++row)
    {
        for (int col = 1; col < maze.getWidth() - 1; ++col)
        {
            if (!maze.isWalkable(row, col))
                continue;

            const int distance =
                std::abs(row - startRow) + std::abs(col - startCol);

            if (distance >= 3 && distance <= 9)
                candidates.push_back({row, col});
        }
    }

    if (candidates.empty())
        return false;

    std::shuffle(candidates.begin(), candidates.end(), randomGenerator);

    for (const auto &target : candidates)
    {
        std::vector<std::pair<int, int>> newPath;

        if (findPath(maze, startRow, startCol,
                     target.first, target.second, newPath) &&
            newPath.size() > 1)
        {
            path = std::move(newPath);
            pathIndex = 1;
            return true;
        }
    }

    return false;
}

void BackroomsEntity::refreshPath(
    const Maze &maze,
    const glm::vec3 &playerPosition)
{
    const int startRow = maze.worldToRow(position.z);
    const int startCol = maze.worldToCol(position.x);

    if (state == State::Chase)
    {
        const int targetRow = maze.worldToRow(playerPosition.z);
        const int targetCol = maze.worldToCol(playerPosition.x);

        std::vector<std::pair<int, int>> newPath;

        if (findPath(maze, startRow, startCol,
                     targetRow, targetCol, newPath))
        {
            path = std::move(newPath);
            pathIndex = path.size() > 1 ? 1 : path.size();
        }
        else
        {
            path.clear();
            pathIndex = 0;
        }
    }
    else
    {
        if (path.empty() || pathIndex >= path.size())
            choosePatrolDestination(maze);
    }
}

bool BackroomsEntity::update(
    const Maze &maze,
    const glm::vec3 &playerPosition,
    float deltaTime)
{
    if (!active)
        return false;

    deltaTime = std::clamp(deltaTime, 0.0f, 0.05f);
    attackCooldown = std::max(0.0f, attackCooldown - deltaTime);

    const glm::vec2 toPlayer(
        playerPosition.x - position.x,
        playerPosition.z - position.z);

    const float distanceToPlayer = glm::length(toPlayer);

    if (state == State::Patrol &&
        distanceToPlayer <= DETECTION_DISTANCE &&
        hasLineOfSight(maze, playerPosition))
    {
        state = State::Chase;
        path.clear();
        pathIndex = 0;
        pathRefreshTimer = 1.0f;
    }
    else if (state == State::Chase &&
             distanceToPlayer >= LOSE_DISTANCE)
    {
        state = State::Patrol;
        path.clear();
        pathIndex = 0;
        choosePatrolDestination(maze);
    }

    if (state == State::Chase &&
        distanceToPlayer <= ATTACK_DISTANCE &&
        attackCooldown <= 0.0f)
    {
        attackCooldown = ATTACK_INTERVAL;

        if (distanceToPlayer > 0.001f)
        {
            forward = glm::normalize(glm::vec3(
                toPlayer.x, 0.0f, toPlayer.y));
        }

        return true;
    }

    pathRefreshTimer -= deltaTime;

    if (pathRefreshTimer <= 0.0f)
    {
        refreshPath(maze, playerPosition);
        pathRefreshTimer = state == State::Chase ? 0.35f : 1.0f;
    }

    if (pathIndex >= path.size())
    {
        if (state == State::Patrol)
            choosePatrolDestination(maze);

        return false;
    }

    const auto targetCell = path[pathIndex];
    const auto targetWorld = maze.cellToWorld(
        targetCell.first, targetCell.second);

    glm::vec2 direction(
        targetWorld.first - position.x,
        targetWorld.second - position.z);

    const float remaining = glm::length(direction);

    if (remaining < 0.12f)
    {
        position.x = targetWorld.first;
        position.z = targetWorld.second;
        ++pathIndex;

        if (pathIndex >= path.size() && state == State::Patrol)
            choosePatrolDestination(maze);

        return false;
    }

    direction /= remaining;

    forward = glm::normalize(glm::vec3(
        direction.x, 0.0f, direction.y));

    const float speed =
        state == State::Chase ? CHASE_SPEED : PATROL_SPEED;

    const float step = std::min(remaining, speed * deltaTime);

    const float nextX = position.x + direction.x * step;
    const float nextZ = position.z + direction.y * step;

    if (maze.canOccupy(nextX, position.z))
        position.x = nextX;

    if (maze.canOccupy(position.x, nextZ))
        position.z = nextZ;

    return false;
}

const glm::vec3 &BackroomsEntity::getPosition() const
{
    return position;
}

const glm::vec3 &BackroomsEntity::getForward() const
{
    return forward;
}

bool BackroomsEntity::isActive() const
{
    return active;
}

bool BackroomsEntity::isChasing() const
{
    return state == State::Chase;
}
