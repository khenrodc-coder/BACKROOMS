#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include "AudioManager.h"

#include <iostream>
#include <filesystem>
#include <algorithm>
#include <cmath>

AudioManager::AudioManager()
    : randomGenerator(std::random_device{}())
{
}

AudioManager::~AudioManager()
{
    shutdown();
}

float AudioManager::randomInterval(float minimum, float maximum)
{
    std::uniform_real_distribution<float> distribution(
        minimum,
        maximum);

    return distribution(randomGenerator);
}

bool AudioManager::initialize(const std::string &audioDirectory)
{
    if (engineInitialized)
        return true;

    ma_result result = ma_engine_init(nullptr, &engine);

    if (result != MA_SUCCESS)
    {
        std::cerr
            << "[AUDIO ERROR] Failed to initialize miniaudio: "
            << ma_result_description(result)
            << std::endl;

        return false;
    }

    engineInitialized = true;

    std::cout << "[AUDIO] Miniaudio initialized successfully.\n";

    const std::string ambienceDirectory =
        audioDirectory + "/ambience/";

    const std::string sfxDirectory =
        audioDirectory + "/sfx/";

    const std::string roomHumPath =
        ambienceDirectory + "room_hum.wav";

    const std::string mainMenuMusicPath =
        audioDirectory + "/music/main_menu_bgm.mp3";

    // Stage 6.2 - Dedicated enemy proximity ambience.
    const std::string enemyProximityPath =
        ambienceDirectory + "enemy_proximity.mp3";
footstepsPath =
        sfxDirectory + "distant_footsteps.wav";

    distantNoisePath =
        sfxDirectory + "distant_noise.wav";

    // Stage 4.4 - Separate normal and fast player breathing.
    const std::string playerBreathingNormalPath =
        sfxDirectory + "player_breathing_normal.mp3";

    const std::string playerBreathingFastPath =
        sfxDirectory + "player_breathing_fast.mp3";

    // Separate sound used for the player's own footsteps.
    const std::string playerFootstepPath =
        sfxDirectory + "player_footstep.wav";
    // Stage 6.3 - Enemy chase transition sound.
    const std::string chaseTransitionPath =
        sfxDirectory + "mixkit-terror-transition.wav";
    // Stage 6.4 - Enemy chase heartbeat loop.
    const std::string chaseHeartbeatPath =
        sfxDirectory + "horror-suspense-hiding-heartbeat-loop.mp3";

    // Check optional audio assets.
    auto loadLoop = [&](const std::string &path,
                        ma_sound &sound,
                        bool &initialized,
                        float volume,
                        ma_uint32 soundFlags)
    {
        if (!std::filesystem::exists(path))
        {
            std::cerr
                << "[AUDIO WARNING] Missing sound: "
                << path
                << std::endl;

            return;
        }

        ma_result loadResult = ma_sound_init_from_file(
            &engine,
            path.c_str(),
            soundFlags,
            nullptr,
            nullptr,
            &sound);

        if (loadResult != MA_SUCCESS)
        {
            std::cerr
                << "[AUDIO WARNING] Could not load: "
                << path
                << " - "
                << ma_result_description(loadResult)
                << std::endl;

            return;
        }

        initialized = true;

        ma_sound_set_looping(&sound, MA_TRUE);
        ma_sound_set_volume(&sound, volume);

        ma_sound_start(&sound);

        std::cout
            << "[AUDIO] Playing ambience: "
            << path
            << std::endl;
    };

    // Main menu background music (loaded but started only when the menu is active).
    if (std::filesystem::exists(mainMenuMusicPath))
    {
        ma_result musicResult = ma_sound_init_from_file(
            &engine,
            mainMenuMusicPath.c_str(),
            MA_SOUND_FLAG_NO_SPATIALIZATION,
            nullptr,
            nullptr,
            &mainMenuMusic);

        if (musicResult == MA_SUCCESS)
        {
            mainMenuMusicInitialized = true;
            ma_sound_set_looping(&mainMenuMusic, MA_TRUE);
            ma_sound_set_volume(&mainMenuMusic, 0.45f);
            std::cout << "[AUDIO] Main menu music loaded: "
                      << mainMenuMusicPath << std::endl;
        }
        else
        {
            std::cerr << "[AUDIO WARNING] Could not load main menu music: "
                      << ma_result_description(musicResult) << std::endl;
        }
    }
    else
    {
        std::cerr << "[AUDIO WARNING] Missing main menu music: "
                  << mainMenuMusicPath << std::endl;
    }

    // Continuous room ambience.
    loadLoop(
        roomHumPath,
        roomHum,
        roomHumInitialized,
        ambienceVolume,
        0);

    // ============================================================
    // STAGE 6.2 - LOAD ENEMY PROXIMITY AMBIENCE
    // ============================================================

    loadLoop(
        enemyProximityPath,
        enemyProximitySound,
        enemyProximityInitialized,
        0.0f,
        MA_SOUND_FLAG_NO_SPATIALIZATION);
// ============================================================
    // STAGE 6.3 - LOAD ENEMY CHASE TRANSITION SOUND
    // ============================================================

    if (std::filesystem::exists(chaseTransitionPath))
    {
        ma_result chaseResult = ma_sound_init_from_file(
            &engine,
            chaseTransitionPath.c_str(),
            MA_SOUND_FLAG_NO_SPATIALIZATION,
            nullptr,
            nullptr,
            &chaseTransitionSound);

        if (chaseResult == MA_SUCCESS)
        {
            chaseTransitionInitialized = true;

            ma_sound_set_volume(
                &chaseTransitionSound,
                sfxVolume);

            std::cout
                << "[AUDIO] Chase transition loaded: "
                << chaseTransitionPath
                << std::endl;
        }
        else
        {
            std::cerr
                << "[AUDIO WARNING] Could not load chase transition: "
                << ma_result_description(chaseResult)
                << std::endl;
        }
    }
    else
    {
        std::cerr
            << "[AUDIO WARNING] Missing chase transition: "
            << chaseTransitionPath
            << std::endl;
    }
    // ============================================================
    // STAGE 6.4 - LOAD ENEMY CHASE HEARTBEAT
    // ============================================================

    if (std::filesystem::exists(chaseHeartbeatPath))
    {
        ma_result heartbeatResult = ma_sound_init_from_file(
            &engine,
            chaseHeartbeatPath.c_str(),
            MA_SOUND_FLAG_NO_SPATIALIZATION,
            nullptr,
            nullptr,
            &chaseHeartbeatSound);

        if (heartbeatResult == MA_SUCCESS)
        {
            chaseHeartbeatInitialized = true;

            ma_sound_set_looping(
                &chaseHeartbeatSound,
                MA_TRUE);

            // Start silent. The chase update will control its volume.
            ma_sound_set_volume(
                &chaseHeartbeatSound,
                0.0f);

            std::cout
                << "[AUDIO] Chase heartbeat loaded: "
                << chaseHeartbeatPath
                << std::endl;
        }
        else
        {
            std::cerr
                << "[AUDIO WARNING] Could not load chase heartbeat: "
                << ma_result_description(heartbeatResult)
                << std::endl;
        }
    }
    else
    {
        std::cerr
            << "[AUDIO WARNING] Missing chase heartbeat: "
            << chaseHeartbeatPath
            << std::endl;
    }
    footstepsAvailable =
        std::filesystem::exists(footstepsPath);

    distantNoiseAvailable =
        std::filesystem::exists(distantNoisePath);

    // ============================================================
    // STAGE 4.4 - LOAD NORMAL AND FAST PLAYER BREATHING
    // ============================================================

    auto loadBreathingSound = [&](const std::string &path,
                                  ma_sound &sound,
                                  bool &initialized)
    {
        if (!std::filesystem::exists(path))
        {
            std::cerr
                << "[AUDIO WARNING] Missing breathing sound: "
                << path
                << std::endl;

            return;
        }

        ma_result breathingResult = ma_sound_init_from_file(
            &engine,
            path.c_str(),
            0,
            nullptr,
            nullptr,
            &sound);

        if (breathingResult == MA_SUCCESS)
        {
            initialized = true;

            ma_sound_set_spatialization_enabled(
                &sound,
                MA_FALSE);

            ma_sound_set_looping(
                &sound,
                MA_TRUE);

            ma_sound_set_volume(
                &sound,
                0.0f);

            ma_sound_start(&sound);

            std::cout
                << "[AUDIO] Breathing loaded: "
                << path
                << std::endl;
        }
        else
        {
            std::cerr
                << "[AUDIO WARNING] Could not load breathing: "
                << path
                << " - "
                << ma_result_description(breathingResult)
                << std::endl;
        }
    };

    loadBreathingSound(
        playerBreathingNormalPath,
        playerBreathingNormalSound,
        playerBreathingNormalInitialized);

    loadBreathingSound(
        playerBreathingFastPath,
        playerBreathingFastSound,
        playerBreathingFastInitialized);

    // Load the player's footstep sound once.
    if (std::filesystem::exists(playerFootstepPath))
    {
        ma_result footstepResult = ma_sound_init_from_file(
            &engine,
            playerFootstepPath.c_str(),
            0,
            nullptr,
            nullptr,
            &playerFootstepSound);

        if (footstepResult == MA_SUCCESS)
        {
            playerFootstepInitialized = true;

            ma_sound_set_spatialization_enabled(
                &playerFootstepSound,
                MA_TRUE);

            ma_sound_set_volume(
                &playerFootstepSound,
                sfxVolume * 0.75f);

            std::cout
                << "[AUDIO] Player footsteps loaded successfully.\n";
        }
        else
        {
            std::cerr
                << "[AUDIO WARNING] Could not load player footsteps: "
                << ma_result_description(footstepResult)
                << std::endl;
        }
    }
    else
    {
        std::cerr
            << "[AUDIO WARNING] Missing player footstep sound: "
            << playerFootstepPath
            << std::endl;
    }

    if (!footstepsAvailable)
    {
        std::cerr
            << "[AUDIO WARNING] Missing sound: "
            << footstepsPath
            << std::endl;
    }

    if (!distantNoiseAvailable)
    {
        std::cerr
            << "[AUDIO WARNING] Missing sound: "
            << distantNoisePath
            << std::endl;
    }

    eventTimer = 0.0f;
    nextEventTime = randomInterval(18.0f, 35.0f);

    return true;
}

