#pragma once

#include <memory>
#include <string>

#include <glad/gl.h>
#include <glm/glm.hpp>

enum class EntityAnimation
{
    Idle,
    Walk,
    Run,
    Attack,
    LookAround
};

class AnimatedModel
{
public:
    static constexpr unsigned int MAX_BONES = 80;

    AnimatedModel();
    ~AnimatedModel();

    AnimatedModel(const AnimatedModel &) = delete;
    AnimatedModel &operator=(const AnimatedModel &) = delete;

    AnimatedModel(AnimatedModel &&) noexcept;
    AnimatedModel &operator=(AnimatedModel &&) noexcept;

    bool load(const std::string &path);
    void unload();

    bool isLoaded() const;

    bool playAnimation(
        EntityAnimation animation,
        bool loop = true);

    void update(float deltaTime);

    void draw(
        unsigned int shader,
        const glm::vec3 &position,
        const glm::vec3 &scale,
        float rotationY = 0.0f) const;

    glm::vec3 getBoundsMin() const;
    glm::vec3 getAnimatedBoundsMin() const;
    glm::vec3 getBoundsMax() const;

    bool isAnimationPlaying() const;
    EntityAnimation getCurrentAnimation() const;

private:
    struct Impl;
    std::unique_ptr<Impl> implementation;
};

