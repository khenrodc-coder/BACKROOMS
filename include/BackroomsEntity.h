#pragma once

#include <functional>
#include <random>
#include <utility>
#include <vector>

#include <glm/glm.hpp>

class Maze;

class BackroomsEntity
{
public:
    bool initialize(const Maze &maze, const glm::vec3 &playerPosition,
                    unsigned int seed = 0);

    bool update(
        const Maze &maze,
        const glm::vec3 &playerPosition,
        float deltaTime,
        bool playerIsMoving,
        bool playerIsSprinting);

    const glm::vec3 &getPosition() const;
    const glm::vec3 &getForward() const;
    bool isActive() const;
    bool isChasing() const;
    void setFurnitureCollisionCheck(std::function<bool(float, float)> check);

private:
    enum class State
    {
        Patrol,
        Investigate,
        Chase,
        Search,
        Stalk
    };

    glm::vec3 position{0.0f};
    glm::vec3 forward{0.0f, 0.0f, -1.0f};

    // Stage 5.2 - Last location where the enemy heard the player.
    glm::vec3 investigatePosition{0.0f};

    float hearingRefreshTimer = 0.0f;
    float investigationTimeRemaining = 0.0f;

    glm::vec3 lastKnownPlayerPosition{0.0f};
    glm::vec3 searchPosition{0.0f};
    glm::vec3 stalkPosition{0.0f};

    float searchTimeRemaining = 0.0f;
    float stalkingDestinationTimer = 0.0f;

    State state = State::Patrol;
    bool active = false;

    std::mt19937 randomGenerator;
    std::function<bool(float, float)> furnitureCollisionCheck;

    std::vector<std::pair<int, int>> path;
    std::size_t pathIndex = 0;

    float pathRefreshTimer = 0.0f;
    float patrolPauseTimer = 0.0f;
    float attackCooldown = 0.0f;

    bool canOccupy(const Maze &maze, float x, float z) const;

    bool hasLineOfSight(
        const Maze &maze,
        const glm::vec3 &targetPosition) const;

    bool findPath(const Maze &maze, int startRow, int startCol,
                  int targetRow, int targetCol,
                  std::vector<std::pair<int, int>> &result) const;

    bool choosePatrolDestination(const Maze &maze);
    bool chooseSearchDestination(const Maze &maze);

    bool chooseStalkingDestination(
        const Maze &maze,
        const glm::vec3 &playerPosition);
    void refreshPath(const Maze &maze, const glm::vec3 &playerPosition);
};