// ============================================================
// STAGE 4.3 - PLAYER FOOTSTEP PLAYBACK
// ============================================================

void AudioManager::updatePlayerFootsteps(
    float deltaTime,
    bool isMoving,
    bool isSprinting)
{
    if (!engineInitialized || !playerFootstepInitialized)
        return;

    // Do not generate footsteps when the player is standing still.
    if (!isMoving)
    {
        footstepTimer = 0.0f;
        return;
    }

    // Choose the interval based on player movement speed.
    const float interval = isSprinting
                               ? sprintingFootstepInterval
                               : walkingFootstepInterval;

    footstepTimer += deltaTime;

    if (footstepTimer < interval)
        return;

    footstepTimer = 0.0f;

    // Keep the sound source positioned at the player's feet.
    ma_sound_set_position(
        &playerFootstepSound,
        listenerPositionX,
        0.0f,
        listenerPositionZ);

    // Restart the short footstep sample.
    ma_sound_stop(&playerFootstepSound);

    ma_sound_seek_to_pcm_frame(
        &playerFootstepSound,
        0);

    ma_sound_start(&playerFootstepSound);
}

// ============================================================
// STAGE 4.4 - STAMINA-BASED PLAYER BREATHING
// ============================================================

// ============================================================
// STAGE 4.4 - DUAL STAMINA-BASED PLAYER BREATHING
// ============================================================

