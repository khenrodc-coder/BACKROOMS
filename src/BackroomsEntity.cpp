#include "BackroomsEntity.h"
#include "Maze.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <queue>

namespace
{
    constexpr float DETECTION_DISTANCE = 24.0f;
    constexpr float LOSE_DISTANCE = 30.0f;
    constexpr float ATTACK_DISTANCE = 1.45f;

    constexpr float STALK_CHASE_DISTANCE = 24.0f;

    constexpr float PATROL_SPEED = 1.65f;
    constexpr float INVESTIGATE_SPEED = 2.35f;
    constexpr float STALK_SPEED = 1.35f;
    constexpr float WALKING_CHASE_SPEED = 2.5f;
    constexpr float SPRINTING_CHASE_SPEED = 6.5f;

    constexpr float ATTACK_INTERVAL = 1.35f;

    const int DIRECTIONS[4][2] =
        {
            {-1, 0},
            {1, 0},
            {0, -1},
            {0, 1}};

    // ============================================================
    // STAGE 5.2 - COUNT WALLS BETWEEN ENEMY AND PLAYER
    // ============================================================

    int countWallsBetween(
        const Maze &maze,
        int startRow,
        int startCol,
        int targetRow,
        int targetCol)
    {
        int walls = 0;

        int deltaRow = std::abs(targetRow - startRow);
        int deltaCol = std::abs(targetCol - startCol);

        int stepRow = startRow < targetRow ? 1 : -1;
        int stepCol = startCol < targetCol ? 1 : -1;

        int error = deltaCol - deltaRow;

        int currentRow = startRow;
        int currentCol = startCol;

        while (currentRow != targetRow ||
               currentCol != targetCol)
        {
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

            // Do not count the player's destination cell.
            if (currentRow == targetRow &&
                currentCol == targetCol)
            {
                break;
            }

            if (!maze.isWalkable(currentRow, currentCol))
                ++walls;
        }

        return walls;
    }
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
    patrolPauseTimer = 0.0f;
    attackCooldown = 0.0f;

    investigatePosition = glm::vec3(0.0f);
    lastKnownPlayerPosition = playerPosition;
    searchPosition = glm::vec3(0.0f);
    stalkPosition = glm::vec3(0.0f);

    hearingRefreshTimer = 0.0f;
    investigationTimeRemaining = 0.0f;
    searchTimeRemaining = 0.0f;
    stalkingDestinationTimer = 0.0f;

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

            const auto candidatePosition = maze.cellToWorld(row, col);

            if (!canOccupy(maze, 
                    candidatePosition.first,
                    candidatePosition.second))
            {
                continue;
            }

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
                if (!maze.isWalkable(row, col))
                    continue;

                const auto candidatePosition = maze.cellToWorld(row, col);

