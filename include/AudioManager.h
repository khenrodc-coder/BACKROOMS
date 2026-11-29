#pragma once

#include <string>
#include <random>

#include "miniaudio.h"

class AudioManager
{
public:
    AudioManager();
    ~AudioManager();

    bool initialize(const std::string &audioDirectory);

    void update(float deltaTime);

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
    ma_sound eventSound; // Add this

    bool engineInitialized = false;
    bool roomHumInitialized = false;
    bool fluorescentBuzzInitialized = false;
    bool eventSoundInitialized = false; // Add this

    bool footstepsAvailable = false;
    bool distantNoiseAvailable = false;

    std::string footstepsPath;
    std::string distantNoisePath;

    float ambienceVolume = 0.35f;
    float sfxVolume = 0.65f;

    float eventTimer = 0.0f;
    float nextEventTime = 20.0f;

    std::mt19937 randomGenerator;

    float randomInterval(float minimum, float maximum);
    void playRandomHorrorEvent();
};