void AudioManager::updatePlayerBreathing(
    float deltaTime,
    bool isMoving,
    bool isSprinting,
    float staminaRatio)
{
    if (!engineInitialized ||
        (!playerBreathingNormalInitialized &&
         !playerBreathingFastInitialized))
    {
        return;
    }

    // Keep stamina within the valid 0.0 to 1.0 range.
    staminaRatio = std::clamp(
        staminaRatio,
        0.0f,
        1.0f);

    // Calculate breathing intensity.
    float targetIntensity = 0.08f;

    if (isMoving)
        targetIntensity = 0.16f;

    if (isSprinting)
        targetIntensity = 0.38f;

    // Exhaustion makes breathing heavier.
    const float exhaustion = 1.0f - staminaRatio;

    targetIntensity += exhaustion * 0.30f;

    targetIntensity = std::clamp(
        targetIntensity,
        0.0f,
        0.65f);

    targetBreathingVolume = targetIntensity;

    // Smoothly adjust overall breathing volume.
    const float smoothingSpeed =
        targetBreathingVolume > currentBreathingVolume
            ? 2.5f
            : 1.2f;

    currentBreathingVolume +=
        (targetBreathingVolume - currentBreathingVolume) *
        (std::min)(1.0f, deltaTime * smoothingSpeed);

    // Sprinting or low stamina increases fast breathing.
    targetFastBreathingBlend = isSprinting
                                   ? 1.0f
                                   : std::clamp(
                                         (0.40f - staminaRatio) / 0.30f,
                                         0.0f,
                                         1.0f);

    // Smoothly crossfade between normal and fast breathing.
    currentFastBreathingBlend +=
        (targetFastBreathingBlend - currentFastBreathingBlend) *
        (std::min)(1.0f, deltaTime * 2.0f);

    const float breathingVolume =
        currentBreathingVolume * sfxVolume;

    if (playerBreathingNormalInitialized &&
        playerBreathingFastInitialized)
    {
        ma_sound_set_volume(
            &playerBreathingNormalSound,
            breathingVolume * (1.0f - currentFastBreathingBlend));

        ma_sound_set_volume(
            &playerBreathingFastSound,
            breathingVolume * currentFastBreathingBlend);
    }
    else if (playerBreathingNormalInitialized)
    {
        ma_sound_set_volume(
            &playerBreathingNormalSound,
            breathingVolume);
    }
    else if (playerBreathingFastInitialized)
    {
        ma_sound_set_volume(
            &playerBreathingFastSound,
            breathingVolume);
    }
}