                if (canOccupy(maze, 
                        candidatePosition.first,
                        candidatePosition.second))
                {
                    spawnCells.push_back({row, col});
                }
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

void BackroomsEntity::setFurnitureCollisionCheck(
    std::function<bool(float, float)> check)
{
    furnitureCollisionCheck = std::move(check);
}

bool BackroomsEntity::canOccupy(
    const Maze &maze, float x, float z) const
{
    if (!maze.canOccupy(x, z))
        return false;

    return !furnitureCollisionCheck ||
           furnitureCollisionCheck(x, z);
}
bool BackroomsEntity::hasLineOfSight(
    const Maze &maze,
    const glm::vec3 &targetPosition) const
{
        // 150-degree forward vision cone (disabled while actively chasing).
    if (state != State::Chase)
    {
        const float toTargetX = targetPosition.x - position.x;
        const float toTargetZ = targetPosition.z - position.z;
        const float targetLength = std::sqrt(
            toTargetX * toTargetX + toTargetZ * toTargetZ);

        const float forwardLength = std::sqrt(
            forward.x * forward.x + forward.z * forward.z);

        if (targetLength > 0.001f && forwardLength > 0.001f)
        {
            const float dot =
                (forward.x * toTargetX + forward.z * toTargetZ) /
                (forwardLength * targetLength);

            if (dot < 0.258819f)
                return false;
        }
    }
int startRow = maze.worldToRow(position.z);
    int startCol = maze.worldToCol(position.x);

    int targetRow = maze.worldToRow(targetPosition.z);
    int targetCol = maze.worldToCol(targetPosition.x);

    // Check whether a support column blocks the enemy's vision.
    const float rayStartX = position.x;
    const float rayStartZ = position.z;

    const float rayEndX = targetPosition.x;
    const float rayEndZ = targetPosition.z;

    const float rayX = rayEndX - rayStartX;
    const float rayZ = rayEndZ - rayStartZ;

    const float rayLength = std::sqrt(
        rayX * rayX + rayZ * rayZ);

    const int raySteps = std::max(
        1,
        static_cast<int>(std::ceil(rayLength / 0.20f)));

    for (int i = 1; i < raySteps; ++i)
    {
        const float t =
            static_cast<float>(i) /
            static_cast<float>(raySteps);

        const float sampleX = rayStartX + rayX * t;
        const float sampleZ = rayStartZ + rayZ * t;

        if (maze.isObstacleAt(sampleX, sampleZ) ||
            (furnitureCollisionCheck &&
             !furnitureCollisionCheck(sampleX, sampleZ)))
            return false;
    }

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

    // Convert navigation cells into world positions.
    const auto startPosition =
        maze.cellToWorld(startRow, startCol);

    const auto targetPosition =
        maze.cellToWorld(targetRow, targetCol);

    // Both endpoints must be physically accessible.
    if (!canOccupy(maze, startPosition.first, startPosition.second) ||
        !canOccupy(maze, targetPosition.first, targetPosition.second))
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

            // Prevent the enemy from planning a route through columns.
            const auto nextPosition =
                maze.cellToWorld(nextRow, nextCol);

            if (!canOccupy(maze, nextPosition.first, nextPosition.second))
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

// ============================================================
// STAGE 5.3 - CHOOSE A NEARBY SEARCH DESTINATION
// ============================================================

bool BackroomsEntity::chooseSearchDestination(const Maze &maze)
{
    const int startRow = maze.worldToRow(position.z);
    const int startCol = maze.worldToCol(position.x);

    const int centerRow =
        maze.worldToRow(lastKnownPlayerPosition.z);

    const int centerCol =
        maze.worldToCol(lastKnownPlayerPosition.x);

    std::vector<std::pair<int, int>> candidates;

    // Find walkable cells around the player's last known position.
    for (int row = 1; row < maze.getHeight() - 1; ++row)
    {
        for (int col = 1; col < maze.getWidth() - 1; ++col)
        {
            if (!maze.isWalkable(row, col))
                continue;

            const int distance =
                std::abs(row - centerRow) +
                std::abs(col - centerCol);

            if (distance >= 2 && distance <= 5)
                candidates.push_back({row, col});
        }
    }

    if (candidates.empty())
        return false;

    std::shuffle(
        candidates.begin(),
        candidates.end(),
        randomGenerator);

    // Select a reachable search location.
    for (const auto &target : candidates)
    {
        std::vector<std::pair<int, int>> newPath;

        if (findPath(
                maze,
                startRow,
                startCol,
                target.first,
                target.second,
                newPath) &&
            newPath.size() > 1)
        {
            const auto world = maze.cellToWorld(
                target.first,
                target.second);

            searchPosition = glm::vec3(
                world.first,
                0.0f,
                world.second);

            path = std::move(newPath);
            pathIndex = 1;

            return true;
        }
    }

    return false;
}
// ============================================================
// STAGE 5.4 - CHOOSE A STALKING DESTINATION
// ============================================================

bool BackroomsEntity::chooseStalkingDestination(
    const Maze &maze,
    const glm::vec3 &playerPosition)
{
    const int startRow = maze.worldToRow(position.z);
    const int startCol = maze.worldToCol(position.x);

    const int playerRow =
        maze.worldToRow(playerPosition.z);

    const int playerCol =
        maze.worldToCol(playerPosition.x);

    std::vector<std::pair<int, int>> candidates;

    // Find locations around the player, maintaining distance.
    for (int row = 1; row < maze.getHeight() - 1; ++row)
    {
        for (int col = 1; col < maze.getWidth() - 1; ++col)
        {
            if (!maze.isWalkable(row, col))
                continue;

            const int distance =
                std::abs(row - playerRow) +
                std::abs(col - playerCol);

            if (distance >= 3 && distance <= 5)
            {
                candidates.push_back({row, col});
            }
        }
    }

    if (candidates.empty())
        return false;

    std::shuffle(
        candidates.begin(),
        candidates.end(),
        randomGenerator);

    // Choose a reachable location near the player.
    for (const auto &target : candidates)
    {
        std::vector<std::pair<int, int>> newPath;

        if (findPath(
                maze,
                startRow,
                startCol,
                target.first,
                target.second,
                newPath) &&
            newPath.size() > 1)
        {
            const auto world = maze.cellToWorld(
                target.first,
                target.second);

            stalkPosition = glm::vec3(
                world.first,
                0.0f,
                world.second);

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

    int targetRow;
    int targetCol;

    if (state == State::Chase)
    {
        targetRow = maze.worldToRow(playerPosition.z);
        targetCol = maze.worldToCol(playerPosition.x);
    }
    else if (state == State::Investigate)
    {
        targetRow = maze.worldToRow(investigatePosition.z);
        targetCol = maze.worldToCol(investigatePosition.x);
    }
    else if (state == State::Search)
    {
        targetRow = maze.worldToRow(searchPosition.z);
        targetCol = maze.worldToCol(searchPosition.x);
    }
    else if (state == State::Stalk)
    {
        targetRow = maze.worldToRow(stalkPosition.z);
        targetCol = maze.worldToCol(stalkPosition.x);
    }
    else
    {
        if (path.empty() || pathIndex >= path.size())
            choosePatrolDestination(maze);

        return;
    }

    std::vector<std::pair<int, int>> newPath;

    if (findPath(
            maze,
            startRow,
            startCol,
            targetRow,
            targetCol,
            newPath))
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

bool BackroomsEntity::update(
    const Maze &maze,
    const glm::vec3 &playerPosition,
    float deltaTime,
    bool playerIsMoving,
    bool playerIsSprinting)
{
    if (!active)
        return false;

    deltaTime = std::clamp(deltaTime, 0.0f, 0.05f);
    attackCooldown = std::max(0.0f, attackCooldown - deltaTime);

    const glm::vec2 toPlayer(
        playerPosition.x - position.x,
        playerPosition.z - position.z);

    const float distanceToPlayer = glm::length(toPlayer);
    bool heardPlayerThisFrame = false;
    // ============================================================
    // STAGE 5.2 - PLAYER SOUND DETECTION
    // ============================================================

    if (playerIsMoving &&
        state != State::Chase &&
        state != State::Stalk)
    {
        const float hearingRange = playerIsSprinting
                                       ? 15.0f
                                       : 7.0f;

        const int enemyRow = maze.worldToRow(position.z);
        const int enemyCol = maze.worldToCol(position.x);

        const int playerRow = maze.worldToRow(playerPosition.z);
        const int playerCol = maze.worldToCol(playerPosition.x);

        const int wallsBetween = countWallsBetween(
            maze,
            enemyRow,
            enemyCol,
            playerRow,
            playerCol);

        // Each wall reduces the sound reaching the enemy.
        const float soundAttenuation = std::pow(
            0.65f,
            static_cast<float>(wallsBetween));

        const float effectiveHearingRange =
            hearingRange * soundAttenuation;

        if (distanceToPlayer <= effectiveHearingRange)
        {
            heardPlayerThisFrame = true;
            investigationTimeRemaining = 6.0f;

            investigatePosition = playerPosition;

            if (state == State::Patrol)
            {
                state = State::Investigate;
                path.clear();
                pathIndex = 0;
                pathRefreshTimer = 0.0f;
            }
            else if (state == State::Investigate)
            {
                // Refresh the location while the player keeps moving.
                hearingRefreshTimer += deltaTime;

                if (hearingRefreshTimer >= 0.35f)
                {
                    hearingRefreshTimer = 0.0f;
                    pathRefreshTimer = 0.0f;
                }
            }

            else if (state == State::Search)
            {
                // The enemy hears the player again during its search.
                state = State::Investigate;

                path.clear();
                pathIndex = 0;
                pathRefreshTimer = 0.0f;

                hearingRefreshTimer = 0.0f;
            }
        }
    }

    // ============================================================
    // STAGE 5.3 / 5.4 - VISION, MEMORY AND HUNTING STATES
    // ============================================================

    const bool playerVisible =
        hasLineOfSight(maze, playerPosition);

    // Remember the player's last visible position.
    if (playerVisible && distanceToPlayer <= LOSE_DISTANCE)
    {
        lastKnownPlayerPosition = playerPosition;
    }

    // The enemy is already chasing.
    if (state == State::Chase)
    {
        if (!playerVisible || distanceToPlayer >= LOSE_DISTANCE)
        {
            state = State::Search;
            searchTimeRemaining = 8.0f;

            searchPosition = lastKnownPlayerPosition;

            path.clear();
            pathIndex = 0;
            pathRefreshTimer = 0.0f;

            chooseSearchDestination(maze);
        }
    }
    // The enemy loses sight while stalking.
    else if (state == State::Stalk)
    {
        if (!playerVisible || distanceToPlayer >= LOSE_DISTANCE)
        {
            state = State::Search;
            searchTimeRemaining = 8.0f;

            searchPosition = lastKnownPlayerPosition;

            path.clear();
            pathIndex = 0;
            pathRefreshTimer = 0.0f;

            stalkingDestinationTimer = 0.0f;

            chooseSearchDestination(maze);
        }
        else if (distanceToPlayer <= STALK_CHASE_DISTANCE)
        {
            state = State::Chase;

            path.clear();
            pathIndex = 0;
            pathRefreshTimer = 0.0f;
        }
    }
    // Detect or reacquire the player.
    else if (playerVisible &&
             distanceToPlayer <= DETECTION_DISTANCE)
    {
        if (distanceToPlayer <= STALK_CHASE_DISTANCE)
        {
            state = State::Chase;

            path.clear();
            pathIndex = 0;
            pathRefreshTimer = 0.0f;
        }
        else
        {
            state = State::Stalk;

            path.clear();
            pathIndex = 0;
            pathRefreshTimer = 0.0f;

            stalkingDestinationTimer = 0.0f;

            chooseStalkingDestination(maze, playerPosition);
        }
    }

    // Return to patrol after losing the sound for six seconds.
    if (state == State::Investigate)
    {
        if (!heardPlayerThisFrame)
        {
            investigationTimeRemaining -= deltaTime;
        }

        if (investigationTimeRemaining <= 0.0f)
        {
            state = State::Patrol;
            path.clear();
            pathIndex = 0;
            pathRefreshTimer = 0.0f;
            choosePatrolDestination(maze);
        }
    }

    // ============================================================
    // STAGE 5.3 - SEARCH TIMEOUT
    // ============================================================

    if (state == State::Search)
    {
        searchTimeRemaining -= deltaTime;

        if (searchTimeRemaining <= 0.0f)
        {
            state = State::Patrol;

            searchTimeRemaining = 0.0f;
            path.clear();
            pathIndex = 0;
            pathRefreshTimer = 0.0f;

            choosePatrolDestination(maze);
        }
    }

    // ============================================================
    // STAGE 5.4 - UNPREDICTABLE STALKING DESTINATIONS
    // ============================================================

    if (state == State::Stalk)
    {
        stalkingDestinationTimer -= deltaTime;

        if (stalkingDestinationTimer <= 0.0f)
        {
            std::uniform_real_distribution<float> delay(
                1.8f, 3.5f);

            stalkingDestinationTimer = delay(randomGenerator);

            if (!chooseStalkingDestination(maze, playerPosition))
            {
                // If no reachable stalking location exists,
                // switch to a direct chase.
                state = State::Chase;

                path.clear();
                pathIndex = 0;
                pathRefreshTimer = 0.0f;
            }
        }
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

    // Pause briefly at completed patrol destinations.
    // Player detection and state transitions above remain active.
    if (state != State::Patrol)
    {
        patrolPauseTimer = 0.0f;
    }
    else if (patrolPauseTimer > 0.0f)
    {
        patrolPauseTimer = std::max(
            0.0f, patrolPauseTimer - deltaTime);

        if (patrolPauseTimer > 0.0f)
            return false;
    }

    pathRefreshTimer -= deltaTime;

    if (pathRefreshTimer <= 0.0f)
    {
        refreshPath(maze, playerPosition);

        if (state == State::Chase)
            pathRefreshTimer = 0.35f;
        else if (state == State::Stalk)
            pathRefreshTimer = 0.75f;
        else
            pathRefreshTimer = 1.0f;
    }

    if (pathIndex >= path.size())
    {
        if (state == State::Investigate)
        {
            // The enemy reached the sound location.
            state = State::Patrol;
            investigationTimeRemaining = 0.0f;
            hearingRefreshTimer = 0.0f;
            path.clear();
            pathIndex = 0;
            choosePatrolDestination(maze);
        }
        else if (state == State::Stalk)
        {
            // Select another stalking position.
            if (!chooseStalkingDestination(maze, playerPosition))
            {
                state = State::Chase;

                path.clear();
                pathIndex = 0;
                pathRefreshTimer = 0.0f;
            }
        }
        else if (state == State::Patrol)
        {
            choosePatrolDestination(maze);
        }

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
        {
            std::uniform_real_distribution<float> pauseDuration(
                2.0f, 4.0f);

            patrolPauseTimer = pauseDuration(randomGenerator);
        }

        return false;
    }

    direction /= remaining;

    forward = glm::normalize(glm::vec3(
        direction.x, 0.0f, direction.y));

    const float speed =
    state == State::Chase
        ? SPRINTING_CHASE_SPEED
        : (state == State::Stalk
               ? STALK_SPEED
               : ((state == State::Investigate ||
                   state == State::Search)
                      ? INVESTIGATE_SPEED
                      : PATROL_SPEED));

    const float step = std::min(remaining, speed * deltaTime);

    const float nextX = position.x + direction.x * step;
    const float nextZ = position.z + direction.y * step;

    if (canOccupy(maze, nextX, position.z))
        position.x = nextX;

    if (canOccupy(maze, position.x, nextZ))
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
