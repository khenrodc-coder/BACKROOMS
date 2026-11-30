#pragma once

#include <string>
#include <random>

#include "miniaudio.h"
#include "Maze.h"

class AudioManager
{
public:
    AudioManager();
    ~AudioManager();

    bool initialize(const std::string &audioDirectory);

    // Stage 4.7 - Update audio with maze wall awareness.
    void update(float deltaTime, const Maze &maze);

    // Stage 4.5 - Dynamic environmental ambience.
    void updateEnvironmentalAmbience(
        float deltaTime,
        float wallDensity);

    // Stage 6.2 - Enemy proximity ambience.
    void updateEnemyProximity(
        float deltaTime,
        float enemyDistance,
        bool enemyActive);

    // Stage 6.3 - One-shot enemy chase transition.
    void playChaseTransition();

    // Stage 6.4 - Dynamic heartbeat during enemy chase.
    void updateChaseHeartbeat(
        float deltaTime,
        float enemyDistance,
        bool enemyIsChasing);

    // Stage 4.3 - Player movement footsteps.
    void updatePlayerFootsteps(
        float deltaTime,
        bool isMoving,
        bool isSprinting);

    // Stage 4.4 - Stamina-based breathing.
    void updatePlayerBreathing(
        float deltaTime,
        bool isMoving,
        bool isSprinting,
        float staminaRatio);

    // Stage 4.1 - 3D audio listener.
    void setListenerPosition(float x, float y, float z);
    void setListenerDirection(float x, float y, float z);

    void setMasterVolume(float volume);
    void setAmbienceVolume(float volume);
    void setSFXVolume(float volume);

    void shutdown();

private:
    ma_engine engine;

    // Stage 4.2 - Stored 3D listener position.
    float listenerPositionX = 0.0f;
    float listenerPositionY = 0.0f;
    float listenerPositionZ = 0.0f;

    ma_sound roomHum;
    ma_sound fluorescentBuzz;
    ma_sound eventSound;
    ma_sound playerFootstepSound;

    // Stage 6.2 - Enemy proximity ambience.
    ma_sound enemyProximitySound;
    // Stage 6.3 - Enemy chase transition sound.
    ma_sound chaseTransitionSound;
    // Stage 6.4 - Enemy chase heartbeat.
    ma_sound chaseHeartbeatSound;

    // Stage 4.4 - Dual player breathing sounds.
    ma_sound playerBreathingNormalSound;
    ma_sound playerBreathingFastSound;

    bool engineInitialized = false;
    bool roomHumInitialized = false;
    bool fluorescentBuzzInitialized = false;
    bool eventSoundInitialized = false;
    bool playerFootstepInitialized = false;
    // Stage 6.2 - Enemy proximity ambience.
    bool enemyProximityInitialized = false;
    // Stage 6.3 - Enemy chase transition sound.
    bool chaseTransitionInitialized = false;
    // Stage 6.4 - Enemy chase heartbeat.
    bool chaseHeartbeatInitialized = false;
    bool playerBreathingNormalInitialized = false;
    bool playerBreathingFastInitialized = false;

    bool footstepsAvailable = false;
    bool distantNoiseAvailable = false;

    std::string footstepsPath;
    std::string distantNoisePath;

    float ambienceVolume = 0.35f;
    float sfxVolume = 0.65f;

    // Stage 6.2 - Smooth enemy proximity audio.
    float currentEnemyProximityVolume = 0.0f;
    float targetEnemyProximityVolume = 0.0f;
    // Stage 6.4 - Smooth heartbeat volume.
    float currentChaseHeartbeatVolume = 0.0f;
    float targetChaseHeartbeatVolume = 0.0f;

    // Stage 4.5 - Dynamic environmental audio levels.
    float currentRoomHumVolume = 0.35f;
    float targetRoomHumVolume = 0.35f;

    float currentFluorescentVolume = 0.2275f;
    float targetFluorescentVolume = 0.2275f;

    float eventTimer = 0.0f;
    float nextEventTime = 20.0f;

    // Stage 4.3 - Player footstep timing.
    float footstepTimer = 0.0f;
    float walkingFootstepInterval = 0.48f;
    float sprintingFootstepInterval = 0.32f;
    // Dual breathing volume and smooth transition.
    float currentBreathingVolume = 0.0f;
    float targetBreathingVolume = 0.0f;

    float currentFastBreathingBlend = 0.0f;
    float targetFastBreathingBlend = 0.0f;

    std::mt19937 randomGenerator;

    float randomInterval(float minimum, float maximum);
    // Stage 4.7 - Generate horror events with wall occlusion.
    void playRandomHorrorEvent(const Maze &maze);
};