// ============================================================
// STAGE 4.5 - DYNAMIC ENVIRONMENTAL AMBIENCE
// ============================================================

void AudioManager::updateEnvironmentalAmbience(
    float deltaTime,
    float wallDensity)
{
    if (!engineInitialized)
        return;

    // Keep wall density within 0.0 to 1.0.
    wallDensity = std::clamp(
        wallDensity,
        0.0f,
        1.0f);

    // Enclosed areas produce a stronger room hum.
    targetRoomHumVolume =
        ambienceVolume *
        (0.85f + wallDensity * 0.30f);
// Smooth transitions between environmental sound levels.
    const float transitionSpeed = 1.5f;

    const float blend = (std::min)(1.0f,
                                   deltaTime * transitionSpeed);

    currentRoomHumVolume +=
        (targetRoomHumVolume - currentRoomHumVolume) * blend;
// Apply the updated levels to initialized sounds.
    if (roomHumInitialized)
    {
        ma_sound_set_volume(
            &roomHum,
            currentRoomHumVolume);
    }
}

// ============================================================
// STAGE 6.2 - ENEMY PROXIMITY AUDIO
// ============================================================

void AudioManager::updateEnemyProximity(
    float deltaTime,
    float enemyDistance,
    bool enemyActive)
{
    if (!engineInitialized || !enemyProximityInitialized)
        return;

    // Enemy presence becomes noticeable within 18 world units.
    // Maximum intensity occurs within 3 world units.
    float proximity = 0.0f;

    if (enemyActive)
    {
        proximity = std::clamp(
            (18.0f - enemyDistance) / 15.0f,
            0.0f,
            1.0f);
    }

    // Smoothstep creates a gradual, natural intensity curve.
    proximity =
        proximity * proximity *
        (3.0f - 2.0f * proximity);

    // Respect the user's ambience volume setting.
    targetEnemyProximityVolume =
        ambienceVolume * 1.0f * proximity;

    // Smoothly fade the sound in and out.
    const float transitionSpeed = 1.8f;

    const float blend = std::clamp(
        deltaTime * transitionSpeed,
        0.0f,
        1.0f);

    currentEnemyProximityVolume +=
        (targetEnemyProximityVolume -
         currentEnemyProximityVolume) *
        blend;

    ma_sound_set_volume(
        &enemyProximitySound,
        currentEnemyProximityVolume);

    // TEMPORARY DEBUG - Stage 6.2
    static float debugTimer = 0.0f;
    debugTimer += deltaTime;

    if (debugTimer >= 1.0f)
    {
        debugTimer = 0.0f;

        std::cout
            << "[PROXIMITY DEBUG] Active: " << enemyActive
            << " | Distance: " << enemyDistance
            << " | Target Volume: " << targetEnemyProximityVolume
            << " | Current Volume: " << currentEnemyProximityVolume
            << " | Playing: "
            << ma_sound_is_playing(&enemyProximitySound)
            << std::endl;
    }
}

