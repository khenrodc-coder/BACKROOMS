#pragma once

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

    // Returns true once when the entity successfully attacks the player.
    bool update(const Maze &maze, const glm::vec3 &playerPosition,
                float deltaTime);

    const glm::vec3 &getPosition() const;
    const glm::vec3 &getForward() const;
    bool isActive() const;
    bool isChasing() const;

private:
    enum class State
    {
        Patrol,
        Chase
    };

    glm::vec3 position{0.0f};
    glm::vec3 forward{0.0f, 0.0f, -1.0f};

    State state = State::Patrol;
    bool active = false;

    std::mt19937 randomGenerator;

    std::vector<std::pair<int, int>> path;
    std::size_t pathIndex = 0;

    float pathRefreshTimer = 0.0f;
    float attackCooldown = 0.0f;

    bool hasLineOfSight(
        const Maze &maze,
        const glm::vec3 &targetPosition) const;

    bool findPath(const Maze &maze, int startRow, int startCol,
                  int targetRow, int targetCol,
                  std::vector<std::pair<int, int>> &result) const;

    bool choosePatrolDestination(const Maze &maze);
    void refreshPath(const Maze &maze, const glm::vec3 &playerPosition);
};