void AudioManager::update(float deltaTime, const Maze &maze)
{
    if (!engineInitialized)
        return;

    eventTimer += deltaTime;

    if (eventTimer >= nextEventTime)
    {
        eventTimer = 0.0f;

        // Stage 4.6 - More unpredictable horror event timing.
        nextEventTime =
            randomInterval(14.0f, 42.0f);

        playRandomHorrorEvent(maze);
    }
}

// ============================================================
// STAGE 4.1 - 3D AUDIO LISTENER
// ============================================================

void AudioManager::setListenerPosition(
    float x,
    float y,
    float z)
{
    // Store the player's current position.
    listenerPositionX = x;
    listenerPositionY = y;
    listenerPositionZ = z;

    if (!engineInitialized)
        return;

    ma_engine_listener_set_position(
        &engine,
        0,
        x,
        y,
        z);
}

void AudioManager::setListenerDirection(
    float x,
    float y,
    float z)
{
    if (!engineInitialized)
        return;

    ma_engine_listener_set_direction(
        &engine,
        0,
        x,
        y,
        z);
}
// ============================================================
// STAGE 4.7 - COUNT WALLS BETWEEN PLAYER AND SOUND
// ============================================================

static int countWallsBetween(
    const Maze &maze,
    float startX,
    float startZ,
    float endX,
    float endZ)
{
    int startCol = maze.worldToCol(startX);
    int startRow = maze.worldToRow(startZ);

    int endCol = maze.worldToCol(endX);
    int endRow = maze.worldToRow(endZ);

    int deltaCol = std::abs(endCol - startCol);
    int deltaRow = std::abs(endRow - startRow);

    int stepCol = startCol < endCol ? 1 : -1;
    int stepRow = startRow < endRow ? 1 : -1;

    int error = deltaCol - deltaRow;
    int wallCount = 0;

    int currentCol = startCol;
    int currentRow = startRow;

    while (currentCol != endCol || currentRow != endRow)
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

        // Do not count the sound source's own cell.
        if (currentCol == endCol && currentRow == endRow)
            break;

        if (!maze.isWalkable(currentRow, currentCol))
            ++wallCount;
    }

    return wallCount;
}

void AudioManager::playRandomHorrorEvent(const Maze &maze)
{

    if (!engineInitialized)
        return;

    if (!footstepsAvailable && !distantNoiseAvailable)
        return;

    // Do not interrupt an event that is already playing.
    if (eventSoundInitialized)
    {
        if (ma_sound_is_playing(&eventSound))
            return;

        ma_sound_uninit(&eventSound);
        eventSoundInitialized = false;
    }

    bool playFootsteps = false;

    if (footstepsAvailable && distantNoiseAvailable)
    {
        playFootsteps =
            randomInterval(0.0f, 1.0f) < 0.65f;
    }
    else
    {
        playFootsteps = footstepsAvailable;
    }

    const std::string &selectedPath =
        playFootsteps ? footstepsPath : distantNoisePath;

    ma_result result = ma_sound_init_from_file(
        &engine,
        selectedPath.c_str(),
        0,
        nullptr,
        nullptr,
        &eventSound);

    if (result != MA_SUCCESS)
    {
        std::cerr
            << "[AUDIO WARNING] Could not load event: "
            << selectedPath
            << std::endl;

        return;
    }

    eventSoundInitialized = true;

    // Enable 3D positioning for this horror sound.
    ma_sound_set_spatialization_enabled(
        &eventSound,
        MA_TRUE);

    // Choose a random direction and distance around the player.
    const float angle =
        randomInterval(0.0f, 6.2831853f);

    // Stage 4.6 - Vary the distance of distant horror sounds.
    const float distance =
        randomInterval(5.0f, 17.0f);

    const float sourceX =
        listenerPositionX + std::cos(angle) * distance;

    const float sourceY =
        listenerPositionY;

    const float sourceZ =
        listenerPositionZ + std::sin(angle) * distance;

    // Place the sound in the 3D world.
    ma_sound_set_position(
        &eventSound,
        sourceX,
        sourceY,
        sourceZ);

    // Stage 4.6 - Randomize the intensity of distant horror sounds.
    const float eventVolume =
        randomInterval(0.45f, 0.85f);

    // ========================================================
    // STAGE 4.7 - APPLY MAZE WALL AUDIO OCCLUSION
    // ========================================================

    const int obstructingWalls = countWallsBetween(
        maze,
        listenerPositionX,
        listenerPositionZ,
        sourceX,
        sourceZ);

    // Each wall reduces the sound's volume.
    const float wallAttenuation =
        std::pow(0.55f, static_cast<float>(obstructingWalls));

    // Combine randomized intensity and wall attenuation.
    const float finalEventVolume =
        sfxVolume *
        eventVolume *
        wallAttenuation;

    ma_sound_set_volume(
        &eventSound,
        finalEventVolume);

    std::cout
        << "[AUDIO OCCLUSION] Walls: "
        << obstructingWalls
        << " | Attenuation: "
        << wallAttenuation
        << std::endl;

    ma_sound_start(&eventSound);

    std::cout
        << "[AUDIO EVENT] "
        << (playFootsteps ? "Distant footsteps" : "Distant noise")
        << " at 3D position: "
        << sourceX << ", "
        << sourceY << ", "
        << sourceZ
        << std::endl;
}

void AudioManager::setMasterVolume(float volume)
{
    if (!engineInitialized)
        return;

    ma_engine_set_volume(
        &engine,
        std::clamp(volume, 0.0f, 1.0f));
}

void AudioManager::setAmbienceVolume(float volume)
{
    ambienceVolume = std::clamp(volume, 0.0f, 1.0f);

    if (roomHumInitialized)
    {
        ma_sound_set_volume(
            &roomHum,
            ambienceVolume);
    }
}

void AudioManager::setMainMenuMusicEnabled(bool enabled)
{
    if (!engineInitialized)
        return;

    if (enabled)
    {
if (mainMenuMusicInitialized && !ma_sound_is_playing(&mainMenuMusic))
        {
            ma_sound_seek_to_pcm_frame(&mainMenuMusic, 0);
            ma_sound_start(&mainMenuMusic);
            std::cout << "[AUDIO] Main menu music started." << std::endl;
        }
    }
    else
    {
        if (mainMenuMusicInitialized && ma_sound_is_playing(&mainMenuMusic))
        {
            ma_sound_stop(&mainMenuMusic);
            ma_sound_seek_to_pcm_frame(&mainMenuMusic, 0);
            std::cout << "[AUDIO] Main menu music stopped." << std::endl;
        }
}
}

// ============================================================
// STAGE 6.3 - PLAY ENEMY CHASE TRANSITION
// ============================================================

void AudioManager::playChaseTransition()
{
    if (!engineInitialized || !chaseTransitionInitialized)
        return;

    // Do not restart the sound if it is already playing.
    if (ma_sound_is_playing(&chaseTransitionSound))
        return;

    ma_sound_set_volume(
        &chaseTransitionSound,
        sfxVolume);

    ma_sound_seek_to_pcm_frame(
        &chaseTransitionSound,
        0);

    ma_sound_start(&chaseTransitionSound);

    std::cout
        << "[AUDIO] Enemy chase transition triggered.\n";
}

// ============================================================
// STAGE 6.4 - DYNAMIC HEARTBEAT DURING ENEMY CHASE
// ============================================================

void AudioManager::updateChaseHeartbeat(
    float deltaTime,
    float enemyDistance,
    bool enemyIsChasing)
{
    if (!engineInitialized || !chaseHeartbeatInitialized)
        return;

    if (enemyIsChasing)
    {
        // Start the heartbeat when the enemy begins chasing.
        if (!ma_sound_is_playing(&chaseHeartbeatSound))
        {
            ma_sound_seek_to_pcm_frame(
                &chaseHeartbeatSound,
                0);

            ma_sound_start(&chaseHeartbeatSound);
        }

        // Heartbeat intensity increases as the enemy approaches.
        float proximity = std::clamp(
            (18.0f - enemyDistance) / 15.0f,
            0.0f,
            1.0f);

        proximity =
            proximity * proximity *
            (3.0f - 2.0f * proximity);

        // Keep the heartbeat audible throughout a chase.
        targetChaseHeartbeatVolume =
            sfxVolume * (0.25f + 0.75f * proximity);
    }
    else
    {
        // Fade the heartbeat out when the chase ends.
        targetChaseHeartbeatVolume = 0.0f;
    }

    const float transitionSpeed =
        enemyIsChasing ? 3.5f : 2.0f;

    const float blend = std::clamp(
        deltaTime * transitionSpeed,
        0.0f,
        1.0f);

    currentChaseHeartbeatVolume +=
        (targetChaseHeartbeatVolume -
         currentChaseHeartbeatVolume) *
        blend;

    ma_sound_set_volume(
        &chaseHeartbeatSound,
        currentChaseHeartbeatVolume);

    // Stop and reset after the fade-out finishes.
    if (!enemyIsChasing &&
        currentChaseHeartbeatVolume < 0.005f)
    {
        currentChaseHeartbeatVolume = 0.0f;
        targetChaseHeartbeatVolume = 0.0f;

        ma_sound_set_volume(
            &chaseHeartbeatSound,
            0.0f);

        if (ma_sound_is_playing(&chaseHeartbeatSound))
        {
            ma_sound_stop(&chaseHeartbeatSound);

            ma_sound_seek_to_pcm_frame(
                &chaseHeartbeatSound,
                0);
        }
    }
}

void AudioManager::setSFXVolume(float volume)
{
    sfxVolume = std::clamp(volume, 0.0f, 1.0f);

    // Reserved for individual sound effects.
    // Master volume remains independently adjustable.
}

void AudioManager::shutdown()
{
    if (!engineInitialized)
        return;

    if (mainMenuMusicInitialized)
    {
        ma_sound_uninit(&mainMenuMusic);
        mainMenuMusicInitialized = false;
    }

    if (roomHumInitialized)
    {
        ma_sound_uninit(&roomHum);
        roomHumInitialized = false;
    }

    // Stage 6.2 - Clean up enemy proximity ambience.
    if (enemyProximityInitialized)
    {
        ma_sound_uninit(&enemyProximitySound);
        enemyProximityInitialized = false;
    }

    // Stage 6.3 - Clean up enemy chase transition sound.
    if (chaseTransitionInitialized)
    {
        ma_sound_uninit(&chaseTransitionSound);
        chaseTransitionInitialized = false;
    }

    // Stage 6.4 - Clean up enemy chase heartbeat.
    if (chaseHeartbeatInitialized)
    {
        ma_sound_uninit(&chaseHeartbeatSound);
        chaseHeartbeatInitialized = false;
    }
if (eventSoundInitialized)
    {
        ma_sound_uninit(&eventSound);
        eventSoundInitialized = false;
    }

    // Stage 4.3 - Clean up player footsteps.
    if (playerFootstepInitialized)
    {
        ma_sound_uninit(&playerFootstepSound);
        playerFootstepInitialized = false;
    }

    // Stage 4.4 - Clean up normal player breathing.
    if (playerBreathingNormalInitialized)
    {
        ma_sound_uninit(&playerBreathingNormalSound);
        playerBreathingNormalInitialized = false;
    }

    // Stage 4.4 - Clean up fast player breathing.
    if (playerBreathingFastInitialized)
    {
        ma_sound_uninit(&playerBreathingFastSound);
        playerBreathingFastInitialized = false;
    }

    ma_engine_uninit(&engine);

    engineInitialized = false;

    std::cout << "[AUDIO] Audio system shut down.\n";
}
