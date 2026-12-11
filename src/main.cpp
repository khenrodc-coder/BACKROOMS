
#include <iostream>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <array>
#include <stdexcept>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <stb_image.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Maze.h"
#include "AudioManager.h"
#include "BackroomsEntity.h"
#include "FurnitureModel.h"
#include "AnimatedModel.h"

#ifndef BACKROOMS_ASSET_DIR
#define BACKROOMS_ASSET_DIR "assets"
#endif

const unsigned int WIDTH = 1280;
const unsigned int HEIGHT = 720;

// ============================================================
// CAMERA SETTINGS
// ============================================================

glm::vec3 cameraPosition(0.0f, 1.6f, 8.0f);
glm::vec3 cameraFront(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp(0.0f, 1.0f, 0.0f);

float cameraYaw = -90.0f;
float cameraPitch = 0.0f;

float mouseSensitivity = 0.10f;
float movementSpeed = 4.0f;
float sprintSpeed = 8.0f;

float lastX = WIDTH / 2.0f;
float lastY = HEIGHT / 2.0f;

bool firstMouse = true;
bool flashlightEnabled = true;
bool flashlightKeyPressed = false;

unsigned int VAO = 0;
unsigned int VBO = 0;

GLFWwindow *window = nullptr;
Maze maze;
BackroomsEntity backroomsEntity;
AnimatedModel entityAnimatedModel;
float entityModelScale = 1.0f;
float playerHealth = 100.0f;
float playerStamina = 100.0f;
const float MAX_PLAYER_HEALTH = 100.0f;
const float MAX_PLAYER_STAMINA = 100.0f;
const float STAMINA_DRAIN_RATE = 32.0f;
const float STAMINA_REGEN_RATE = 22.0f;
const float MIN_STAMINA_TO_SPRINT = 1.0f;
bool playerIsSprinting = false;
bool playerIsMoving = false;
bool gameOver = false;

// ============================================================
// STAGE 6 - INVENTORY AND SURVIVAL
// ============================================================

enum class PickupType
{
    Medkit,
    Battery
};

struct SurvivalPickup
{
    PickupType type;
    glm::vec3 position;
    bool collected = false;
};

std::vector<SurvivalPickup> survivalPickups;

// ============================================================
// STAGE 8.8 - GLOBAL OFFICE FURNITURE PLACEMENTS
// ============================================================

struct FurniturePlacement
{
    FurnitureModel *model = nullptr;
    glm::vec3 position{0.0f};
    glm::vec3 scale{1.0f};
    float rotationY = 0.0f;
};

std::vector<FurniturePlacement> officeFurniture;
int medkitCount = 0;
int batteryCount = 0;
bool inventoryOpen = false;

float flashlightBattery = 100.0f;
const float MAX_FLASHLIGHT_BATTERY = 100.0f;
const float FLASHLIGHT_DRAIN_RATE = 100.0f / 300.0f;
const float MEDKIT_HEAL_AMOUNT = 45.0f;
const float BATTERY_RESTORE_AMOUNT = 55.0f;

bool inventoryKeyWasPressed = false;
bool interactKeyWasPressed = false;
bool medkitKeyWasPressed = false;
bool batteryKeyWasPressed = false;

// ============================================================
// STAGE 7 - KEYCARD AND ESCAPE OBJECTIVES
// ============================================================

glm::vec3 keycardPosition(0.0f);
glm::vec3 exitPosition(0.0f);

bool keycardCollected = false;
bool victory = false;

const float KEYCARD_INTERACTION_DISTANCE = 2.4f;
const float EXIT_INTERACTION_DISTANCE = 2.8f;

// Main menu and pause menu states.
bool mainMenuActive = true;
bool pauseMenuActive = false;
bool optionsMenuActive = false;
bool controlsFromPause = false;
int optionsSelection = 0;
int optionsPage = 0; // 0=Options, 1=Controls, 2=Resolution, 3=Graphics
int mainMenuSelection = 0;
int pauseMenuSelection = 0;

// Edge detection prevents a held key from skipping multiple menu options.
bool upKeyWasPressed = false;
bool downKeyWasPressed = false;
bool enterKeyWasPressed = false;
bool escapeKeyWasPressed = false;
bool restartKeyWasPressed = false;

// Damage feedback timers.
float damageFlashTimer = 0.0f;
constexpr float DAMAGE_FLASH_DURATION = 0.38f;

// ============================================================
// STAGE 6.1 - DYNAMIC PSYCHOLOGICAL TENSION
// ============================================================

float psychologicalTension = 0.0f;
// ============================================================
// STAGE 6.3 - ENEMY CHASE TRANSITION TRACKING
// ============================================================

bool wasEnemyChasing = false;

unsigned int hudVAO = 0;
unsigned int hudVBO = 0;
unsigned int hudShader = 0;
unsigned int flashlightHudTexture = 0;

// Native Windows font atlas resources (separate from the HUD rectangle renderer).
struct HudFontGlyph
{
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 0.0f;
    float v1 = 0.0f;
    float advance = 0.0f;
};

std::array<HudFontGlyph, 95> hudFontGlyphs{};
unsigned int hudFontTexture = 0;
unsigned int hudFontVAO = 0;
unsigned int hudFontVBO = 0;
unsigned int hudFontShader = 0;
float hudFontLineHeight = 1.0f;
float hudFontAscent = 1.0f;

// ============================================================
// 3D WALL GRAFFITI RENDERER (independent of HUD resources).
struct GraffitiGlyph
{
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 0.0f;
    float v1 = 0.0f;
    float advance = 0.0f;
};

std::array<GraffitiGlyph, 95> graffitiGlyphs{};
unsigned int graffitiAtlasTexture = 0;
std::array<GraffitiGlyph, 95> menuGraffitiGlyphs{};
unsigned int menuGraffitiAtlasTexture = 0;
unsigned int menuGraffitiSolidTexture = 0;
unsigned int menuWarningTexture = 0;
unsigned int menuWarningShader = 0;
unsigned int menuWarningVAO = 0;
unsigned int menuWarningVBO = 0;
unsigned int graffitiVAO = 0;
unsigned int graffitiVBO = 0;
unsigned int graffitiShader = 0;
glm::vec3 graffitiWallPosition(0.0f);
glm::vec3 graffitiWallNormal(0.0f, 0.0f, 1.0f);
glm::vec3 graffitiWallRight(1.0f, 0.0f, 0.0f);
bool graffitiWallConfigured = false;
unsigned int pngWallDecalShader = 0;
unsigned int pngWallDecalTexture = 0;
unsigned int pngWallDecalVAO = 0;
unsigned int pngWallDecalVBO = 0;
int pngWallDecalWidth = 0;
int pngWallDecalHeight = 0;
// STAGE 3.6 - FRAMEBUFFER POST-PROCESSING RESOURCES
// ============================================================

unsigned int postProcessVAO = 0;
unsigned int postProcessVBO = 0;
unsigned int postProcessShader = 0;

unsigned int sceneFramebuffer = 0;
unsigned int sceneColorTexture = 0;
unsigned int sceneDepthBuffer = 0;

int sceneFramebufferWidth = 0;
int sceneFramebufferHeight = 0;

// Window resize tracking for the scene framebuffer.
int pendingFramebufferWidth = 0;
int pendingFramebufferHeight = 0;
bool sceneFramebufferResizePending = false;

unsigned int wallpaperTexture = 0;
unsigned int carpetTexture = 0;
unsigned int ceilingTexture = 0;
unsigned int lightTexture = 0;

// Positions of all fluorescent ceiling lights.
std::vector<glm::vec3> ceilingLightPositions;

const int MAX_CEILING_LIGHTS = 32;

// ============================================================
// STAGE 5 - RANDOM HORROR EVENTS
// ============================================================

std::mt19937 horrorRandomGenerator{std::random_device{}()};

float horrorEventTimer = 0.0f;
float nextHorrorEventTime = 25.0f;

float lightFlickerTimer = 0.0f;
float blackoutTimer = 0.0f;
float silhouetteTimer = 0.0f;

glm::vec3 horrorSilhouettePosition(0.0f);
bool horrorSilhouetteActive = false;

float randomHorrorFloat(float minimum, float maximum)
{
    std::uniform_real_distribution<float> distribution(minimum, maximum);
    return distribution(horrorRandomGenerator);
}

int randomHorrorInt(int minimum, int maximum)
{
    std::uniform_int_distribution<int> distribution(minimum, maximum);
    return distribution(horrorRandomGenerator);
}

// ============================================================
// STAGE 2.1 - DETERMINISTIC ENVIRONMENTAL SURFACE VARIATION
// ============================================================

glm::vec3 getSurfaceTint(
    int row,
    int col,
    std::uint32_t salt,
    float minimumTint,
    float maximumTint)
{
    auto calculateChannel = [&](std::uint32_t channel)
    {
        std::uint32_t hash =
            static_cast<std::uint32_t>(row) * 0x8DA6B343u;

        hash ^=
            static_cast<std::uint32_t>(col) * 0xD8163841u;

        hash ^= salt;
        hash ^= channel * 0xCB1AB31Fu;

        // Mix the hash to produce stable pseudo-random values.
        hash ^= hash >> 16;
        hash *= 0x7FEB352Du;
        hash ^= hash >> 15;
        hash *= 0x846CA68Bu;
        hash ^= hash >> 16;

        const float variation =
            static_cast<float>(hash & 0x00FFFFFFu) /
            16777215.0f;

        return minimumTint +
               variation * (maximumTint - minimumTint);
    };

    return glm::vec3(
        calculateChannel(0u),
        calculateChannel(1u),
        calculateChannel(2u));
}

bool placeDistantSilhouette()
{
    std::vector<glm::vec3> candidates;

    const glm::vec3 flatForward = glm::normalize(
        glm::vec3(cameraFront.x, 0.0f, cameraFront.z));

    for (int row = 0; row < maze.getHeight(); ++row)
    {
        for (int col = 0; col < maze.getWidth(); ++col)
        {
            if (!maze.isWalkable(row, col))
                continue;

            const auto cell = maze.cellToWorld(row, col);
            const glm::vec3 candidate(cell.first, 0.0f, cell.second);
            const glm::vec3 offset = candidate - cameraPosition;
            const float distance = glm::length(offset);

            if (distance < 8.0f || distance > 17.0f)
                continue;

            const glm::vec3 direction = glm::normalize(offset);
            if (glm::dot(flatForward, direction) < 0.35f)
                continue;

            candidates.push_back(candidate);
        }
    }

    if (candidates.empty())
        return false;

    const int index = randomHorrorInt(
        0, static_cast<int>(candidates.size()) - 1);

    horrorSilhouettePosition = candidates[index];
    horrorSilhouetteActive = true;
    silhouetteTimer = randomHorrorFloat(2.0f, 3.8f);
    return true;
}

void triggerRandomHorrorEvent()
{
    // 0 = electrical flicker, 1 = sudden blackout, 2 = distant silhouette.
    const int eventType = randomHorrorInt(0, 2);

    if (eventType == 0)
    {
        lightFlickerTimer = randomHorrorFloat(1.0f, 1.8f);
        std::cout << "[HORROR EVENT] The fluorescent lights are malfunctioning.\n";
    }
    else if (eventType == 1)
    {
        blackoutTimer = randomHorrorFloat(1.5f, 2.7f);
        std::cout << "[HORROR EVENT] The lights suddenly went out.\n";
    }
    else
    {
        if (placeDistantSilhouette())
        {
            std::cout << "[HORROR EVENT] Something moved in the distance...\n";
        }
        else
        {
            // If no suitable cell is in front of the player, use a brief flicker.
            lightFlickerTimer = 1.2f;
            std::cout << "[HORROR EVENT] A distant presence was felt.\n";
        }
    }

    horrorEventTimer = 0.0f;
    nextHorrorEventTime = randomHorrorFloat(22.0f, 40.0f);
}

void updateHorrorEvents(float deltaTime)
{
    horrorEventTimer += deltaTime;

    lightFlickerTimer = std::max(0.0f, lightFlickerTimer - deltaTime);
    blackoutTimer = std::max(0.0f, blackoutTimer - deltaTime);

    if (silhouetteTimer > 0.0f)
    {
        silhouetteTimer = std::max(0.0f, silhouetteTimer - deltaTime);
        if (silhouetteTimer <= 0.0f)
            horrorSilhouetteActive = false;
    }

    if (horrorEventTimer >= nextHorrorEventTime)
        triggerRandomHorrorEvent();
}

float getHorrorLightingMultiplier(float time)
{
    if (blackoutTimer > 0.0f)
        return 0.035f;

    if (lightFlickerTimer > 0.0f)
    {
        const float pulse = std::sin(time * 48.0f);
        const float stutter = std::sin(time * 91.0f);

        if (pulse > 0.55f || stutter < -0.82f)
            return 0.12f;

        return 0.48f;
    }

    return 1.0f;
}
// ============================================================
// FLUORESCENT LIGHT SETTINGS
// ============================================================

float calculateFluorescentIntensity(float time)
{
    // Subtle electrical fluctuations.
    float intensity =
        0.93f +
        std::sin(time * 2.1f) * 0.025f +
        std::sin(time * 5.7f) * 0.015f;

    // Occasional fluorescent electrical flicker.
    float cycle = std::fmod(time, 11.0f);

    if (cycle > 5.0f && cycle < 5.12f)
    {
        intensity = 0.30f;
    }
    else if (cycle >= 5.12f && cycle < 5.17f)
    {
        intensity = 0.65f;
    }
    else if (cycle >= 5.17f && cycle < 5.23f)
    {
        intensity = 0.40f;
    }

    return glm::clamp(intensity, 0.25f, 1.0f);
}

// ============================================================
// SHADER FILE LOADER
// ============================================================

std::string loadFile(const std::string &path)
{
    std::ifstream file(path);

    if (!file.is_open())
        throw std::runtime_error("Cannot open file: " + path);

    std::stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

// ============================================================
// SHADER COMPILATION
// ============================================================

unsigned int compileShader(
    unsigned int type,
    const std::string &source)
{
    unsigned int shader = glCreateShader(type);

    const char *sourcePointer = source.c_str();

    glShaderSource(shader, 1, &sourcePointer, nullptr);
    glCompileShader(shader);

    int success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        char infoLog[2048];

        glGetShaderInfoLog(
            shader,
            sizeof(infoLog),
            nullptr,
            infoLog);

        glDeleteShader(shader);

        throw std::runtime_error(
            std::string("Shader compilation failed:\n") + infoLog);
    }

    return shader;
}

// ============================================================
// CREATE SHADER PROGRAM
// ============================================================

unsigned int createShaderProgram()
{
    std::string vertexSource = loadFile(
        std::string(BACKROOMS_ASSET_DIR) +
        "/shaders/basic.vert");

    std::string fragmentSource = loadFile(
        std::string(BACKROOMS_ASSET_DIR) +
        "/shaders/basic.frag");

    unsigned int vertexShader =
        compileShader(GL_VERTEX_SHADER, vertexSource);

    unsigned int fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    unsigned int program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);

    glLinkProgram(program);

    int success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    if (!success)
    {
        char infoLog[2048];

        glGetProgramInfoLog(
            program,
            sizeof(infoLog),
            nullptr,
            infoLog);

        glDeleteProgram(program);

        throw std::runtime_error(
            std::string("Shader linking failed:\n") + infoLog);
    }

    return program;
}

// ============================================================
// CREATE ANIMATED ENTITY SHADER
// ============================================================

unsigned int createEntityShaderProgram()
{
    std::string vertexSource = loadFile(
        std::string(BACKROOMS_ASSET_DIR) +
        "/shaders/entity.vert");

    std::string fragmentSource = loadFile(
        std::string(BACKROOMS_ASSET_DIR) +
        "/shaders/basic.frag");

    unsigned int vertexShader =
        compileShader(GL_VERTEX_SHADER, vertexSource);

    unsigned int fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    unsigned int program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    int success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    if (!success)
    {
        char infoLog[2048];
        glGetProgramInfoLog(program, sizeof(infoLog), nullptr, infoLog);
        glDeleteProgram(program);

        throw std::runtime_error(
            std::string("Entity shader linking failed:\n") + infoLog);
    }

    GLuint blockIndex =
        glGetUniformBlockIndex(program, "BoneMatrices");

    if (blockIndex == GL_INVALID_INDEX)
    {
        glDeleteProgram(program);
        throw std::runtime_error(
            "Entity shader BoneMatrices block was not found.");
    }

    glUniformBlockBinding(program, blockIndex, 0);

    return program;
}
// ============================================================
// CUBE GEOMETRY
// Position XYZ + Normal XYZ + Texture UV
// ============================================================

void addFace(
    std::vector<float> &vertices,
    glm::vec3 a,
    glm::vec3 b,
    glm::vec3 c,
    glm::vec3 d,
    glm::vec3 normal)
{
    const glm::vec2 uvA(0.0f, 0.0f);
    const glm::vec2 uvB(1.0f, 0.0f);
    const glm::vec2 uvC(1.0f, 1.0f);
    const glm::vec2 uvD(0.0f, 1.0f);

    const glm::vec3 points[] =
        {
            a, b, c,
            a, c, d};

    const glm::vec2 uvs[] =
        {
            uvA, uvB, uvC,
            uvA, uvC, uvD};

    for (int i = 0; i < 6; ++i)
    {
        vertices.push_back(points[i].x);
        vertices.push_back(points[i].y);
        vertices.push_back(points[i].z);

        vertices.push_back(normal.x);
        vertices.push_back(normal.y);
        vertices.push_back(normal.z);

        vertices.push_back(uvs[i].x);
        vertices.push_back(uvs[i].y);
    }
}

void setupGeometry()
{
    std::vector<float> vertices;

    float n = -0.5f;
    float p = 0.5f;

    // Front
    addFace(
        vertices,
        {n, n, p}, {p, n, p},
        {p, p, p}, {n, p, p},
        {0, 0, 1});

    // Back
    addFace(
        vertices,
        {p, n, n}, {n, n, n},
        {n, p, n}, {p, p, n},
        {0, 0, -1});

    // Left
    addFace(
        vertices,
        {n, n, n}, {n, n, p},
        {n, p, p}, {n, p, n},
        {-1, 0, 0});

    // Right
    addFace(
        vertices,
        {p, n, p}, {p, n, n},
        {p, p, n}, {p, p, p},
        {1, 0, 0});

    // Top
    addFace(
        vertices,
        {n, p, p}, {p, p, p},
        {p, p, n}, {n, p, n},
        {0, 1, 0});

    // Bottom
    addFace(
        vertices,
        {n, n, n}, {p, n, n},
        {p, n, p}, {n, n, p},
        {0, -1, 0});

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(float),
        vertices.data(),
        GL_STATIC_DRAW);

    const GLsizei stride = 8 * sizeof(float);

    // Position
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        stride, (void *)0);

    glEnableVertexAttribArray(0);

    // Normal
    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE,
        stride, (void *)(3 * sizeof(float)));

    glEnableVertexAttribArray(1);

    // Texture coordinates
    glVertexAttribPointer(
        2, 2, GL_FLOAT, GL_FALSE,
        stride, (void *)(6 * sizeof(float)));

    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

// ============================================================
// 24-BIT BMP TEXTURE LOADER
// ============================================================

unsigned int loadBMPTexture(const std::string &path)
{
    std::ifstream file(path, std::ios::binary);

    if (!file)
        throw std::runtime_error("Cannot open texture: " + path);

    unsigned char header[54] = {};

    file.read(
        reinterpret_cast<char *>(header),
        sizeof(header));

    if (!file || header[0] != 'B' || header[1] != 'M')
        throw std::runtime_error("Invalid BMP texture: " + path);

    auto readU32 = [&header](int offset) -> std::uint32_t
    {
        return static_cast<std::uint32_t>(header[offset]) |
               (static_cast<std::uint32_t>(header[offset + 1]) << 8) |
               (static_cast<std::uint32_t>(header[offset + 2]) << 16) |
               (static_cast<std::uint32_t>(header[offset + 3]) << 24);
    };

    auto readU16 = [&header](int offset) -> std::uint16_t
    {
        return static_cast<std::uint16_t>(header[offset]) |
               (static_cast<std::uint16_t>(header[offset + 1]) << 8);
    };

    const std::uint32_t dataOffset = readU32(10);
    const int width = static_cast<int>(readU32(18));
    const int height = static_cast<int>(readU32(22));
    const std::uint16_t bitsPerPixel = readU16(28);
    const std::uint32_t compression = readU32(30);

    if (width <= 0 ||
        height <= 0 ||
        bitsPerPixel != 24 ||
        compression != 0)
    {
        throw std::runtime_error(
            "Texture must be an uncompressed 24-bit BMP: " + path);
    }

    const std::size_t rowStride =
        (static_cast<std::size_t>(width) * 3 + 3) &
        ~std::size_t(3);

    std::vector<unsigned char> pixels(
        rowStride * static_cast<std::size_t>(height));

    file.seekg(
        static_cast<std::streamoff>(dataOffset),
        std::ios::beg);

    file.read(
        reinterpret_cast<char *>(pixels.data()),
        static_cast<std::streamsize>(pixels.size()));

    if (!file)
        throw std::runtime_error("Could not read BMP pixels: " + path);

    unsigned int texture = 0;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGB,
        width,
        height,
        0,
        GL_BGR,
        GL_UNSIGNED_BYTE,
        pixels.data());

    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_REPEAT);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_REPEAT);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR_MIPMAP_LINEAR);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

void loadEnvironmentTextures()
{
    const std::string texturePath =
        std::string(BACKROOMS_ASSET_DIR) + "/textures/";

    wallpaperTexture =
        loadBMPTexture(texturePath + "wallpaper.bmp");

    carpetTexture =
        loadBMPTexture(texturePath + "carpet.bmp");

    ceilingTexture =
        loadBMPTexture(texturePath + "ceiling.bmp");

    lightTexture =
        loadBMPTexture(texturePath + "light.bmp");

    std::cout << "Environment textures loaded successfully.\n";
}

// ============================================================
// DRAW CUBE
// ============================================================

void drawCube(
    unsigned int shader,
    glm::vec3 position,
    glm::vec3 scale,
    glm::vec3 color,
    unsigned int texture,
    glm::vec2 textureRepeat,
    bool emissive = false,
    int surfaceType = 0,
    float rotationY = 0.0f)
{
    // Cache uniform locations instead of looking them up
    // every time a cube is rendered.
    static unsigned int cachedShader = 0;

    static GLint modelLocation = -1;
    static GLint objectColorLocation = -1;
    static GLint textureRepeatLocation = -1;
    static GLint emissiveLocation = -1;
    static GLint surfaceTypeLocation = -1;

    // Refresh the cache only if the shader changes.
    if (cachedShader != shader)
    {
        cachedShader = shader;

        modelLocation =
            glGetUniformLocation(shader, "model");

        objectColorLocation =
            glGetUniformLocation(shader, "objectColor");

        textureRepeatLocation =
            glGetUniformLocation(shader, "textureRepeat");

        emissiveLocation =
            glGetUniformLocation(shader, "isEmissive");

        surfaceTypeLocation =
            glGetUniformLocation(shader, "surfaceType");
    }

    glm::mat4 model(1.0f);

    model = glm::translate(model, position);

    model = glm::rotate(
        model,
        glm::radians(rotationY),
        glm::vec3(0.0f, 1.0f, 0.0f));

    model = glm::scale(model, scale);

    glUniformMatrix4fv(
        modelLocation,
        1,
        GL_FALSE,
        glm::value_ptr(model));

    glUniform3fv(
        objectColorLocation,
        1,
        glm::value_ptr(color));

    glUniform2fv(
        textureRepeatLocation,
        1,
        glm::value_ptr(textureRepeat));

    glUniform1i(
        emissiveLocation,
        emissive ? 1 : 0);

    glUniform1i(
        surfaceTypeLocation,
        surfaceType);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

// ============================================================
// STAGE 6 - INVENTORY AND SURVIVAL HELPERS
// ============================================================

void spawnSurvivalPickups()
{
    survivalPickups.clear();

    std::vector<std::pair<int, int>> availableCells;

    for (int row = 0; row < maze.getHeight(); ++row)
    {
        for (int col = 0; col < maze.getWidth(); ++col)
        {
            if (!maze.isWalkable(row, col))
                continue;

            const auto world = maze.cellToWorld(row, col);

            if (!maze.canOccupy(world.first, world.second))
                continue;

            // Keep the starting cell clear so the player does not collect
            // everything immediately after starting or restarting.
            if (row == 1 && col == 1)
                continue;

            availableCells.emplace_back(row, col);
        }
    }

    std::shuffle(
        availableCells.begin(),
        availableCells.end(),
        horrorRandomGenerator);

    const int medkitAmount = std::min(3, static_cast<int>(availableCells.size()));
    const int batteryAmount = std::min(
        3,
        std::max(0, static_cast<int>(availableCells.size()) - medkitAmount));

    int cellIndex = 0;

    for (int i = 0; i < medkitAmount; ++i)
    {
        const auto cell = availableCells[cellIndex++];
        const auto world = maze.cellToWorld(cell.first, cell.second);

        survivalPickups.push_back({PickupType::Medkit,
                                   glm::vec3(world.first, 0.34f, world.second),
                                   false});
    }

    for (int i = 0; i < batteryAmount; ++i)
    {
        const auto cell = availableCells[cellIndex++];
        const auto world = maze.cellToWorld(cell.first, cell.second);

        survivalPickups.push_back({PickupType::Battery,
                                   glm::vec3(world.first, 0.30f, world.second),
                                   false});
    }

    std::cout << "[SURVIVAL] Spawned "
              << medkitAmount << " medkits and "
              << batteryAmount << " batteries.\\n";
}
// ============================================================
// STAGE 7 - SPAWN KEYCARD AND EXIT
// ============================================================

void spawnEscapeObjectives()
{
    keycardCollected = false;
    victory = false;

    std::vector<std::pair<int, int>> candidates;

    for (int row = 0; row < maze.getHeight(); ++row)
    {
        for (int col = 0; col < maze.getWidth(); ++col)
        {
            if (!maze.isWalkable(row, col))
                continue;

            const auto world = maze.cellToWorld(row, col);

            if (!maze.canOccupy(world.first, world.second))
                continue;

            // Keep objectives away from the starting cell.
            if (row == 1 && col == 1)
                continue;

            // Avoid placing objectives directly on survival supplies.
            bool overlapsPickup = false;

            for (const SurvivalPickup &pickup : survivalPickups)
            {
                const float dx = world.first - pickup.position.x;
                const float dz = world.second - pickup.position.z;

                if ((dx * dx + dz * dz) < 4.0f * 4.0f)
                {
                    overlapsPickup = true;
                    break;
                }
            }

            if (!overlapsPickup)
                candidates.emplace_back(row, col);
        }
    }

    if (candidates.size() < 2)
    {
        std::cout << "[OBJECTIVE WARNING] Not enough free maze cells.\n";
        return;
    }

    std::shuffle(
        candidates.begin(),
        candidates.end(),
        horrorRandomGenerator);

    int keycardIndex = -1;

    // Find a keycard location away from the entrance.
    for (int i = 0; i < static_cast<int>(candidates.size()); ++i)
    {
        const auto &cell = candidates[i];

        const int distanceFromStart =
            std::abs(cell.first - 1) +
            std::abs(cell.second - 1);

        if (distanceFromStart >= 6)
        {
            keycardIndex = i;
            break;
        }
    }

    if (keycardIndex < 0)
        keycardIndex = 0;

    const auto keycardCell = candidates[keycardIndex];
    const auto keycardWorld =
        maze.cellToWorld(keycardCell.first, keycardCell.second);

    keycardPosition = glm::vec3(
        keycardWorld.first,
        0.42f,
        keycardWorld.second);

    int exitIndex = -1;

    // Place the exit far from both the entrance and keycard.
    for (int i = 0; i < static_cast<int>(candidates.size()); ++i)
    {
        if (i == keycardIndex)
            continue;

        const auto &cell = candidates[i];

        const int distanceFromStart =
            std::abs(cell.first - 1) +
            std::abs(cell.second - 1);

        const int distanceFromKeycard =
            std::abs(cell.first - keycardCell.first) +
            std::abs(cell.second - keycardCell.second);

        if (distanceFromStart >= 12 &&
            distanceFromKeycard >= 8)
        {
            exitIndex = i;
            break;
        }
    }

    // Fallback in case the generated maze has unusual dimensions.
    if (exitIndex < 0)
    {
        float greatestDistance = -1.0f;

        for (int i = 0; i < static_cast<int>(candidates.size()); ++i)
        {
            if (i == keycardIndex)
                continue;

            const auto world = maze.cellToWorld(
                candidates[i].first,
                candidates[i].second);

            const float dx = world.first - keycardPosition.x;
            const float dz = world.second - keycardPosition.z;
            const float distance = dx * dx + dz * dz;

            if (distance > greatestDistance)
            {
                greatestDistance = distance;
                exitIndex = i;
            }
        }
    }

    const auto exitCell = candidates[exitIndex];
    const auto exitWorld =
        maze.cellToWorld(exitCell.first, exitCell.second);

    exitPosition = glm::vec3(
        exitWorld.first,
        0.0f,
        exitWorld.second);

    std::cout << "[OBJECTIVE] Find the missing keycard.\n";
    std::cout << "[OBJECTIVE] Locate the locked emergency exit.\n";
}

// ============================================================
// STAGE 8.5 - OFFICE FURNITURE FOOTPRINT VALIDATION
// ============================================================

bool isFurnitureFootprintClear(
    float centerX,
    float centerZ,
    float halfWidth,
    float halfDepth,
    float rotationY)
{
    const float radians = glm::radians(rotationY);

    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);

    for (float localX = -halfWidth;
         localX <= halfWidth + 0.001f;
         localX += 0.5f)
    {
        for (float localZ = -halfDepth;
             localZ <= halfDepth + 0.001f;
             localZ += 0.5f)
        {
            const float worldX =
                centerX + localX * cosine + localZ * sine;

            const float worldZ =
                centerZ - localX * sine + localZ * cosine;

            if (!maze.canOccupy(worldX, worldZ))
                return false;
        }
    }

    return true;
}

// ============================================================
// STAGE 8.8 - PLAYER VS OFFICE FURNITURE COLLISION
// ============================================================

bool canPlayerOccupyFurnitureSpace(float playerX, float playerZ, float playerRadius = 0.35f)
{
    for (const FurniturePlacement &furniture : officeFurniture)
    {
        if (furniture.model == nullptr ||
            !furniture.model->isLoaded())
        {
            continue;
        }

        const glm::vec3 boundsMin =
            furniture.model->getBoundsMin();

        const glm::vec3 boundsMax =
            furniture.model->getBoundsMax();

        // Match the horizontal centering used by FurnitureModel::draw().
        const float centerX =
            (boundsMin.x + boundsMax.x) * 0.5f;

        const float centerZ =
            (boundsMin.z + boundsMax.z) * 0.5f;

        const float halfWidth =
            (boundsMax.x - boundsMin.x) *
            furniture.scale.x * 0.5f;

        const float halfDepth =
            (boundsMax.z - boundsMin.z) *
            furniture.scale.z * 0.5f;

        const float radians =
            glm::radians(furniture.rotationY);

        const float cosine = std::cos(radians);
        const float sine = std::sin(radians);

        // Convert the player's position into furniture-local space.
        const float dx = playerX - furniture.position.x;
        const float dz = playerZ - furniture.position.z;

        const float localX =
            dx * cosine - dz * sine;

        const float localZ =
            dx * sine + dz * cosine;

        // Account for the player's collision radius.
        const float closestX =
            std::clamp(
                localX,
                -halfWidth,
                halfWidth);

        const float closestZ =
            std::clamp(
                localZ,
                -halfDepth,
                halfDepth);

        const float differenceX = localX - closestX;
        const float differenceZ = localZ - closestZ;

        if (differenceX * differenceX +
                differenceZ * differenceZ <
            playerRadius * playerRadius)
        {
            return false;
        }
    }

    return true;
}

// ============================================================
// STAGE 8.5 - KEEP FURNITURE AWAY FROM GAMEPLAY OBJECTS
// ============================================================

bool isFurnitureLocationSafe(
    const glm::vec3 &position,
    float minimumDistance)
{
    const float minimumDistanceSquared =
        minimumDistance * minimumDistance;

    auto tooClose = [&](const glm::vec3 &other)
    {
        const float dx = position.x - other.x;
        const float dz = position.z - other.z;

        return dx * dx + dz * dz <
               minimumDistanceSquared;
    };

    if (tooClose(cameraPosition))
        return false;

    if (backroomsEntity.isActive() &&
        tooClose(backroomsEntity.getPosition()))
    {
        return false;
    }

    for (const SurvivalPickup &pickup : survivalPickups)
    {
        if (!pickup.collected && tooClose(pickup.position))
            return false;
    }

    if (tooClose(exitPosition))
        return false;

    // Keep new furniture away from previously placed furniture.
    for (const FurniturePlacement &furniture : officeFurniture)
    {
        if (tooClose(furniture.position))
            return false;
    }

    return true;
}

// ============================================================
// STAGE 8.5 - PLACE ONE COMPLETE OFFICE WORKSTATION
// ============================================================

bool placeOfficeWorkstation(
    FurnitureModel &desk,
    FurnitureModel &cabinet,
    FurnitureModel &chair,
    std::vector<FurniturePlacement> &placements)
{
    placements.clear();

    if (!desk.isLoaded() ||
        !cabinet.isLoaded() ||
        !chair.isLoaded())
    {
        std::cout
            << "[FURNITURE WARNING] "
            << "One or more furniture models are unavailable."
            << std::endl;

        return false;
    }

    std::vector<std::pair<int, int>> candidates;

    for (int row = 3; row < maze.getHeight() - 3; ++row)
    {
        for (int col = 3; col < maze.getWidth() - 3; ++col)
        {
            if (!maze.isWalkable(row, col))
                continue;

            const auto world = maze.cellToWorld(row, col);

            if (maze.canOccupy(world.first, world.second))
                candidates.emplace_back(row, col);
        }
    }

    std::shuffle(
        candidates.begin(),
        candidates.end(),
        horrorRandomGenerator);
    // Place a maximum of three complete workstations.
    for (const auto &cell : candidates)
    {
        if (placements.size() >= 9)
            break;

        const auto world = maze.cellToWorld(
            cell.first,
            cell.second);

        const float deskX = world.first;
        const float deskZ = world.second;

        // Try both workstation orientations.
        for (float rotation : {0.0f, 90.0f})
        {
            const float radians = glm::radians(rotation);

            const float cosine = std::cos(radians);
            const float sine = std::sin(radians);

            // Chair tucked underneath the desk.
            const float chairX =
                deskX + 0.0f * cosine + 0.10f * sine;

            const float chairZ =
                deskZ - 0.0f * sine + 0.10f * cosine;

            // Filing cabinet beside the desk.
            const float cabinetX =
                deskX + 1.45f * cosine - 0.15f * sine;

            const float cabinetZ =
                deskZ - 1.45f * sine - 0.15f * cosine;

            const glm::vec3 deskPosition(deskX, 0.0f, deskZ);
            const glm::vec3 chairPosition(chairX, 0.0f, chairZ);
            const glm::vec3 cabinetPosition(
                cabinetX, 0.0f, cabinetZ);

            // Keep the workstation away from important locations.
            if (!isFurnitureLocationSafe(deskPosition, 4.5f) ||
                !isFurnitureLocationSafe(chairPosition, 2.5f) ||
                !isFurnitureLocationSafe(cabinetPosition, 2.5f))
            {
                continue;
            }

            if (!isFurnitureFootprintClear(
                    deskX, deskZ, 1.05f, 1.05f, rotation))
            {
                continue;
            }

            if (!isFurnitureFootprintClear(
                    chairX, chairZ, 0.55f, 0.55f, rotation))
            {
                continue;
            }

            if (!isFurnitureFootprintClear(
                    cabinetX, cabinetZ, 0.45f, 0.65f, rotation))
            {
                continue;
            }

            // All three pieces fit. Save their positions.
            placements.push_back({&desk,
                                  deskPosition,
                                  glm::vec3(1.0f),
                                  rotation});

            placements.push_back({&chair,
                                  chairPosition,
                                  glm::vec3(1.0f),
                                  rotation});

            placements.push_back({&cabinet,
                                  cabinetPosition,
                                  glm::vec3(1.0f),
                                  rotation});

            std::cout
                << "[FURNITURE] Office workstation placed."
                << std::endl;

            std::cout
                << "[FURNITURE] Position: "
                << deskX << ", " << deskZ
                << " | Rotation: " << rotation
                << std::endl;

            break;
        }
    }

    if (placements.empty())
    {
        std::cout
            << "[FURNITURE WARNING] "
            << "No suitable open area found for a workstation."
            << std::endl;

        return false;
    }

    std::cout
        << "[FURNITURE] Total workstations placed: "
        << placements.size() / 3
        << std::endl;

    return true;
}

int findNearbyPickup()
{
    int nearestIndex = -1;
    float nearestDistanceSquared = 2.4f * 2.4f;

    for (int i = 0; i < static_cast<int>(survivalPickups.size()); ++i)
    {
        const SurvivalPickup &pickup = survivalPickups[i];

        if (pickup.collected)
            continue;

        const float dx = pickup.position.x - cameraPosition.x;
        const float dz = pickup.position.z - cameraPosition.z;
        const float distanceSquared = dx * dx + dz * dz;

        if (distanceSquared < nearestDistanceSquared)
        {
            nearestDistanceSquared = distanceSquared;
            nearestIndex = i;
        }
    }

    return nearestIndex;
}

void collectNearbyPickup()
{
    const int pickupIndex = findNearbyPickup();

    if (pickupIndex < 0)
    {
        std::cout << "[SURVIVAL] No item nearby.\\n";
        return;
    }

    SurvivalPickup &pickup = survivalPickups[pickupIndex];
    pickup.collected = true;

    if (pickup.type == PickupType::Medkit)
    {
        ++medkitCount;
        std::cout << "[INVENTORY] Medkit collected. Medkits: "
                  << medkitCount << "\\n";
    }
    else
    {
        ++batteryCount;
        std::cout << "[INVENTORY] Battery collected. Batteries: "
                  << batteryCount << "\\n";
    }
}
// ============================================================
// STAGE 7 - HANDLE KEYCARD AND EXIT INTERACTIONS
// ============================================================

void handleNearbyInteraction()
{
    const float keycardDx = keycardPosition.x - cameraPosition.x;
    const float keycardDz = keycardPosition.z - cameraPosition.z;

    const float keycardDistanceSquared =
        keycardDx * keycardDx + keycardDz * keycardDz;

    const float exitDx = exitPosition.x - cameraPosition.x;
    const float exitDz = exitPosition.z - cameraPosition.z;

    const float exitDistanceSquared =
        exitDx * exitDx + exitDz * exitDz;

    // Collect the keycard first when the player is close enough.
    if (!keycardCollected &&
        keycardDistanceSquared <=
            KEYCARD_INTERACTION_DISTANCE * KEYCARD_INTERACTION_DISTANCE)
    {
        keycardCollected = true;

        std::cout << "\n[OBJECTIVE COMPLETE] Keycard acquired!\n";
        std::cout << "[OBJECTIVE] Find the emergency exit.\n";
        return;
    }

    // Interact with the emergency exit.
    if (exitDistanceSquared <=
        EXIT_INTERACTION_DISTANCE * EXIT_INTERACTION_DISTANCE)
    {
        if (!keycardCollected)
        {
            std::cout << "[EXIT] LOCKED. You need the keycard.\n";
            return;
        }

        victory = true;
        playerIsSprinting = false;

        std::cout << "\n====================================\n";
        std::cout << "       YOU ESCAPED THE BACKROOMS\n";
        std::cout << "====================================\n";

        return;
    }

    // If neither objective is nearby, preserve Stage 6 pickup behavior.
    collectNearbyPickup();
}
void useMedkit()
{
    if (medkitCount <= 0)
    {
        std::cout << "[INVENTORY] You do not have a medkit.\\n";
        return;
    }

    if (playerHealth >= MAX_PLAYER_HEALTH)
    {
        std::cout << "[INVENTORY] Your health is already full.\\n";
        return;
    }

    --medkitCount;
    playerHealth = std::min(
        MAX_PLAYER_HEALTH,
        playerHealth + MEDKIT_HEAL_AMOUNT);

    std::cout << "[SURVIVAL] Medkit used. Health: "
              << static_cast<int>(playerHealth)
              << "/100. Medkits left: " << medkitCount << "\\n";
}

void useBattery()
{
    if (batteryCount <= 0)
    {
        std::cout << "[INVENTORY] You do not have a battery.\\n";
        return;
    }

    if (flashlightBattery >= MAX_FLASHLIGHT_BATTERY)
    {
        std::cout << "[INVENTORY] Flashlight battery is already full.\\n";
        return;
    }

    --batteryCount;
    flashlightBattery = std::min(
        MAX_FLASHLIGHT_BATTERY,
        flashlightBattery + BATTERY_RESTORE_AMOUNT);

    std::cout << "[SURVIVAL] Battery used. Flashlight charge: "
              << static_cast<int>(flashlightBattery)
              << "%. Batteries left: " << batteryCount << "\\n";
}

void updateFlashlightBattery(float deltaTime)
{
    if (!flashlightEnabled)
        return;

    flashlightBattery = std::max(
        0.0f,
        flashlightBattery - FLASHLIGHT_DRAIN_RATE * deltaTime);

    if (flashlightBattery <= 0.0f)
    {
        flashlightEnabled = false;
        std::cout << "[SURVIVAL] Flashlight battery depleted. Find a battery.\\n";
    }
}

void renderSurvivalPickups(unsigned int shader)
{
    for (const SurvivalPickup &pickup : survivalPickups)
    {
        if (pickup.collected)
            continue;

        if (pickup.type == PickupType::Medkit)
        {
            // Red medical case with a bright white medical cross.
            drawCube(
                shader,
                pickup.position,
                {0.48f, 0.34f, 0.38f},
                {0.90f, 0.035f, 0.025f},
                lightTexture,
                {1.0f, 1.0f},
                true);

            drawCube(
                shader,
                pickup.position + glm::vec3(0.0f, 0.18f, 0.0f),
                {0.12f, 0.025f, 0.30f},
                {1.0f, 1.0f, 1.0f},
                lightTexture,
                {1.0f, 1.0f},
                true);

            drawCube(
                shader,
                pickup.position + glm::vec3(0.0f, 0.18f, 0.0f),
                {0.30f, 0.025f, 0.12f},
                {1.0f, 1.0f, 1.0f},
                lightTexture,
                {1.0f, 1.0f},
                true);
        }
        else
        {
            // Cyan battery pack with a small raised positive terminal.
            drawCube(
                shader,
                pickup.position,
                {0.28f, 0.48f, 0.28f},
                {0.025f, 0.72f, 1.0f},
                lightTexture,
                {1.0f, 1.0f},
                true);

            drawCube(
                shader,
                pickup.position + glm::vec3(0.0f, 0.25f, 0.0f),
                {0.13f, 0.06f, 0.16f},
                {0.75f, 0.90f, 1.0f},
                lightTexture,
                {1.0f, 1.0f},
                true);
        }
    }
}
// ============================================================
// STAGE 7 - RENDER KEYCARD AND EXIT
// ============================================================

void renderEscapeObjectives(unsigned int shader)
{
    // Render the keycard until the player collects it.
    if (!keycardCollected)
    {
        // Glowing green keycard.
        drawCube(
            shader,
            keycardPosition,
            {0.52f, 0.09f, 0.34f},
            {0.05f, 0.95f, 0.30f},
            lightTexture,
            {1.0f, 1.0f},
            true);

        // Small golden identification stripe.
        drawCube(
            shader,
            keycardPosition + glm::vec3(0.0f, 0.055f, 0.0f),
            {0.20f, 0.025f, 0.24f},
            {1.0f, 0.78f, 0.20f},
            lightTexture,
            {1.0f, 1.0f},
            true);
    }

    // Emergency exit remains visible throughout the run.
    const glm::vec3 doorColor = keycardCollected
                                    ? glm::vec3(0.04f, 0.75f, 0.20f)
                                    : glm::vec3(0.75f, 0.035f, 0.025f);

    // Main door panel.
    drawCube(
        shader,
        exitPosition + glm::vec3(0.0f, 1.25f, 0.0f),
        {1.25f, 2.5f, 0.18f},
        doorColor,
        lightTexture,
        {1.0f, 1.0f},
        true);

    // Door frame.
    drawCube(
        shader,
        exitPosition + glm::vec3(-0.72f, 1.30f, 0.0f),
        {0.14f, 2.65f, 0.28f},
        {0.35f, 0.32f, 0.25f},
        lightTexture,
        {1.0f, 1.0f},
        true);

    drawCube(
        shader,
        exitPosition + glm::vec3(0.72f, 1.30f, 0.0f),
        {0.14f, 2.65f, 0.28f},
        {0.35f, 0.32f, 0.25f},
        lightTexture,
        {1.0f, 1.0f},
        true);

    // Small status light above the door.
    drawCube(
        shader,
        exitPosition + glm::vec3(0.0f, 2.85f, 0.0f),
        {0.30f, 0.13f, 0.22f},
        doorColor,
        lightTexture,
        {1.0f, 1.0f},
        true);
}

// ============================================================
// CAMERA FRUSTUM CULLING
// ============================================================

void extractFrustumPlanes(
    const glm::mat4 &viewProjection,
    glm::vec4 planes[6])
{
    // Left plane.
    planes[0] = glm::vec4(
        viewProjection[0][3] + viewProjection[0][0],
        viewProjection[1][3] + viewProjection[1][0],
        viewProjection[2][3] + viewProjection[2][0],
        viewProjection[3][3] + viewProjection[3][0]);

    // Right plane.
    planes[1] = glm::vec4(
        viewProjection[0][3] - viewProjection[0][0],
        viewProjection[1][3] - viewProjection[1][0],
        viewProjection[2][3] - viewProjection[2][0],
        viewProjection[3][3] - viewProjection[3][0]);

    // Bottom plane.
    planes[2] = glm::vec4(
        viewProjection[0][3] + viewProjection[0][1],
        viewProjection[1][3] + viewProjection[1][1],
        viewProjection[2][3] + viewProjection[2][1],
        viewProjection[3][3] + viewProjection[3][1]);

    // Top plane.
    planes[3] = glm::vec4(
        viewProjection[0][3] - viewProjection[0][1],
        viewProjection[1][3] - viewProjection[1][1],
        viewProjection[2][3] - viewProjection[2][1],
        viewProjection[3][3] - viewProjection[3][1]);

    // Near plane.
    planes[4] = glm::vec4(
        viewProjection[0][3] + viewProjection[0][2],
        viewProjection[1][3] + viewProjection[1][2],
        viewProjection[2][3] + viewProjection[2][2],
        viewProjection[3][3] + viewProjection[3][2]);

    // Far plane.
    planes[5] = glm::vec4(
        viewProjection[0][3] - viewProjection[0][2],
        viewProjection[1][3] - viewProjection[1][2],
        viewProjection[2][3] - viewProjection[2][2],
        viewProjection[3][3] - viewProjection[3][2]);

    // Normalize all six planes.
    for (int i = 0; i < 6; ++i)
    {
        float normalLength =
            glm::length(glm::vec3(planes[i]));

        if (normalLength > 0.0f)
            planes[i] /= normalLength;
    }
}

bool isSphereVisible(
    const glm::vec4 planes[6],
    const glm::vec3 &center,
    float radius)
{
    for (int i = 0; i < 6; ++i)
    {
        float distance =
            glm::dot(
                glm::vec3(planes[i]),
                center) +
            planes[i].w;

        if (distance < -radius)
            return false;
    }

    return true;
}

// ============================================================
// BACKROOMS ENVIRONMENT
// ============================================================

float calculateCeilingLightFlicker(glm::vec3 position, float time)
{
    const float lightPhase =
        position.x * 1.73f + position.z * 2.41f;

    const float lampSeed = std::floor(lightPhase * 17.0f);

    const float seedSpeed = lampSeed * 0.137f;
    const float seedPeriod = lampSeed * 0.071f;

    const float eventPeriod =
        7.0f + (seedPeriod - std::floor(seedPeriod)) * 3.0f;

    const float eventValue =
        time * (1.0f + (seedSpeed - std::floor(seedSpeed)) * 0.35f)
        + lampSeed * 2.71f;

    const float eventCycle =
        eventValue - eventPeriod * std::floor(eventValue / eventPeriod);

    float flicker = 1.0f;

    if (eventCycle < 0.045f)
        flicker = 0.025f;
    else if (eventCycle < 0.085f)
        flicker = 0.30f;
    else if (eventCycle < 0.12f)
        flicker = 0.82f;
    else if (eventCycle < 0.15f)
        flicker = 0.12f;

    flicker *= 1.0f + std::sin(time * 21.0f + lightPhase) * 0.025f;

    return flicker;
}

void renderRoom(
    unsigned int shader,
    const glm::vec4 frustumPlanes[6],
    float fluorescentTime,
    bool fluorescentBlackout)
{
    constexpr float RENDER_DISTANCE = 35.0f;
    constexpr float RENDER_DISTANCE_SQUARED =
        RENDER_DISTANCE * RENDER_DISTANCE;

    for (int row = 0; row < maze.getHeight(); row++)
    {
        for (int col = 0; col < maze.getWidth(); col++)
        {
            auto position = maze.cellToWorld(row, col);

            const float x = position.first;
            const float z = position.second;

            const float dx = x - cameraPosition.x;
            const float dz = z - cameraPosition.z;

            const float distanceSquared =
                dx * dx + dz * dz;

            if (distanceSquared > RENDER_DISTANCE_SQUARED)
                continue;

            // Skip cells outside the camera's viewing frustum.
            const glm::vec3 cellCenter(
                x,
                1.965f,
                z);

            if (!isSphereVisible(
                    frustumPlanes,
                    cellCenter,
                    3.0f))
            {
                continue;
            }

            if (maze.isWalkable(row, col))
            {
                // Textured carpet floor.
                drawCube(
                    shader,
                    {x, -0.12f, z},
                    {Maze::CELL_SIZE,
                     0.2f,
                     Maze::CELL_SIZE},
                    getSurfaceTint(
                        row,
                        col,
                        0xA341316Cu,
                        0.94f,
                        1.0f),
                    carpetTexture,
                    {Maze::CELL_SIZE,
                     Maze::CELL_SIZE},
                    false,
                    1);

                // Textured ceiling.
                drawCube(
                    shader,
                    {x, 4.05f, z},
                    {Maze::CELL_SIZE,
                     0.2f,
                     Maze::CELL_SIZE},
                    {1.0f, 1.0f, 1.0f},
                    ceilingTexture,
                    {Maze::CELL_SIZE,
                     Maze::CELL_SIZE},
                    false,
                    3);

                // Fluorescent ceiling panels.
                if (row % 6 == 1 && col % 6 == 1)
                {
                    const float panelFlicker = calculateCeilingLightFlicker(
                        glm::vec3(x, 3.91f, z),
                        fluorescentTime);

                    drawCube(
                        shader,
                        {x, 3.91f, z},
                        {1.3f, 0.04f, 1.3f},
                        fluorescentBlackout ? glm::vec3(0.005f) : glm::vec3(panelFlicker),
                        lightTexture,
                        {1.0f, 1.0f},
                        true);
                }
            }
            else
            {
                // Textured yellow wallpaper walls.
                drawCube(
                    shader,
                    {x, 2.0f, z},
                    {Maze::CELL_SIZE,
                     Maze::WALL_HEIGHT,
                     Maze::CELL_SIZE},
                    getSurfaceTint(
                        row,
                        col,
                        0xC8013EA4u,
                        0.90f,
                        1.0f),
                    wallpaperTexture,
                    {Maze::CELL_SIZE,
                     Maze::WALL_HEIGHT},
                    false,
                    2);
            }
        }
    }

    // ========================================================
    // RENDER ABANDONED OFFICE SUPPORT COLUMNS
    // ========================================================

    for (const MazeObstacle &obstacle : maze.getObstacles())
    {
        const float dx = obstacle.x - cameraPosition.x;
        const float dz = obstacle.z - cameraPosition.z;

        const float distanceSquared =
            dx * dx + dz * dz;

        if (distanceSquared > RENDER_DISTANCE_SQUARED)
            continue;

        const glm::vec3 columnCenter(
            obstacle.x,
            obstacle.height * 0.5f,
            obstacle.z);

        const float boundingRadius =
            glm::length(
                glm::vec2(
                    obstacle.halfWidth,
                    obstacle.halfDepth)) +
            obstacle.height * 0.5f;

        if (!isSphereVisible(
                frustumPlanes,
                columnCenter,
                boundingRadius))
        {
            continue;
        }

        const bool isSupportColumn =
            obstacle.halfWidth > 0.25f &&
            obstacle.halfDepth > 0.25f &&
            obstacle.height > 3.0f;

        const glm::vec3 obstacleTint =
            isSupportColumn
                ? glm::vec3(0.72f, 0.70f, 0.64f)
                : glm::vec3(1.0f, 1.0f, 1.0f);

        drawCube(
            shader,
            columnCenter,
            {obstacle.halfWidth * 2.0f,
             obstacle.height,
             obstacle.halfDepth * 2.0f},
            obstacleTint,
            wallpaperTexture,
            {2.0f, obstacle.height},
            false,
            isSupportColumn ? 4 : 2);
    }
}
void setupCeilingLights(unsigned int shader)
{
    ceilingLightPositions.clear();

    for (int row = 0; row < maze.getHeight(); row++)
    {
        for (int col = 0; col < maze.getWidth(); col++)
        {
            if (!maze.isWalkable(row, col))
                continue;

            if (row % 6 == 1 && col % 6 == 1)
            {
                auto position = maze.cellToWorld(row, col);

                ceilingLightPositions.push_back(
                    glm::vec3(
                        position.first,
                        3.72f,
                        position.second));
            }
        }
    }

    if (ceilingLightPositions.size() > MAX_CEILING_LIGHTS)
    {
        ceilingLightPositions.resize(MAX_CEILING_LIGHTS);
    }

    glUseProgram(shader);

    glUniform1i(
        glGetUniformLocation(shader, "ceilingLightCount"),
        static_cast<int>(ceilingLightPositions.size()));

    for (int i = 0; i < static_cast<int>(ceilingLightPositions.size()); i++)
    {
        std::string uniformName =
            "ceilingLightPositions[" + std::to_string(i) + "]";

        glUniform3fv(
            glGetUniformLocation(shader, uniformName.c_str()),
            1,
            glm::value_ptr(ceilingLightPositions[i]));
    }

    std::cout
        << "Fluorescent light sources initialized: "
        << ceilingLightPositions.size()
        << std::endl;
}
// ============================================================
// MENU INPUT HELPERS
// ============================================================

bool keyJustPressed(int key, bool &wasPressed)
{
    const bool isPressed = glfwGetKey(window, key) == GLFW_PRESS;
    const bool justPressed = isPressed && !wasPressed;
    wasPressed = isPressed;
    return justPressed;
}

void setMenuCursor(bool menuVisible)
{
    glfwSetInputMode(
        window,
        GLFW_CURSOR,
        menuVisible ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);

    firstMouse = true;
}

// ============================================================
// CAMERA DIRECTION
// ============================================================

void updateCameraDirection()
{
    glm::vec3 direction;

    direction.x =
        cos(glm::radians(cameraYaw)) *
        cos(glm::radians(cameraPitch));

    direction.y =
        sin(glm::radians(cameraPitch));

    direction.z =
        sin(glm::radians(cameraYaw)) *
        cos(glm::radians(cameraPitch));

    cameraFront = glm::normalize(direction);
}

// ============================================================
// MOUSE LOOK
// ============================================================

void mouseCallback(
    GLFWwindow *window,
    double xpos,
    double ypos)
{
    if (gameOver || mainMenuActive || pauseMenuActive || optionsMenuActive)
        return;

    if (firstMouse)
    {
        lastX = static_cast<float>(xpos);
        lastY = static_cast<float>(ypos);

        firstMouse = false;
    }

    float xOffset =
        static_cast<float>(xpos) - lastX;

    float yOffset =
        lastY - static_cast<float>(ypos);

    lastX = static_cast<float>(xpos);
    lastY = static_cast<float>(ypos);

    xOffset *= mouseSensitivity;
    yOffset *= mouseSensitivity;

    cameraYaw += xOffset;
    cameraPitch += yOffset;

    cameraPitch = glm::clamp(
        cameraPitch,
        -89.0f,
        89.0f);

    updateCameraDirection();
}

// ============================================================
// WINDOW RESIZE
// ============================================================

void framebufferSizeCallback(
    GLFWwindow *window,
    int width,
    int height)
{
    glViewport(0, 0, width, height);

    // Save the new dimensions for safe framebuffer recreation.
    if (width > 0 && height > 0)
    {
        pendingFramebufferWidth = width;
        pendingFramebufferHeight = height;
        sceneFramebufferResizePending = true;
    }
}

// Forward declaration: restartGame updates the window title.
void updatePlayerWindowTitle();

// ============================================================
// RESTART GAME AFTER DEATH
// ============================================================

void restartGame()
{
    // Return the player to the original maze entrance.
    const auto spawn = maze.cellToWorld(1, 1);
    cameraPosition = glm::vec3(spawn.first, 1.6f, spawn.second);

    // Restore the original camera direction and mouse state.
    cameraYaw = -90.0f;
    cameraPitch = 0.0f;
    updateCameraDirection();
    firstMouse = true;
    lastX = WIDTH / 2.0f;
    lastY = HEIGHT / 2.0f;
    glfwSetCursorPos(window, lastX, lastY);

    // Restore player status and remove any lingering damage effect.
    playerHealth = MAX_PLAYER_HEALTH;
    playerStamina = MAX_PLAYER_STAMINA;
    playerIsSprinting = false;
    damageFlashTimer = 0.0f;
    psychologicalTension = 0.0f;
    wasEnemyChasing = false;

    // Start a fresh survival run with full flashlight charge and empty inventory.
    medkitCount = 0;
    batteryCount = 0;
    flashlightBattery = MAX_FLASHLIGHT_BATTERY;
    flashlightEnabled = true;
    inventoryOpen = false;
    spawnSurvivalPickups();
    spawnEscapeObjectives();

    keycardCollected = false;
    victory = false;

    // Clear temporary horror effects when a new run begins.
    horrorEventTimer = 0.0f;
    nextHorrorEventTime = randomHorrorFloat(22.0f, 35.0f);
    lightFlickerTimer = 0.0f;
    blackoutTimer = 0.0f;
    silhouetteTimer = 0.0f;
    horrorSilhouetteActive = false;

    // Reinitialize the existing entity object. Its initialize() method
    // clears its old path, attack cooldown, and chase state before spawning it.
    if (!backroomsEntity.initialize(maze, cameraPosition))
    {
        std::cout << "[ENTITY WARNING] Could not respawn the entity.\n";
    }

    gameOver = false;
    mainMenuActive = false;
    pauseMenuActive = false;
    optionsMenuActive = false;
    setMenuCursor(false);
    updatePlayerWindowTitle();

    std::cout << "[GAME] Level 0 restarted. Good luck.\n";
}

// ============================================================
// PLAYER MOVEMENT
// ============================================================

void processInput(float deltaTime)
{
    // Reset movement detection before processing this frame.
    playerIsMoving = false;
    const bool upPressed = keyJustPressed(GLFW_KEY_UP, upKeyWasPressed);
    const bool downPressed = keyJustPressed(GLFW_KEY_DOWN, downKeyWasPressed);
    const bool enterPressed = keyJustPressed(GLFW_KEY_ENTER, enterKeyWasPressed);
    const bool escapePressed = keyJustPressed(GLFW_KEY_ESCAPE, escapeKeyWasPressed);
    const bool restartPressed = keyJustPressed(GLFW_KEY_R, restartKeyWasPressed);
    const bool tabPressed = keyJustPressed(GLFW_KEY_TAB, inventoryKeyWasPressed);
    const bool interactPressed = keyJustPressed(GLFW_KEY_E, interactKeyWasPressed);
    const bool medkitPressed = keyJustPressed(GLFW_KEY_H, medkitKeyWasPressed);
    const bool batteryPressed = keyJustPressed(GLFW_KEY_B, batteryKeyWasPressed);

    // Death screen: only restart or exit is allowed.
    if (gameOver)
    {
        playerIsSprinting = false;
        if (restartPressed)
            restartGame();
        else if (escapePressed)
            glfwSetWindowShouldClose(window, true);
        return;
    }

    // Victory screen: restart or return to the main menu.
    if (victory)
    {
        playerIsSprinting = false;

        if (restartPressed)
        {
            restartGame();
        }
        else if (escapePressed)
        {
            victory = false;
            mainMenuActive = true;
            mainMenuSelection = 0;
            setMenuCursor(true);
        }

        return;
    }

    // Inventory pauses movement and enemy updates until it is closed.
    if (inventoryOpen)
    {
        if (tabPressed || escapePressed)
        {
            inventoryOpen = false;
            setMenuCursor(false);
        }
        else
        {
            if (medkitPressed)
                useMedkit();

            if (batteryPressed)
                useBattery();
        }
        return;
    }

    // Options menu and its settings pages.
    if (optionsMenuActive)
    {
        if (optionsPage == 0)
        {
            if (upPressed)
                optionsSelection = (optionsSelection + 3) % 4;

            if (downPressed)
                optionsSelection = (optionsSelection + 1) % 4;

            if (enterPressed)
            {
                if (optionsSelection == 0)
                    optionsPage = 1;
                else if (optionsSelection == 1)
                    optionsPage = 2;
                else if (optionsSelection == 2)
                    optionsPage = 3;
                else
                {
                    optionsMenuActive = false;

                    if (controlsFromPause)
                        pauseMenuActive = true;
                    else
                        mainMenuActive = true;

                    setMenuCursor(true);
                }
            }

            if (escapePressed)
            {
                optionsMenuActive = false;

                if (controlsFromPause)
                    pauseMenuActive = true;
                else
                    mainMenuActive = true;

                setMenuCursor(true);
            }
        }
        else
        {
            if (escapePressed || enterPressed)
                optionsPage = 0;
        }

        return;
    }

    // Main menu.
    if (mainMenuActive)
    {
        if (upPressed)
            mainMenuSelection = (mainMenuSelection + 2) % 3;
        if (downPressed)
            mainMenuSelection = (mainMenuSelection + 1) % 3;

        if (enterPressed)
        {
            if (mainMenuSelection == 0)
            {
                // Starting from the title screen begins a fresh run.
                restartGame();
            }
            else if (mainMenuSelection == 1)
            {
                controlsFromPause = false;
                optionsMenuActive = true;
            }
            else
            {
                glfwSetWindowShouldClose(window, true);
            }
        }

        if (escapePressed)
            glfwSetWindowShouldClose(window, true);
        return;
    }

    // Pause menu.
    if (pauseMenuActive)
    {
        if (upPressed)
            pauseMenuSelection = (pauseMenuSelection + 4) % 5;
        if (downPressed)
            pauseMenuSelection = (pauseMenuSelection + 1) % 5;

        if (enterPressed)
        {
            switch (pauseMenuSelection)
            {
            case 0: // Resume
                pauseMenuActive = false;
                setMenuCursor(false);
                break;
            case 1: // Restart
                restartGame();
                break;
            case 2: // Controls
                controlsFromPause = true;
                pauseMenuActive = false;
                optionsMenuActive = true;
                break;
            case 3: // Main menu
                pauseMenuActive = false;
                mainMenuActive = true;
                mainMenuSelection = 0;
                setMenuCursor(true);
                break;
            case 4: // Exit
                glfwSetWindowShouldClose(window, true);
                break;
            }
        }

        if (escapePressed)
        {
            pauseMenuActive = false;
            setMenuCursor(false);
        }
        return;
    }

    // Active gameplay: ESC opens the pause menu instead of closing the game.
    if (escapePressed)
    {
        pauseMenuActive = true;
        pauseMenuSelection = 0;
        playerIsSprinting = false;
        setMenuCursor(true);
        return;
    }

    // Open inventory with TAB.
    if (tabPressed)
    {
        inventoryOpen = true;
        playerIsSprinting = false;
        setMenuCursor(true);
        return;
    }

    // Stage 7: interact with the keycard, exit, or survival supplies.
    if (interactPressed)
        handleNearbyInteraction();

    // Flashlight toggle with F. A depleted flashlight cannot be switched on.
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS)
    {
        if (!flashlightKeyPressed)
        {
            if (!flashlightEnabled && flashlightBattery <= 0.0f)
            {
                std::cout << "[SURVIVAL] No flashlight charge. Use a battery.\n";
            }
            else
            {
                flashlightEnabled = !flashlightEnabled;
                std::cout << "Flashlight: "
                          << (flashlightEnabled ? "ON" : "OFF")
                          << std::endl;
            }

            flashlightKeyPressed = true;
        }
    }
    else
    {
        flashlightKeyPressed = false;
    }

    glm::vec3 forward(
        cameraFront.x,
        0.0f,
        cameraFront.z);

    if (glm::length(forward) > 0.001f)
        forward = glm::normalize(forward);

    glm::vec3 right = glm::normalize(
        glm::cross(forward, cameraUp));

    glm::vec3 movement(0.0f);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        movement += forward;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        movement -= forward;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        movement -= right;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        movement += right;

    const bool isMoving = glm::length(movement) > 0.001f;
    const bool sprintKeyHeld =
        glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;

    playerIsSprinting =
        isMoving && sprintKeyHeld &&
        playerStamina > MIN_STAMINA_TO_SPRINT;

    if (playerIsSprinting)
    {
        playerStamina = std::max(
            0.0f,
            playerStamina - STAMINA_DRAIN_RATE * deltaTime);

        if (playerStamina <= 0.0f)
            playerIsSprinting = false;
    }
    else
    {
        playerStamina = std::min(
            MAX_PLAYER_STAMINA,
            playerStamina + STAMINA_REGEN_RATE * deltaTime);
    }

    const float currentSpeed =
        playerIsSprinting ? sprintSpeed : movementSpeed;
    const float velocity = currentSpeed * deltaTime;

    if (isMoving)
    {
        // Remember the player's position before collision checks.
        const glm::vec3 previousPosition = cameraPosition;

        movement = glm::normalize(movement);
        glm::vec3 nextPosition = cameraPosition + movement * velocity;

        // Check maze walls and office furniture before moving on the X axis.
        if (maze.canOccupy(nextPosition.x, cameraPosition.z) &&
            canPlayerOccupyFurnitureSpace(
                nextPosition.x,
                cameraPosition.z))
        {
            cameraPosition.x = nextPosition.x;
        }

        // Check maze walls and office furniture before moving on the Z axis.
        if (maze.canOccupy(cameraPosition.x, nextPosition.z) &&
            canPlayerOccupyFurnitureSpace(
                cameraPosition.x,
                nextPosition.z))
        {
            cameraPosition.z = nextPosition.z;
        }

        // Only count movement if the player actually changed position.
        playerIsMoving =
            glm::distance(cameraPosition, previousPosition) > 0.001f;
    }

    cameraPosition.y = 1.6f;
}

// ============================================================
// BACKROOMS ENTITY RENDERING
// ============================================================

void renderBackroomsEntity(unsigned int shader)
{
    if (!backroomsEntity.isActive() ||
        !entityAnimatedModel.isLoaded())
    {
        return;
    }

    static double previousTime = glfwGetTime();
    static bool hasPreviousPosition = false;
    static glm::vec3 previousPosition(0.0f);
    static float idleDuration = 0.0f;
    static float lookAroundCooldown = 0.0f;

    const double currentTime = glfwGetTime();

    float deltaTime = static_cast<float>(
        currentTime - previousTime);

    previousTime = currentTime;

    deltaTime = std::max(
        0.0f,
        std::min(deltaTime, 0.1f));

    // Update skeletal animation without changing AI movement.
    entityAnimatedModel.update(deltaTime);

    const glm::vec3 position =
        backroomsEntity.getPosition();

    const glm::vec3 forward =
        backroomsEntity.getForward();

    const float baseRotationY = glm::degrees(
        std::atan2(forward.x, forward.z));

    if (!hasPreviousPosition)
    {
        previousPosition = position;
        hasPreviousPosition = true;
    }

    const float movementDistance =
        glm::length(position - previousPosition);

    const bool isMoving =
        movementDistance > 0.001f;

    previousPosition = position;

    if (isMoving)
        idleDuration = 0.0f;
    else
        idleDuration += deltaTime;

    lookAroundCooldown = std::max(
        0.0f,
        lookAroundCooldown - deltaTime);

    const EntityAnimation currentAnimation =
        entityAnimatedModel.getCurrentAnimation();

    const bool actionAnimationPlaying =
        entityAnimatedModel.isAnimationPlaying() &&
        (currentAnimation == EntityAnimation::Attack ||
         currentAnimation == EntityAnimation::LookAround);

    // Never interrupt an active attack or look-around animation.
    if (!actionAnimationPlaying)
    {
        if (!isMoving &&
            idleDuration >= 7.0f &&
            lookAroundCooldown <= 0.0f)
        {
            entityAnimatedModel.playAnimation(
                EntityAnimation::LookAround,
                false);

            idleDuration = 0.0f;
            lookAroundCooldown = 14.0f;
        }
        else if (isMoving)
        {
            const EntityAnimation movementAnimation =
                backroomsEntity.isChasing()
                    ? EntityAnimation::Run
                    : EntityAnimation::Walk;

            entityAnimatedModel.playAnimation(
                movementAnimation,
                true);
        }
        else
        {
            entityAnimatedModel.playAnimation(
                EntityAnimation::Idle,
                true);
        }
    }

    // Uniform scaling preserves the original model proportions.
    const glm::vec3 modelScale(entityModelScale);

    // Align the animated model with the floor.
    const float groundOffset =
        -entityAnimatedModel.getAnimatedBoundsMin().y *
        entityModelScale;

    const glm::vec3 renderPosition(
        position.x,
        position.y + groundOffset,
        position.z);

    entityAnimatedModel.draw(
        shader,
        renderPosition,
        modelScale,
        baseRotationY);
}
void renderHorrorSilhouette(unsigned int shader)
{
    if (!horrorSilhouetteActive || silhouetteTimer <= 0.0f)
        return;

    const glm::vec3 p = horrorSilhouettePosition;
    const glm::vec3 shadowColor(0.006f, 0.004f, 0.006f);
    const glm::vec2 uv(1.0f, 1.0f);

    // A featureless figure that appears briefly at a distance.
    drawCube(shader, p + glm::vec3(0.0f, 1.25f, 0.0f),
             {0.58f, 1.25f, 0.34f}, shadowColor,
             wallpaperTexture, uv);

    drawCube(shader, p + glm::vec3(0.0f, 2.08f, 0.0f),
             {0.40f, 0.48f, 0.38f}, shadowColor,
             wallpaperTexture, uv);

    drawCube(shader, p + glm::vec3(-0.40f, 1.30f, 0.0f),
             {0.18f, 0.98f, 0.20f}, shadowColor,
             wallpaperTexture, uv);

    drawCube(shader, p + glm::vec3(0.40f, 1.30f, 0.0f),
             {0.18f, 0.98f, 0.20f}, shadowColor,
             wallpaperTexture, uv);

    drawCube(shader, p + glm::vec3(-0.16f, 0.45f, 0.0f),
             {0.21f, 0.88f, 0.23f}, shadowColor,
             wallpaperTexture, uv);

    drawCube(shader, p + glm::vec3(0.16f, 0.45f, 0.0f),
             {0.21f, 0.88f, 0.23f}, shadowColor,
             wallpaperTexture, uv);
}

// ============================================================
// SIMPLE 2D PLAYER HUD (HEALTH + STAMINA)
// ============================================================

unsigned int createHudShader()
{
    const std::string vertexSource = R"(
        #version 330 core
        layout (location = 0) in vec2 aPosition;
        layout (location = 1) in vec4 aColor;
        out vec4 vertexColor;
        void main()
        {
            vertexColor = aColor;
            gl_Position = vec4(aPosition, 0.0, 1.0);
        }
    )";

    const std::string fragmentSource = R"(
    #version 330 core

    in vec4 vertexColor;
    out vec4 FragColor;

    uniform int screenEffectEnabled;
    uniform vec2 screenSize;
    uniform float damageFlash;
uniform float lowHealthStrength;
uniform float psychologicalTension;
uniform float effectTime;

    // Small animated screen noise.
    float hashNoise(vec2 p)
    {
        return fract(
            sin(dot(p, vec2(127.1, 311.7))) *
            43758.5453
        );
    }

    void main()
    {
        if (screenEffectEnabled == 0)
        {
            FragColor = vertexColor;
            return;
        }

        vec2 uv =
            gl_FragCoord.xy /
            max(screenSize, vec2(1.0));

        float aspect =
            screenSize.x /
            max(screenSize.y, 1.0);

        vec2 centered =
            (uv - vec2(0.5)) *
            vec2(aspect, 1.0);

        float edgeDistance = length(centered);

        // ----------------------------------------------------
        // CINEMATIC DARK VIGNETTE
        // ----------------------------------------------------

        float vignette = smoothstep(
            0.35,
            0.90,
            edgeDistance
        );

        float vignetteAlpha =
            vignette * 0.18;

        vec3 overlayColor = vec3(0.0);
        float overlayAlpha = vignetteAlpha;

        // ----------------------------------------------------
        // LOW HEALTH PULSE
        // ----------------------------------------------------

        float pulse =
            0.5 + 0.5 * sin(effectTime * 7.5);

        float criticalAlpha =
            lowHealthStrength *
            smoothstep(0.22, 0.78, edgeDistance) *
            (0.20 + pulse * 0.20);

        // ----------------------------------------------------
        // DAMAGE FLASH
        // ----------------------------------------------------

        float hitAlpha = damageFlash * 0.48;

// ----------------------------------------------------
// STAGE 6.1 - PSYCHOLOGICAL TENSION PULSE
// ----------------------------------------------------

float tensionPulse =
    0.5 + 0.5 * sin(effectTime * 2.1);

float tensionAlpha =
    psychologicalTension *
    smoothstep(0.28, 0.88, edgeDistance) *
    (0.025 + tensionPulse * 0.025);

// Combine tension, damage, and low-health effects.
float redAlpha = clamp(
    max(
        max(hitAlpha, criticalAlpha),
        tensionAlpha
    ),
    0.0,
    0.62
);

        vec3 redColor =
            vec3(0.72, 0.015, 0.02);

        overlayColor = mix(
            overlayColor,
            redColor,
            redAlpha
        );

        overlayAlpha =
            redAlpha +
            overlayAlpha * (1.0 - redAlpha);

        // ----------------------------------------------------
        // SUBTLE ANIMATED FILM GRAIN
        // ----------------------------------------------------

        float grain = hashNoise(
            floor(gl_FragCoord.xy) +
            vec2(effectTime * 73.0, effectTime * 41.0)
        );

        float grainAlpha = 0.018;

        vec3 grainColor = vec3(grain);

        overlayColor = mix(
            overlayColor,
            grainColor,
            grainAlpha
        );

        overlayAlpha =
            grainAlpha +
            overlayAlpha * (1.0 - grainAlpha);

        FragColor = vec4(
            overlayColor,
            clamp(overlayAlpha, 0.0, 0.70)
        );
    }
)";

    const unsigned int vertexShader =
        compileShader(GL_VERTEX_SHADER, vertexSource);
    const unsigned int fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    const unsigned int program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    int success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success)
    {
        char infoLog[2048] = {};
        glGetProgramInfoLog(program, sizeof(infoLog), nullptr, infoLog);
        glDeleteProgram(program);
        throw std::runtime_error(
            std::string("HUD shader linking failed:\n") + infoLog);
    }

    return program;
}

// ============================================================
// STAGE 3.6 - POST-PROCESSING SHADER
// ============================================================

unsigned int createPostProcessShader()
{
    const std::string vertexSource = R"(
        #version 330 core

        layout (location = 0) in vec2 aPosition;
        layout (location = 1) in vec2 aTexCoord;

        out vec2 TexCoord;

        void main()
        {
            TexCoord = aTexCoord;
            gl_Position = vec4(aPosition, 0.0, 1.0);
        }
    )";

    const std::string fragmentSource = R"(
        #version 330 core

        in vec2 TexCoord;
        out vec4 FragColor;

        uniform sampler2D sceneTexture;
        uniform float effectTime;

        void main()
        {
            vec3 sceneColor = texture(
                sceneTexture,
                TexCoord
            ).rgb;

            // Cinematic contrast.
            sceneColor =
                (sceneColor - vec3(0.18)) * 1.06
                + vec3(0.18);

            // Subtle aged-yellow color grading.
            sceneColor *= vec3(
                1.025,
                1.0,
                0.965
            );

            // Slightly desaturate the environment.
            float luminance = dot(
                sceneColor,
                vec3(0.299, 0.587, 0.114)
            );

            sceneColor = mix(
                vec3(luminance),
                sceneColor,
                0.92
            );

            // Cinematic edge vignette.
            vec2 centered = TexCoord - vec2(0.5);

            centered.x *=
                float(textureSize(sceneTexture, 0).x) /
                float(textureSize(sceneTexture, 0).y);

            float distanceFromCenter = length(centered);

            float vignette = smoothstep(
                0.35,
                0.85,
                distanceFromCenter
            );

            sceneColor *= 1.0 - vignette * 0.38;

            // Very subtle animated film grain.
            float grain = fract(
                sin(
                    dot(
                        gl_FragCoord.xy +
                        vec2(effectTime * 17.0),
                        vec2(12.9898, 78.233)
                    )
                ) * 43758.5453
            );

            sceneColor +=
                (grain - 0.5) * 0.018;

            FragColor = vec4(
                max(sceneColor, vec3(0.0)),
                1.0
            );
        }
    )";

    const unsigned int vertexShader =
        compileShader(
            GL_VERTEX_SHADER,
            vertexSource);

    const unsigned int fragmentShader =
        compileShader(
            GL_FRAGMENT_SHADER,
            fragmentSource);

    const unsigned int program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);

    glLinkProgram(program);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    int success = 0;

    glGetProgramiv(
        program,
        GL_LINK_STATUS,
        &success);

    if (!success)
    {
        char infoLog[2048] = {};

        glGetProgramInfoLog(
            program,
            sizeof(infoLog),
            nullptr,
            infoLog);

        glDeleteProgram(program);

        throw std::runtime_error(
            std::string(
                "Post-processing shader linking failed:\n") +
            infoLog);
    }

    return program;
}

// ============================================================
// STAGE 3.6 - FULLSCREEN POST-PROCESSING GEOMETRY
// ============================================================

void setupPostProcessGeometry()
{
    const float vertices[] =
        {
            // Position       // Texture coordinates
            -1.0f, -1.0f, 0.0f, 0.0f,
            1.0f, -1.0f, 1.0f, 0.0f,
            1.0f, 1.0f, 1.0f, 1.0f,

            -1.0f, -1.0f, 0.0f, 0.0f,
            1.0f, 1.0f, 1.0f, 1.0f,
            -1.0f, 1.0f, 0.0f, 1.0f};

    glGenVertexArrays(1, &postProcessVAO);
    glGenBuffers(1, &postProcessVBO);

    glBindVertexArray(postProcessVAO);

    glBindBuffer(
        GL_ARRAY_BUFFER,
        postProcessVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW);

    // Position attribute.
    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        (void *)0);

    glEnableVertexAttribArray(0);

    // Texture coordinate attribute.
    glVertexAttribPointer(
        1,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        (void *)(2 * sizeof(float)));

    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

// ============================================================
// STAGE 3.6 - CREATE SCENE FRAMEBUFFER
// ============================================================

void createSceneFramebuffer(int width, int height)
{
    if (width <= 0 || height <= 0)
    {
        throw std::runtime_error(
            "Invalid framebuffer dimensions.");
    }

    // Release previous framebuffer resources if resizing.
    if (sceneFramebuffer != 0)
        glDeleteFramebuffers(1, &sceneFramebuffer);

    if (sceneColorTexture != 0)
        glDeleteTextures(1, &sceneColorTexture);

    if (sceneDepthBuffer != 0)
        glDeleteRenderbuffers(1, &sceneDepthBuffer);

    sceneFramebufferWidth = width;
    sceneFramebufferHeight = height;

    // Create framebuffer.
    glGenFramebuffers(1, &sceneFramebuffer);
    glBindFramebuffer(
        GL_FRAMEBUFFER,
        sceneFramebuffer);

    // Create color texture.
    glGenTextures(1, &sceneColorTexture);

    glBindTexture(
        GL_TEXTURE_2D,
        sceneColorTexture);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGB8,
        width,
        height,
        0,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        nullptr);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE);

    glFramebufferTexture2D(
        GL_FRAMEBUFFER,
        GL_COLOR_ATTACHMENT0,
        GL_TEXTURE_2D,
        sceneColorTexture,
        0);

    // Create depth and stencil renderbuffer.
    glGenRenderbuffers(
        1,
        &sceneDepthBuffer);

    glBindRenderbuffer(
        GL_RENDERBUFFER,
        sceneDepthBuffer);

    glRenderbufferStorage(
        GL_RENDERBUFFER,
        GL_DEPTH24_STENCIL8,
        width,
        height);

    glFramebufferRenderbuffer(
        GL_FRAMEBUFFER,
        GL_DEPTH_STENCIL_ATTACHMENT,
        GL_RENDERBUFFER,
        sceneDepthBuffer);

    // Verify framebuffer.
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) !=
        GL_FRAMEBUFFER_COMPLETE)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        throw std::runtime_error(
            "Scene framebuffer is incomplete.");
    }

    // Return rendering to the default framebuffer.
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);

    std::cout
        << "[POST-PROCESSING] Framebuffer created: "
        << width << " x " << height
        << std::endl;
}

unsigned int createFlashlightIconShader()
{
    const char *vertexSource = R"(
        #version 330 core
        layout (location = 0) in vec2 aPosition;
        layout (location = 1) in vec2 aTexCoord;
        out vec2 TexCoord;

        void main()
        {
            TexCoord = aTexCoord;
            gl_Position = vec4(aPosition, 0.0, 1.0);
        }
    )";

    const char *fragmentSource = R"(
        #version 330 core
        in vec2 TexCoord;
        out vec4 FragColor;

        uniform sampler2D iconTexture;
        uniform vec3 iconTint;

        void main()
        {
            vec4 sampled = texture(iconTexture, TexCoord);
            FragColor = vec4(sampled.rgb * iconTint, sampled.a);
        }
    )";

    unsigned int vertexShader =
        compileShader(GL_VERTEX_SHADER, vertexSource);
    unsigned int fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    unsigned int program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    int success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success)
    {
        char infoLog[1024]{};
        glGetProgramInfoLog(program, sizeof(infoLog), nullptr, infoLog);
        std::cerr << "[HUD] Flashlight icon shader link failed: "
                  << infoLog << "\n";
        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return program;
}
unsigned int loadFlashlightHudTexture()
{
    const std::string path =
        std::string(BACKROOMS_ASSET_DIR) + "/textures/flashlight_icon.png";

    int width = 0;
    int height = 0;
    int channels = 0;

    stbi_uc *pixels = stbi_load(
        path.c_str(), &width, &height, &channels, STBI_rgb_alpha);

    if (!pixels)
    {
        std::cerr << "[HUD] Failed to load flashlight icon: "
                  << path << " (" << stbi_failure_reason() << ")\n";
        return 0;
    }

    unsigned int texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D, 0, GL_RGBA8,
        width, height, 0,
        GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(pixels);

    std::cout << "[HUD] Flashlight icon loaded: "
              << width << "x" << height << "\n";

    return texture;
}
unsigned int flashlightIconShader = 0;
unsigned int flashlightIconVAO = 0;
unsigned int flashlightIconVBO = 0;

void setupFlashlightIconRenderer()
{
    flashlightIconShader = createFlashlightIconShader();
    flashlightHudTexture = loadFlashlightHudTexture();

    const float vertices[] = {
        0.755f, -0.930f, 0.0f, 1.0f,
        0.805f, -0.930f, 1.0f, 1.0f,
        0.805f, -0.880f, 1.0f, 0.0f,

        0.755f, -0.930f, 0.0f, 1.0f,
        0.805f, -0.880f, 1.0f, 0.0f,
        0.755f, -0.880f, 0.0f, 0.0f};

    glGenVertexArrays(1, &flashlightIconVAO);
    glGenBuffers(1, &flashlightIconVBO);

    glBindVertexArray(flashlightIconVAO);
    glBindBuffer(GL_ARRAY_BUFFER, flashlightIconVBO);
    glBufferData(
        GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
        (void *)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void drawFlashlightIcon()
{
    if (!flashlightIconShader ||
        !flashlightHudTexture ||
        !flashlightIconVAO)
        return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(flashlightIconShader);

    const glm::vec3 tint = flashlightEnabled
                               ? glm::vec3(1.0f, 1.0f, 1.0f)
                               : glm::vec3(0.42f, 0.42f, 0.42f);

    glUniform3fv(
        glGetUniformLocation(flashlightIconShader, "iconTint"),
        1, glm::value_ptr(tint));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, flashlightHudTexture);
    glUniform1i(
        glGetUniformLocation(flashlightIconShader, "iconTexture"), 0);

    glBindVertexArray(flashlightIconVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);

    glDisable(GL_BLEND);
}

void cleanupFlashlightIconRenderer()
{
    if (flashlightHudTexture)
        glDeleteTextures(1, &flashlightHudTexture);
    if (flashlightIconVAO)
        glDeleteVertexArrays(1, &flashlightIconVAO);
    if (flashlightIconVBO)
        glDeleteBuffers(1, &flashlightIconVBO);
    if (flashlightIconShader)
        glDeleteProgram(flashlightIconShader);

    flashlightHudTexture = 0;
    flashlightIconVAO = 0;
    flashlightIconVBO = 0;
    flashlightIconShader = 0;
}
void setupHudGeometry()
{
    glGenVertexArrays(1, &hudVAO);
    glGenBuffers(1, &hudVBO);

    glBindVertexArray(hudVAO);
    glBindBuffer(GL_ARRAY_BUFFER, hudVBO);
    glBufferData(
        GL_ARRAY_BUFFER,
        6 * 6 * sizeof(float),
        nullptr,
        GL_DYNAMIC_DRAW);

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        6 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1, 4, GL_FLOAT, GL_FALSE,
        6 * sizeof(float), (void *)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void drawHudRectangle(
    float left, float bottom, float right, float top,
    const glm::vec4 &color)
{
    const float vertices[] =
        {
            left, bottom, color.r, color.g, color.b, color.a,
            right, bottom, color.r, color.g, color.b, color.a,
            right, top, color.r, color.g, color.b, color.a,
            left, bottom, color.r, color.g, color.b, color.a,
            right, top, color.r, color.g, color.b, color.a,
            left, top, color.r, color.g, color.b, color.a};

    glBindBuffer(GL_ARRAY_BUFFER, hudVBO);
    glBufferSubData(
        GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glBindVertexArray(hudVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

// ============================================================
// WINDOWS NATIVE HUD FONT (BAHNSCHRIFT / SEGOE UI FALLBACK)
// ============================================================

unsigned int compileHudFontShader()
{
    const char *vertexSource = R"(
        #version 330 core
        layout (location = 0) in vec2 aPosition;
        layout (location = 1) in vec2 aTexCoord;
        out vec2 TexCoord;
        void main()
        {
            TexCoord = aTexCoord;
            gl_Position = vec4(aPosition, 0.0, 1.0);
        }
    )";

    const char *fragmentSource = R"(
        #version 330 core
        in vec2 TexCoord;
        out vec4 FragColor;
        uniform sampler2D fontAtlas;
        uniform vec4 textColor;
        void main()
        {
            float coverage = texture(fontAtlas, TexCoord).r;
            FragColor = vec4(textColor.rgb, textColor.a * coverage);
        }
    )";

    auto compileStage = [](GLenum type, const char *source) -> GLuint
    {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        GLint success = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            GLint length = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
            std::string log(static_cast<size_t>(std::max(1, length)), '\0');
            glGetShaderInfoLog(shader, length, nullptr, log.data());
            glDeleteShader(shader);
            throw std::runtime_error("HUD font shader compilation failed: " + log);
        }
        return shader;
    };

    GLuint vertex = compileStage(GL_VERTEX_SHADER, vertexSource);
    GLuint fragment = 0;
    GLuint program = 0;
    try
    {
        fragment = compileStage(GL_FRAGMENT_SHADER, fragmentSource);
        program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glLinkProgram(program);
        GLint success = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &success);
        if (!success)
        {
            GLint length = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
            std::string log(static_cast<size_t>(std::max(1, length)), '\0');
            glGetProgramInfoLog(program, length, nullptr, log.data());
            throw std::runtime_error("HUD font shader link failed: " + log);
        }
    }
    catch (...)
    {
        if (program)
            glDeleteProgram(program);
        if (fragment)
            glDeleteShader(fragment);
        glDeleteShader(vertex);
        throw;
    }
    glDetachShader(program, vertex);
    glDetachShader(program, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    return program;
}

unsigned int compileGraffitiShader()
{
    const char *vertexSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPosition;
        layout (location = 1) in vec2 aTexCoord;

        uniform mat4 view;
        uniform mat4 projection;

        out vec2 TexCoord;

        void main()
        {
            TexCoord = aTexCoord;
            gl_Position = projection * view * vec4(aPosition, 1.0);
        }
    )";

    const char *fragmentSource = R"(
        #version 330 core
        in vec2 TexCoord;
        out vec4 FragColor;

        uniform sampler2D graffitiAtlas;
        uniform vec4 inkColor;

        void main()
        {
            float coverage = texture(graffitiAtlas, TexCoord).r;
            if (coverage < 0.025)
                discard;

            float distressedCoverage = coverage;
            FragColor = vec4(
                inkColor.rgb,
                inkColor.a * distressedCoverage
            );
        }
    )";

    auto compileStage = [](GLenum type, const char *source) -> GLuint
    {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        GLint success = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

        if (!success)
        {
            GLint length = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
            std::string log(static_cast<size_t>(std::max(1, length)), '\0');
            glGetShaderInfoLog(shader, length, nullptr, log.data());
            glDeleteShader(shader);
            throw std::runtime_error(
                "Graffiti shader compilation failed: " + log);
        }

        return shader;
    };

    GLuint vertex = compileStage(GL_VERTEX_SHADER, vertexSource);
    GLuint fragment = 0;
    GLuint program = 0;

    try
    {
        fragment = compileStage(GL_FRAGMENT_SHADER, fragmentSource);
        program = glCreateProgram();

        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glLinkProgram(program);

        GLint success = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &success);

        if (!success)
        {
            GLint length = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
            std::string log(static_cast<size_t>(std::max(1, length)), '\0');
            glGetProgramInfoLog(program, length, nullptr, log.data());
            throw std::runtime_error(
                "Graffiti shader link failed: " + log);
        }
    }
    catch (...)
    {
        if (program)
            glDeleteProgram(program);
        if (fragment)
            glDeleteShader(fragment);
        glDeleteShader(vertex);
        throw;
    }

    glDetachShader(program, vertex);
    glDetachShader(program, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    return program;
}
void setupHudFontRenderer()
{
    constexpr int cellWidth = 64;
    constexpr int cellHeight = 64;
    constexpr int columns = 16;
    constexpr int rows = 6;
    constexpr int atlasWidth = columns * cellWidth;
    constexpr int atlasHeight = rows * cellHeight;

    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc)
        throw std::runtime_error("Could not create Windows font device context.");

    HBITMAP bitmap = nullptr;
    HGDIOBJ previousBitmap = nullptr;
    HFONT font = nullptr;
    HGDIOBJ previousFont = nullptr;
    void *dibPixels = nullptr;

    try
    {
        BITMAPINFO bitmapInfo{};
        bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bitmapInfo.bmiHeader.biWidth = atlasWidth;
        bitmapInfo.bmiHeader.biHeight = -atlasHeight; // top-down DIB
        bitmapInfo.bmiHeader.biPlanes = 1;
        bitmapInfo.bmiHeader.biBitCount = 32;
        bitmapInfo.bmiHeader.biCompression = BI_RGB;

        bitmap = CreateDIBSection(dc, &bitmapInfo, DIB_RGB_COLORS, &dibPixels, nullptr, 0);
        if (!bitmap || !dibPixels)
            throw std::runtime_error("Could not create the HUD font glyph atlas.");
        previousBitmap = SelectObject(dc, bitmap);
        std::memset(dibPixels, 0, static_cast<size_t>(atlasWidth) * atlasHeight * 4);

        auto createFont = [&](const wchar_t *face) -> HFONT
        {
            return CreateFontW(
                44, 0, 0, 0, FW_MEDIUM, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
        };

        font = createFont(L"Bahnschrift");
        if (!font)
            font = createFont(L"Segoe UI");
        if (!font)
            throw std::runtime_error("Could not create Bahnschrift or Segoe UI font.");
        previousFont = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));

        TEXTMETRICW metrics{};
        if (!GetTextMetricsW(dc, &metrics) || metrics.tmHeight <= 0)
            throw std::runtime_error("Could not read HUD font metrics.");
        hudFontLineHeight = static_cast<float>(metrics.tmHeight);
        hudFontAscent = static_cast<float>(metrics.tmAscent);

        // Verify the requested face was actually selected; otherwise use Segoe UI.
        wchar_t selectedFace[LF_FACESIZE]{};
        GetTextFaceW(dc, LF_FACESIZE, selectedFace);
        if (lstrcmpiW(selectedFace, L"Bahnschrift") != 0 && lstrcmpiW(selectedFace, L"Segoe UI") != 0)
        {
            SelectObject(dc, previousFont);
            DeleteObject(font);
            font = createFont(L"Segoe UI");
            if (!font)
                throw std::runtime_error("Segoe UI fallback font is unavailable.");
            previousFont = SelectObject(dc, font);
            GetTextFaceW(dc, LF_FACESIZE, selectedFace);
            if (!GetTextMetricsW(dc, &metrics) || metrics.tmHeight <= 0)
                throw std::runtime_error("Could not read fallback HUD font metrics.");
            hudFontLineHeight = static_cast<float>(metrics.tmHeight);
            hudFontAscent = static_cast<float>(metrics.tmAscent);
        }

        for (int code = 32; code <= 126; ++code)
        {
            const int index = code - 32;
            const int column = index % columns;
            const int row = index / columns;
            const int x = column * cellWidth;
            const int y = row * cellHeight;
            wchar_t character = static_cast<wchar_t>(code);
            SIZE extent{};
            if (!GetTextExtentPoint32W(dc, &character, 1, &extent))
                extent.cx = 20;
            const float advance = static_cast<float>(std::max(1L, extent.cx));
            TextOutW(dc, x + 2, y + static_cast<int>(std::max(0L, (static_cast<long>(cellHeight) - metrics.tmHeight) / 2)), &character, 1);

            HudFontGlyph &glyph = hudFontGlyphs[static_cast<size_t>(index)];
            glyph.u0 = static_cast<float>(x) / atlasWidth;
            glyph.v0 = static_cast<float>(y) / atlasHeight;
            glyph.u1 = static_cast<float>(x + std::min(cellWidth, static_cast<int>(advance) + 5)) / atlasWidth;
            glyph.v1 = static_cast<float>(y + cellHeight) / atlasHeight;
            glyph.advance = advance;
        }

        std::vector<unsigned char> coverage(static_cast<size_t>(atlasWidth) * atlasHeight);
        const auto *source = static_cast<const unsigned char *>(dibPixels);
        for (size_t i = 0; i < coverage.size(); ++i)
        {
            const unsigned char blue = source[i * 4 + 0];
            const unsigned char green = source[i * 4 + 1];
            const unsigned char red = source[i * 4 + 2];
            coverage[i] = static_cast<unsigned char>((static_cast<unsigned int>(red) + green + blue) / 3);
        }

        glGenTextures(1, &hudFontTexture);
        glBindTexture(GL_TEXTURE_2D, hudFontTexture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, atlasWidth, atlasHeight, 0, GL_RED, GL_UNSIGNED_BYTE, coverage.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);

        hudFontShader = compileHudFontShader();
        glGenVertexArrays(1, &hudFontVAO);
        glGenBuffers(1, &hudFontVBO);
        glBindVertexArray(hudFontVAO);
        glBindBuffer(GL_ARRAY_BUFFER, hudFontVBO);
        glBufferData(GL_ARRAY_BUFFER, 6 * 4 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        std::cout << "[HUD FONT] Native font atlas initialized: " << (lstrcmpiW(selectedFace, L"Bahnschrift") == 0 ? "Bahnschrift" : "Segoe UI") << std::endl;
    }
    catch (...)
    {
        if (previousFont && previousFont != HGDI_ERROR)
            SelectObject(dc, previousFont);
        if (font)
            DeleteObject(font);
        if (previousBitmap && previousBitmap != HGDI_ERROR)
            SelectObject(dc, previousBitmap);
        if (bitmap)
            DeleteObject(bitmap);
        DeleteDC(dc);
        if (hudFontTexture)
            glDeleteTextures(1, &hudFontTexture);
        if (hudFontVAO)
            glDeleteVertexArrays(1, &hudFontVAO);
        if (hudFontVBO)
            glDeleteBuffers(1, &hudFontVBO);
        if (hudFontShader)
            glDeleteProgram(hudFontShader);
        hudFontTexture = hudFontVAO = hudFontVBO = hudFontShader = 0;
        throw;
    }

    if (previousFont && previousFont != HGDI_ERROR)
        SelectObject(dc, previousFont);
    if (font)
        DeleteObject(font);
    if (previousBitmap && previousBitmap != HGDI_ERROR)
        SelectObject(dc, previousBitmap);
    if (bitmap)
        DeleteObject(bitmap);
    DeleteDC(dc);
}

void setupGraffitiRenderer()
{
    constexpr int cellWidth = 96;
    constexpr int cellHeight = 96;
    constexpr int columns = 16;
    constexpr int rows = 6;
    constexpr int atlasWidth = columns * cellWidth;
    constexpr int atlasHeight = rows * cellHeight;

    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc)
        throw std::runtime_error("Could not create graffiti font device context.");

    HBITMAP bitmap = nullptr;
    HGDIOBJ previousBitmap = nullptr;
    HFONT font = nullptr;
    HGDIOBJ previousFont = nullptr;
    void *dibPixels = nullptr;

    try
    {
        BITMAPINFO bitmapInfo{};
        bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bitmapInfo.bmiHeader.biWidth = atlasWidth;
        bitmapInfo.bmiHeader.biHeight = -atlasHeight;
        bitmapInfo.bmiHeader.biPlanes = 1;
        bitmapInfo.bmiHeader.biBitCount = 32;
        bitmapInfo.bmiHeader.biCompression = BI_RGB;

        bitmap = CreateDIBSection(
            dc, &bitmapInfo, DIB_RGB_COLORS, &dibPixels, nullptr, 0);

        if (!bitmap || !dibPixels)
            throw std::runtime_error("Could not create graffiti glyph atlas.");

        previousBitmap = SelectObject(dc, bitmap);
        std::memset(
            dibPixels, 0,
            static_cast<size_t>(atlasWidth) * atlasHeight * 4);

        font = CreateFontW(
            72, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
            L"Bradley Hand ITC");

        if (!font)
            font = CreateFontW(
                72, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                L"Segoe Print");

        if (!font)
            throw std::runtime_error("Could not create a graffiti handwriting font.");

        previousFont = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));

        wchar_t selectedFace[LF_FACESIZE]{};
        GetTextFaceW(dc, LF_FACESIZE, selectedFace);

        const std::wstring selectedFont(selectedFace);

        TEXTMETRICW metrics{};
        if (!GetTextMetricsW(dc, &metrics) || metrics.tmHeight <= 0)
            throw std::runtime_error("Could not read graffiti font metrics.");

        // Store printable ASCII characters at their ASCII-minus-32 indices.
        for (int code = 32; code <= 126; ++code)
        {
            const int glyphIndex = code - 32;
            const int column = glyphIndex % columns;
            const int row = glyphIndex / columns;
            const int x = column * cellWidth;
            const int y = row * cellHeight;

            wchar_t character = static_cast<wchar_t>(code);
            SIZE extent{};

            if (!GetTextExtentPoint32W(dc, &character, 1, &extent))
                extent.cx = 36;

            if (character != L' ')
            {
                TextOutW(
                    dc,
                    x + 5,
                    y + std::max(
                            0L,
                            (static_cast<LONG>(cellHeight) - metrics.tmHeight) / 2),
                    &character,
                    1);
            }

            GraffitiGlyph &glyph = graffitiGlyphs[glyphIndex];
            glyph.u0 = static_cast<float>(x) / atlasWidth;
            glyph.v0 = static_cast<float>(y) / atlasHeight;
            glyph.u1 = static_cast<float>(
                           x + std::min(cellWidth, static_cast<int>(std::max(12L, extent.cx + 12L)))) /
                       atlasWidth;
            glyph.v1 = static_cast<float>(y + cellHeight) / atlasHeight;
            glyph.advance = static_cast<float>(std::max(12L, extent.cx));
        }
        std::vector<unsigned char> coverage(
            static_cast<size_t>(atlasWidth) * atlasHeight);

        const auto *pixels =
            static_cast<const unsigned char *>(dibPixels);

        for (size_t i = 0; i < coverage.size(); ++i)
        {
            const unsigned char blue = pixels[i * 4 + 0];
            const unsigned char green = pixels[i * 4 + 1];
            const unsigned char red = pixels[i * 4 + 2];

            coverage[i] = static_cast<unsigned char>(
                (static_cast<unsigned int>(red) + green + blue) / 3);
        }

        glGenTextures(1, &graffitiAtlasTexture);
        glBindTexture(GL_TEXTURE_2D, graffitiAtlasTexture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(
            GL_TEXTURE_2D, 0, GL_R8,
            atlasWidth, atlasHeight, 0,
            GL_RED, GL_UNSIGNED_BYTE, coverage.data());

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);

        graffitiShader = compileGraffitiShader();

        glGenVertexArrays(1, &graffitiVAO);
        glGenBuffers(1, &graffitiVBO);

        glBindVertexArray(graffitiVAO);
        glBindBuffer(GL_ARRAY_BUFFER, graffitiVBO);

        glBufferData(
            GL_ARRAY_BUFFER,
            6 * 5 * sizeof(float),
            nullptr,
            GL_DYNAMIC_DRAW);

        glVertexAttribPointer(
            0, 3, GL_FLOAT, GL_FALSE,
            5 * sizeof(float), (void *)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(
            1, 2, GL_FLOAT, GL_FALSE,
            5 * sizeof(float),
            (void *)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        std::cout
            << "[GRAFFITI] Handwriting atlas initialized: "
            << (selectedFont.empty() ? "fallback" : "Windows font")
            << std::endl;
    }
    catch (...)
    {
        if (previousFont && previousFont != HGDI_ERROR)
            SelectObject(dc, previousFont);
        if (font)
            DeleteObject(font);
        if (previousBitmap && previousBitmap != HGDI_ERROR)
            SelectObject(dc, previousBitmap);
        if (bitmap)
            DeleteObject(bitmap);
        DeleteDC(dc);

        if (graffitiAtlasTexture)
            glDeleteTextures(1, &graffitiAtlasTexture);
        if (graffitiVAO)
            glDeleteVertexArrays(1, &graffitiVAO);
        if (graffitiVBO)
            glDeleteBuffers(1, &graffitiVBO);
        if (graffitiShader)
            glDeleteProgram(graffitiShader);

        graffitiAtlasTexture = graffitiVAO =
            graffitiVBO = graffitiShader = 0;

        throw;
    }

    if (previousFont && previousFont != HGDI_ERROR)
        SelectObject(dc, previousFont);
    if (font)
        DeleteObject(font);
    if (previousBitmap && previousBitmap != HGDI_ERROR)
        SelectObject(dc, previousBitmap);
    if (bitmap)
        DeleteObject(bitmap);
    DeleteDC(dc);
}
void setupMenuGraffitiFont()
{
    constexpr int cellWidth = 96, cellHeight = 96;
    constexpr int columns = 16, rows = 6;
    constexpr int atlasWidth = columns * cellWidth;
    constexpr int atlasHeight = rows * cellHeight;

    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc)
        throw std::runtime_error("Could not create menu graffiti font DC.");

    HBITMAP bitmap = nullptr;
    HFONT font = nullptr;
    HGDIOBJ oldBitmap = nullptr;
    HGDIOBJ oldFont = nullptr;
    void *dibPixels = nullptr;

    try
    {
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = atlasWidth;
        info.bmiHeader.biHeight = -atlasHeight;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;

        bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &dibPixels, nullptr, 0);
        if (!bitmap || !dibPixels)
            throw std::runtime_error("Could not create menu graffiti atlas.");

        oldBitmap = SelectObject(dc, bitmap);
        std::memset(dibPixels, 0, static_cast<size_t>(atlasWidth) * atlasHeight * 4);

        font = CreateFontW(
            72, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Chiller");

        if (!font)
            font = CreateFontW(
                72, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Viner Hand ITC");

        if (!font)
            throw std::runtime_error("Could not create horror font.");

        oldFont = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));

        TEXTMETRICW metrics{};
        if (!GetTextMetricsW(dc, &metrics))
            throw std::runtime_error("Could not read horror font metrics.");

        for (int code = 32; code <= 126; ++code)
        {
            const int index = code - 32;
            const int x = (index % columns) * cellWidth;
            const int y = (index / columns) * cellHeight;
            const wchar_t character = static_cast<wchar_t>(code);
            SIZE extent{};

            if (!GetTextExtentPoint32W(dc, &character, 1, &extent))
                extent.cx = 36;

            if (character != L' ')
                TextOutW(dc, x + 5,
                         y + std::max(0L, (static_cast<LONG>(cellHeight) - metrics.tmHeight) / 2),
                         &character, 1);

            GraffitiGlyph &glyph = menuGraffitiGlyphs[index];
            glyph.u0 = static_cast<float>(x) / atlasWidth;
            glyph.v0 = static_cast<float>(y) / atlasHeight;
            glyph.u1 = static_cast<float>(
                           x + std::min(cellWidth, static_cast<int>(std::max(12L, extent.cx + 12L)))) /
                       atlasWidth;
            glyph.v1 = static_cast<float>(y + cellHeight) / atlasHeight;
            glyph.advance = static_cast<float>(std::max(12L, extent.cx));
        }

        std::vector<unsigned char> coverage(
            static_cast<size_t>(atlasWidth) * atlasHeight);
        const auto *pixels = static_cast<const unsigned char *>(dibPixels);

        for (size_t i = 0; i < coverage.size(); ++i)
        {
            coverage[i] = static_cast<unsigned char>(
                (static_cast<unsigned int>(pixels[i * 4]) +
                 pixels[i * 4 + 1] + pixels[i * 4 + 2]) /
                3);
        }

        glGenTextures(1, &menuGraffitiAtlasTexture);
        glBindTexture(GL_TEXTURE_2D, menuGraffitiAtlasTexture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, atlasWidth, atlasHeight,
                     0, GL_RED, GL_UNSIGNED_BYTE, coverage.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);

        const unsigned char solidPixel = 255;
        glGenTextures(1, &menuGraffitiSolidTexture);

        glBindTexture(GL_TEXTURE_2D, menuGraffitiSolidTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 1, 1, 0, GL_RED, GL_UNSIGNED_BYTE, &solidPixel);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        std::cout << "[MENU DOODLE] Chiller horror font atlas initialized." << std::endl;
    }
    catch (...)
    {
        if (oldFont && oldFont != HGDI_ERROR)
            SelectObject(dc, oldFont);
        if (font)
            DeleteObject(font);
        if (oldBitmap && oldBitmap != HGDI_ERROR)
            SelectObject(dc, oldBitmap);
        if (bitmap)
            DeleteObject(bitmap);
        DeleteDC(dc);
        if (menuGraffitiAtlasTexture)
            glDeleteTextures(1, &menuGraffitiAtlasTexture);
        menuGraffitiAtlasTexture = 0;
        throw;
    }

    if (oldFont && oldFont != HGDI_ERROR)
        SelectObject(dc, oldFont);
    if (font)
        DeleteObject(font);
    if (oldBitmap && oldBitmap != HGDI_ERROR)
        SelectObject(dc, oldBitmap);
    if (bitmap)
        DeleteObject(bitmap);
    DeleteDC(dc);
}
void configureGraffitiWall(const Maze &targetMaze, const glm::vec3 &spawnPosition)
{
    graffitiWallConfigured = false;

    const auto &grid = targetMaze.getGrid();
    float bestDistance = std::numeric_limits<float>::max();

    const glm::vec3 up(0.0f, 1.0f, 0.0f);

    for (int row = 1; row < targetMaze.getHeight() - 1; ++row)
    {
        for (int col = 1; col < targetMaze.getWidth() - 1; ++col)
        {
            if (!targetMaze.isWalkable(row, col))
                continue;

            const auto walkableWorld = targetMaze.cellToWorld(row, col);
            const glm::vec3 walkablePosition(
                walkableWorld.first, 0.0f, walkableWorld.second);

            const float distance =
                glm::length(glm::vec2(
                    walkablePosition.x - spawnPosition.x,
                    walkablePosition.z - spawnPosition.z));

            const int rowOffsets[] = {-1, 1, 0, 0};
            const int colOffsets[] = {0, 0, -1, 1};

            for (int direction = 0; direction < 4; ++direction)
            {
                const int wallRow = row + rowOffsets[direction];
                const int wallCol = col + colOffsets[direction];

                if (targetMaze.isWalkable(wallRow, wallCol))
                    continue;

                const auto wallWorld =
                    targetMaze.cellToWorld(wallRow, wallCol);

                const glm::vec3 wallCenter(
                    wallWorld.first, 2.0f, wallWorld.second);

                if (distance >= bestDistance)
                    continue;

                glm::vec3 normal = glm::normalize(glm::vec3(
                    walkablePosition.x - wallCenter.x,
                    0.0f,
                    walkablePosition.z - wallCenter.z));

                graffitiWallNormal = normal;
                graffitiWallRight = glm::normalize(glm::cross(up, normal));
                graffitiWallPosition =
                    wallCenter + normal * (Maze::CELL_SIZE * 0.5f + 0.012f);

                bestDistance = distance;
                graffitiWallConfigured = true;
            }
        }
    }

    if (graffitiWallConfigured)
    {
        std::cout << "[GRAFFITI] Warning wall selected near player spawn."
                  << std::endl;
    }
    else
    {
        std::cout << "[GRAFFITI WARNING] No suitable wall was found."
                  << std::endl;
    }
}
void drawWallGraffiti(
    const glm::mat4 &view,
    const glm::mat4 &projection)
{
    if (!graffitiWallConfigured ||
        !graffitiShader ||
        !graffitiAtlasTexture ||
        !graffitiVAO ||
        !graffitiVBO)
        return;

    const std::array<std::string, 3> lines = {
        "STAY QUIET.",
        "HE IS",
        "LISTENING."};

    constexpr float glyphHeight = 0.42f;
    constexpr float glyphScale = 0.0042f;
    constexpr float letterSpacing = 0.018f;
    constexpr float lineSpacing = 0.53f;

    const glm::vec3 up(0.0f, 1.0f, 0.0f);

    std::mt19937 randomGenerator(0x51A7C0u);
    std::uniform_real_distribution<float> rotation(-3.0f, 3.0f);
    std::uniform_real_distribution<float> verticalJitter(-0.025f, 0.025f);
    std::uniform_real_distribution<float> horizontalJitter(-0.012f, 0.012f);
    std::uniform_real_distribution<float> sizeVariation(0.91f, 1.08f);

    std::vector<float> vertices;
    vertices.reserve(1200);

    for (size_t lineIndex = 0; lineIndex < lines.size(); ++lineIndex)
    {
        const std::string &line = lines[lineIndex];

        float lineWidth = 0.0f;

        for (char character : line)
        {
            const unsigned char code =
                static_cast<unsigned char>(character);

            if (code < 32 || code > 126)
                continue;

            lineWidth += graffitiGlyphs[code - 32].advance * glyphScale;
            lineWidth += letterSpacing;
        }

        lineWidth = std::max(0.0f, lineWidth - letterSpacing);

        float cursorX = -lineWidth * 0.5f;
        const float baseline =
            (1.0f - static_cast<float>(lineIndex)) * lineSpacing;

        for (char character : line)
        {
            const unsigned char code =
                static_cast<unsigned char>(character);

            if (code < 32 || code > 126)
                continue;

            const GraffitiGlyph &glyph = graffitiGlyphs[code - 32];

            const float advance = glyph.advance * glyphScale;

            if (character == ' ')
            {
                cursorX += advance + letterSpacing;
                continue;
            }

            const float width = std::max(0.055f, advance * sizeVariation(randomGenerator));
            const float height = glyphHeight * sizeVariation(randomGenerator);

            const float centerX =
                cursorX + advance * 0.5f + horizontalJitter(randomGenerator);

            const float centerY =
                baseline + verticalJitter(randomGenerator);

            const float angle = glm::radians(rotation(randomGenerator));
            const float cosine = std::cos(angle);
            const float sine = std::sin(angle);

            auto makeWorldPosition =
                [&](float localX, float localY) -> glm::vec3
            {
                const float rotatedX =
                    localX * cosine - localY * sine;

                const float rotatedY =
                    localX * sine + localY * cosine;

                return graffitiWallPosition + graffitiWallRight * rotatedX + up * rotatedY + graffitiWallNormal * 0.002f;
            };

            const glm::vec3 topLeft =
                makeWorldPosition(centerX - width * 0.5f, centerY + height * 0.5f);

            const glm::vec3 bottomLeft =
                makeWorldPosition(centerX - width * 0.5f, centerY - height * 0.5f);

            const glm::vec3 bottomRight =
                makeWorldPosition(centerX + width * 0.5f, centerY - height * 0.5f);

            const glm::vec3 topRight =
                makeWorldPosition(centerX + width * 0.5f, centerY + height * 0.5f);

            auto appendVertex =
                [&](const glm::vec3 &position, float u, float v)
            {
                vertices.push_back(position.x);
                vertices.push_back(position.y);
                vertices.push_back(position.z);
                vertices.push_back(u);
                vertices.push_back(v);
            };

            appendVertex(topLeft, glyph.u0, glyph.v0);
            appendVertex(bottomLeft, glyph.u0, glyph.v1);
            appendVertex(bottomRight, glyph.u1, glyph.v1);

            appendVertex(topLeft, glyph.u0, glyph.v0);
            appendVertex(bottomRight, glyph.u1, glyph.v1);
            appendVertex(topRight, glyph.u1, glyph.v0);

            cursorX += advance + letterSpacing;
        }
    }

    if (vertices.empty())
        return;

    GLint previousProgram = 0;
    GLint previousVAO = 0;
    GLint previousArrayBuffer = 0;
    GLint previousActiveTexture = 0;
    GLint previousTexture = 0;

    GLint previousBlendSrcRGB = 0;
    GLint previousBlendDstRGB = 0;
    GLint previousBlendSrcAlpha = 0;
    GLint previousBlendDstAlpha = 0;

    GLboolean previousDepthMask = GL_TRUE;

    glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVAO);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previousArrayBuffer);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);

    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);

    glGetIntegerv(GL_BLEND_SRC_RGB, &previousBlendSrcRGB);
    glGetIntegerv(GL_BLEND_DST_RGB, &previousBlendDstRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &previousBlendSrcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &previousBlendDstAlpha);

    glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);

    const GLboolean previousBlend = glIsEnabled(GL_BLEND);
    const GLboolean previousDepthTest = glIsEnabled(GL_DEPTH_TEST);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(graffitiShader);

    glUniformMatrix4fv(
        glGetUniformLocation(graffitiShader, "view"),
        1, GL_FALSE, glm::value_ptr(view));

    glUniformMatrix4fv(
        glGetUniformLocation(graffitiShader, "projection"),
        1, GL_FALSE, glm::value_ptr(projection));

    glUniform4f(
        glGetUniformLocation(graffitiShader, "inkColor"),
        0.32f, 0.045f, 0.035f, 0.82f);

    glUniform1i(
        glGetUniformLocation(graffitiShader, "graffitiAtlas"),
        0);

    glBindTexture(GL_TEXTURE_2D, graffitiAtlasTexture);

    glBindVertexArray(graffitiVAO);
    glBindBuffer(GL_ARRAY_BUFFER, graffitiVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
        vertices.data(),
        GL_DYNAMIC_DRAW);

    glDrawArrays(
        GL_TRIANGLES,
        0,
        static_cast<GLsizei>(vertices.size() / 5));

    glBindVertexArray(static_cast<GLuint>(previousVAO));
    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(previousArrayBuffer));

    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
    glActiveTexture(static_cast<GLenum>(previousActiveTexture));

    glBlendFuncSeparate(
        previousBlendSrcRGB,
        previousBlendDstRGB,
        previousBlendSrcAlpha,
        previousBlendDstAlpha);

    glDepthMask(previousDepthMask);

    if (!previousBlend)
        glDisable(GL_BLEND);

    if (!previousDepthTest)
        glDisable(GL_DEPTH_TEST);

    glUseProgram(static_cast<GLuint>(previousProgram));
}
unsigned int compileMenuWarningShader()
{
    const char *vs = R"(
        #version 330 core
        layout(location=0) in vec3 aPos;
        layout(location=1) in vec2 aUV;
        uniform mat4 view;
        uniform mat4 projection;
        out vec2 uv;
        void main() {
            uv = aUV;
            gl_Position = projection * view * vec4(aPos, 1.0);
        }
    )";
    const char *fs = R"(
        #version 330 core
        in vec2 uv;
        uniform sampler2D wallTexture;
        out vec4 FragColor;
        void main() {
            FragColor = texture(wallTexture, uv);
        }
    )";

    auto compile = [](GLenum type, const char *source) -> GLuint
    {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        GLint ok = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char log[2048]{};
            glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            glDeleteShader(shader);
            throw std::runtime_error(std::string("Menu warning shader: ") + log);
        }
        return shader;
    };

    GLuint vertex = compile(GL_VERTEX_SHADER, vs);
    GLuint fragment = 0;
    try
    {
        fragment = compile(GL_FRAGMENT_SHADER, fs);
        GLuint program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glLinkProgram(program);
        GLint ok = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        if (!ok)
        {
            char log[2048]{};
            glGetProgramInfoLog(program, sizeof(log), nullptr, log);
            glDeleteProgram(program);
            throw std::runtime_error(std::string("Menu warning shader link: ") + log);
        }
        return program;
    }
    catch (...)
    {
        glDeleteShader(vertex);
        if (fragment)
            glDeleteShader(fragment);
        throw;
    }
}

void setupMenuWarningTexture()
{
    const std::string path = "assets/textures/menu_warning_wall.bmp";
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Cannot open " + path);

    unsigned char header[54]{};
    file.read(reinterpret_cast<char *>(header), 54);
    if (!file || header[0] != 'B' || header[1] != 'M')
        throw std::runtime_error("Invalid menu warning BMP.");

    auto u32 = [&](int i) -> unsigned int
    {
        return static_cast<unsigned int>(header[i]) |
               (static_cast<unsigned int>(header[i + 1]) << 8) |
               (static_cast<unsigned int>(header[i + 2]) << 16) |
               (static_cast<unsigned int>(header[i + 3]) << 24);
    };
    auto u16 = [&](int i) -> unsigned int
    {
        return static_cast<unsigned int>(header[i]) |
               (static_cast<unsigned int>(header[i + 1]) << 8);
    };

    const unsigned int offset = u32(10);
    const int width = static_cast<int>(u32(18));
    const int signedHeight = static_cast<int>(u32(22));
    const unsigned int bpp = u16(28);
    if (width <= 0 || signedHeight == 0 || (bpp != 24 && bpp != 32))
        throw std::runtime_error("Unsupported menu warning BMP format.");

    const int height = signedHeight < 0 ? -signedHeight : signedHeight;
    const int channels = static_cast<int>(bpp / 8);
    const unsigned int stride = (static_cast<unsigned int>(width * channels) + 3u) & ~3u;
    std::vector<unsigned char> raw(static_cast<size_t>(stride) * height);
    file.seekg(offset, std::ios::beg);
    file.read(reinterpret_cast<char *>(raw.data()), raw.size());
    if (!file)
        throw std::runtime_error("Could not read menu warning BMP pixels.");

    std::vector<unsigned char> rgb(static_cast<size_t>(width) * height * 3);
    for (int y = 0; y < height; ++y)
    {
        const int sourceY = signedHeight > 0 ? height - 1 - y : y;
        for (int x = 0; x < width; ++x)
        {
            const size_t src = static_cast<size_t>(sourceY) * stride + x * channels;
            const size_t dst = (static_cast<size_t>(y) * width + x) * 3;
            rgb[dst] = raw[src + 2];
            rgb[dst + 1] = raw[src + 1];
            rgb[dst + 2] = raw[src];
        }
    }

    glGenTextures(1, &menuWarningTexture);
    glBindTexture(GL_TEXTURE_2D, menuWarningTexture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    menuWarningShader = compileMenuWarningShader();

    const float vertices[] = {
        -1.15f, -0.67f, 0.0f, 0.0f, 1.0f,
        1.15f, -0.67f, 0.0f, 1.0f, 1.0f,
        1.15f, 0.67f, 0.0f, 1.0f, 0.0f,
        -1.15f, -0.67f, 0.0f, 0.0f, 1.0f,
        1.15f, 0.67f, 0.0f, 1.0f, 0.0f,
        -1.15f, 0.67f, 0.0f, 0.0f, 0.0f};

    glGenVertexArrays(1, &menuWarningVAO);
    glGenBuffers(1, &menuWarningVBO);
    glBindVertexArray(menuWarningVAO);
    glBindBuffer(GL_ARRAY_BUFFER, menuWarningVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float),
                          reinterpret_cast<void *>(3 * sizeof(float)));
    glBindVertexArray(0);
    std::cout << "[MENU] Realistic warning wall texture loaded." << std::endl;
}

void drawMenuWarningTexture(const glm::mat4 &view, const glm::mat4 &projection)
{
    if (!menuWarningShader || !menuWarningTexture)
        return;

    const glm::vec3 origin(4.875f, 2.0f, 1.0f);
    const glm::vec3 right(0.0f, 0.0f, 1.0f);
    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    const glm::vec3 normal(-1.0f, 0.0f, 0.0f);

    glm::mat4 model(1.0f);
    model[3] = glm::vec4(origin + normal * 0.012f, 1.0f);

    const float vertices[] = {
        -1.15f, -0.67f, 0.0f, 0.0f, 1.0f,
        1.15f, -0.67f, 0.0f, 1.0f, 1.0f,
        1.15f, 0.67f, 0.0f, 1.0f, 0.0f,
        -1.15f, -0.67f, 0.0f, 0.0f, 1.0f,
        1.15f, 0.67f, 0.0f, 1.0f, 0.0f,
        -1.15f, 0.67f, 0.0f, 0.0f, 0.0f};
    std::vector<float> world;
    world.reserve(30);
    for (int i = 0; i < 6; ++i)
    {
        glm::vec3 p = origin + right * vertices[i * 5] +
                      up * vertices[i * 5 + 1] + normal * 0.012f;
        world.insert(world.end(), {p.x, p.y, p.z, vertices[i * 5 + 3], vertices[i * 5 + 4]});
    }

    GLint oldProgram = 0, oldVAO = 0, oldTexture = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &oldProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &oldVAO);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTexture);

    glUseProgram(menuWarningShader);
    glUniformMatrix4fv(glGetUniformLocation(menuWarningShader, "view"),
                       1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(menuWarningShader, "projection"),
                       1, GL_FALSE, glm::value_ptr(projection));
    glUniform1i(glGetUniformLocation(menuWarningShader, "wallTexture"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, menuWarningTexture);
    glBindVertexArray(menuWarningVAO);
    glBindBuffer(GL_ARRAY_BUFFER, menuWarningVBO);
    glBufferData(GL_ARRAY_BUFFER, world.size() * sizeof(float), world.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(oldTexture));
    glBindVertexArray(static_cast<GLuint>(oldVAO));
    glUseProgram(static_cast<GLuint>(oldProgram));
}

void drawMenuWallDoodle(const glm::mat4 &view, const glm::mat4 &projection)
{
    if (!graffitiShader || !menuGraffitiAtlasTexture || !menuGraffitiSolidTexture || !graffitiVAO || !graffitiVBO)
        return;

    const std::array<std::string, 2> lines = {
        "DON'T LOOK",
        "BACK."};

    const glm::vec3 origin(4.875f, 2.0f, 1.0f);
    const glm::vec3 right(0.0f, 0.0f, 1.0f);
    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    const glm::vec3 normal(-1.0f, 0.0f, 0.0f);

    constexpr float glyphScale = 0.0042f;
    constexpr float glyphHeight = 0.46f;
    constexpr float letterSpacing = 0.025f;
    constexpr float lineSpacing = 0.58f;

    std::vector<float> vertices;
    vertices.reserve(1200);

    for (size_t row = 0; row < lines.size(); ++row)
    {
        const std::string &line = lines[row];
        float lineWidth = 0.0f;

        for (unsigned char c : line)
        {
            if (c >= 32 && c <= 126)
                lineWidth += menuGraffitiGlyphs[c - 32].advance * glyphScale + letterSpacing;
        }

        lineWidth = std::max(0.0f, lineWidth - letterSpacing);
        float cursor = -lineWidth * 0.5f;
        const float baseline = 0.30f - static_cast<float>(row) * lineSpacing;

        for (unsigned char c : line)
        {
            if (c < 32 || c > 126)
                continue;

            const GraffitiGlyph &g = menuGraffitiGlyphs[c - 32];
            const float advance = g.advance * glyphScale;

            if (c == ' ')
            {
                cursor += advance + letterSpacing;
                continue;
            }

            const float width = std::max(0.06f, advance);
            const float x = cursor + advance * 0.5f;

            auto pos = [&](float px, float py)
            {
                return origin + right * px + up * py + normal * 0.004f;
            };

            const glm::vec3 tl = pos(x - width * 0.5f, baseline + glyphHeight * 0.5f);
            const glm::vec3 bl = pos(x - width * 0.5f, baseline - glyphHeight * 0.5f);
            const glm::vec3 br = pos(x + width * 0.5f, baseline - glyphHeight * 0.5f);
            const glm::vec3 tr = pos(x + width * 0.5f, baseline + glyphHeight * 0.5f);

            auto add = [&](const glm::vec3 &p, float u, float v)
            {
                vertices.insert(vertices.end(), {p.x, p.y, p.z, u, v});
            };

            add(tl, g.u0, g.v0);
            add(bl, g.u0, g.v1);
            add(br, g.u1, g.v1);
            add(tl, g.u0, g.v0);
            add(br, g.u1, g.v1);
            add(tr, g.u1, g.v0);

            cursor += advance + letterSpacing;
        }
    }

    GLint oldProgram = 0, oldVAO = 0, oldBuffer = 0;
    GLint oldActiveTexture = 0, oldTexture = 0;
    GLint oldSrcRGB = 0, oldDstRGB = 0, oldSrcAlpha = 0, oldDstAlpha = 0;
    GLboolean oldDepthMask = GL_TRUE;

    glGetIntegerv(GL_CURRENT_PROGRAM, &oldProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &oldVAO);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &oldBuffer);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &oldActiveTexture);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTexture);
    glGetIntegerv(GL_BLEND_SRC_RGB, &oldSrcRGB);
    glGetIntegerv(GL_BLEND_DST_RGB, &oldDstRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &oldSrcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &oldDstAlpha);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &oldDepthMask);

    const GLboolean oldBlend = glIsEnabled(GL_BLEND);
    const GLboolean oldDepthTest = glIsEnabled(GL_DEPTH_TEST);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(graffitiShader);
    glUniformMatrix4fv(glGetUniformLocation(graffitiShader, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(graffitiShader, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniform4f(glGetUniformLocation(graffitiShader, "inkColor"), 0.24f, 0.035f, 0.025f, 0.88f);
    glUniform1i(glGetUniformLocation(graffitiShader, "graffitiAtlas"), 0);

    glBindTexture(GL_TEXTURE_2D, menuGraffitiAtlasTexture);
    glBindVertexArray(graffitiVAO);
    glBindBuffer(GL_ARRAY_BUFFER, graffitiVBO);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(float)), vertices.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size() / 5));
    // MENU_DOODLE_EYE_BLOOD: distressed eye with blood crossing the warning.
    std::vector<float> eyeFill, eyeInk, irisVertices, pupilVertices, bloodVertices, bloodHighlights, clawVertices;

    auto shapePos = [&](float x, float y, float offset = 0.006f)
    {
        return origin + right * x + up * y + normal * offset;
    };

    auto vertex = [&](std::vector<float> &out, float x, float y, float offset = 0.006f)
    {
        glm::vec3 p = shapePos(x, y, offset);
        out.insert(out.end(), {p.x, p.y, p.z, 0.5f, 0.5f});
    };

    auto triangle = [&](std::vector<float> &out, float ax, float ay, float bx, float by, float cx, float cy)
    {
        vertex(out, ax, ay);
        vertex(out, bx, by);
        vertex(out, cx, cy);
    };

    auto stroke = [&](std::vector<float> &out, float x1, float y1, float x2, float y2, float width)
    {
        glm::vec2 d(x2 - x1, y2 - y1);
        float len = glm::length(d);
        if (len < 0.0001f)
            return;
        d /= len;
        glm::vec2 n(-d.y * width * 0.5f, d.x * width * 0.5f);
        triangle(out, x1 + n.x, y1 + n.y, x1 - n.x, y1 - n.y, x2 - n.x, y2 - n.y);
        triangle(out, x1 + n.x, y1 + n.y, x2 - n.x, y2 - n.y, x2 + n.x, y2 + n.y);
    };

    // Jagged claw marks surrounding and tearing through the warning.
    stroke(clawVertices, -1.00f, 0.43f, -0.79f, 0.12f, 0.035f);
    stroke(clawVertices, -0.79f, 0.12f, -0.91f, -0.12f, 0.025f);
    stroke(clawVertices, -0.72f, 0.39f, -0.55f, 0.05f, 0.030f);
    stroke(clawVertices, -0.55f, 0.05f, -0.68f, -0.32f, 0.022f);
    stroke(clawVertices, -0.43f, 0.31f, -0.30f, 0.02f, 0.024f);
    stroke(clawVertices, 0.70f, 0.42f, 0.88f, 0.12f, 0.035f);
    stroke(clawVertices, 0.88f, 0.12f, 0.76f, -0.19f, 0.026f);
    stroke(clawVertices, 0.92f, 0.35f, 1.08f, 0.02f, 0.030f);
    stroke(clawVertices, 1.08f, 0.02f, 0.00f + 0.96f, -0.34f, 0.022f);
    stroke(clawVertices, 0.55f, 0.28f, 0.67f, -0.08f, 0.024f);

    // Short frantic scratches and cuts.
    stroke(clawVertices, -1.10f, -0.42f, -0.94f, -0.51f, 0.014f);
    stroke(clawVertices, -0.88f, 0.55f, -0.78f, 0.49f, 0.012f);
    stroke(clawVertices, 0.96f, 0.54f, 1.08f, 0.48f, 0.013f);
    stroke(clawVertices, 0.83f, -0.53f, 1.00f, -0.59f, 0.015f);
    stroke(clawVertices, -0.38f, -0.58f, -0.23f, -0.64f, 0.012f);
    stroke(clawVertices, 0.48f, 0.61f, 0.60f, 0.55f, 0.012f);
    auto circle = [&](std::vector<float> &out, float cx, float cy, float radius, int segments)
    {
        for (int i = 0; i < segments; ++i)
        {
            float a0 = 6.2831853f * i / segments;
            float a1 = 6.2831853f * (i + 1) / segments;
            triangle(out, cx, cy,
                     cx + std::cos(a0) * radius, cy + std::sin(a0) * radius,
                     cx + std::cos(a1) * radius, cy + std::sin(a1) * radius);
        }
    };

    // Dirty, slightly asymmetric eyeball.
    const float eyeY = 1.02f;
    for (int i = 0; i < 32; ++i)
    {
        float x0 = -0.39f + 0.78f * i / 32.0f;
        float x1 = -0.39f + 0.78f * (i + 1) / 32.0f;
        float t0 = x0 / 0.39f, t1 = x1 / 0.39f;
        float h0 = std::sqrt(std::max(0.0f, 1.0f - t0 * t0));
        float h1 = std::sqrt(std::max(0.0f, 1.0f - t1 * t1));
        float top0 = eyeY + 0.145f * h0;
        float top1 = eyeY + 0.145f * h1;
        float bot0 = eyeY - 0.105f * h0;
        float bot1 = eyeY - 0.105f * h1;
        triangle(eyeFill, x0, top0, x0, bot0, x1, bot1);
        triangle(eyeFill, x0, top0, x1, bot1, x1, top1);

        stroke(eyeInk, x0, top0, x1, top1, 0.025f);
        stroke(eyeInk, x0, bot0, x1, bot1, 0.020f);
    }

    // Torn eyelid creases and corners.
    stroke(eyeInk, -0.39f, eyeY, -0.49f, eyeY + 0.045f, 0.026f);
    stroke(eyeInk, -0.49f, eyeY + 0.045f, -0.53f, eyeY + 0.015f, 0.012f);
    stroke(eyeInk, 0.38f, eyeY, 0.48f, eyeY - 0.035f, 0.028f);
    stroke(eyeInk, 0.48f, eyeY - 0.035f, 0.52f, eyeY + 0.005f, 0.012f);
    stroke(eyeInk, -0.25f, 1.19f, -0.12f, 1.225f, 0.012f);
    stroke(eyeInk, 0.17f, 1.205f, 0.29f, 1.17f, 0.010f);
    stroke(eyeInk, -0.30f, 0.91f, -0.18f, 0.885f, 0.010f);

    // Bloodshot veins in the sclera.
    stroke(eyeInk, -0.31f, 1.045f, -0.22f, 1.075f, 0.008f);
    stroke(eyeInk, -0.22f, 1.075f, -0.17f, 1.055f, 0.006f);
    stroke(eyeInk, 0.28f, 1.04f, 0.20f, 1.075f, 0.008f);
    stroke(eyeInk, 0.20f, 1.075f, 0.16f, 1.055f, 0.006f);

    // Iris and pupil.
    circle(irisVertices, 0.035f, 1.015f, 0.090f, 32);
    circle(pupilVertices, 0.045f, 1.015f, 0.036f, 24);

    // Blood runs out of the lower-right eyelid, then snakes across both lines.
    stroke(bloodVertices, 0.18f, 0.94f, 0.20f, 0.78f, 0.075f);
    stroke(bloodVertices, 0.20f, 0.78f, 0.12f, 0.60f, 0.060f);
    stroke(bloodVertices, 0.12f, 0.60f, 0.18f, 0.43f, 0.050f);
    stroke(bloodVertices, 0.18f, 0.43f, 0.02f, 0.25f, 0.065f);
    stroke(bloodVertices, 0.02f, 0.25f, 0.10f, 0.07f, 0.048f);
    stroke(bloodVertices, 0.10f, 0.07f, 0.28f, -0.10f, 0.058f);
    stroke(bloodVertices, 0.28f, -0.10f, 0.19f, -0.29f, 0.043f);
    stroke(bloodVertices, 0.19f, -0.29f, 0.32f, -0.48f, 0.052f);
    stroke(bloodVertices, 0.32f, -0.48f, 0.29f, -0.70f, 0.035f);

    // Secondary trails branching from the main stream.
    stroke(bloodVertices, 0.14f, 0.55f, -0.02f, 0.43f, 0.025f);
    stroke(bloodVertices, -0.02f, 0.43f, -0.10f, 0.30f, 0.014f);
    stroke(bloodVertices, 0.05f, 0.18f, -0.12f, 0.04f, 0.022f);
    stroke(bloodVertices, -0.12f, 0.04f, -0.16f, -0.13f, 0.012f);
    stroke(bloodVertices, 0.24f, -0.19f, 0.42f, -0.31f, 0.020f);
    stroke(bloodVertices, 0.42f, -0.31f, 0.46f, -0.44f, 0.011f);

    // Irregular hanging drops and splashes.
    circle(bloodVertices, 0.29f, -0.73f, 0.040f, 12);
    circle(bloodVertices, -0.16f, -0.16f, 0.022f, 10);
    circle(bloodVertices, 0.46f, -0.47f, 0.026f, 10);
    circle(bloodVertices, 0.19f, 0.75f, 0.035f, 12);
    triangle(bloodVertices, 0.25f, -0.70f, 0.33f, -0.70f, 0.29f, -0.82f);
    triangle(bloodVertices, -0.18f, -0.12f, -0.13f, -0.13f, -0.17f, -0.24f);

    // Wet highlights make the blood read as a thick, uneven smear.
    stroke(bloodHighlights, 0.17f, 0.82f, 0.15f, 0.65f, 0.009f);
    stroke(bloodHighlights, 0.14f, 0.39f, 0.08f, 0.29f, 0.008f);
    stroke(bloodHighlights, 0.12f, -0.01f, 0.19f, -0.09f, 0.007f);
    stroke(bloodHighlights, 0.30f, -0.34f, 0.31f, -0.43f, 0.006f);

    // Jagged claw marks surrounding and tearing through the warning.
    stroke(clawVertices, -1.00f, 0.43f, -0.79f, 0.12f, 0.035f);
    stroke(clawVertices, -0.79f, 0.12f, -0.91f, -0.12f, 0.025f);
    stroke(clawVertices, -0.72f, 0.39f, -0.55f, 0.05f, 0.030f);
    stroke(clawVertices, -0.55f, 0.05f, -0.68f, -0.32f, 0.022f);
    stroke(clawVertices, -0.43f, 0.31f, -0.30f, 0.02f, 0.024f);
    stroke(clawVertices, 0.70f, 0.42f, 0.88f, 0.12f, 0.035f);
    stroke(clawVertices, 0.88f, 0.12f, 0.76f, -0.19f, 0.026f);
    stroke(clawVertices, 0.92f, 0.35f, 1.08f, 0.02f, 0.030f);
    stroke(clawVertices, 1.08f, 0.02f, 0.00f + 0.96f, -0.34f, 0.022f);
    stroke(clawVertices, 0.55f, 0.28f, 0.67f, -0.08f, 0.024f);

    // Short frantic scratches and cuts.
    stroke(clawVertices, -1.10f, -0.42f, -0.94f, -0.51f, 0.014f);
    stroke(clawVertices, -0.88f, 0.55f, -0.78f, 0.49f, 0.012f);
    stroke(clawVertices, 0.96f, 0.54f, 1.08f, 0.48f, 0.013f);
    stroke(clawVertices, 0.83f, -0.53f, 1.00f, -0.59f, 0.015f);
    stroke(clawVertices, -0.38f, -0.58f, -0.23f, -0.64f, 0.012f);
    stroke(clawVertices, 0.48f, 0.61f, 0.60f, 0.55f, 0.012f);
    // Jagged claw marks surrounding and tearing through the warning.
    stroke(clawVertices, -1.00f, 0.43f, -0.79f, 0.12f, 0.035f);
    stroke(clawVertices, -0.79f, 0.12f, -0.91f, -0.12f, 0.025f);
    stroke(clawVertices, -0.72f, 0.39f, -0.55f, 0.05f, 0.030f);
    stroke(clawVertices, -0.55f, 0.05f, -0.68f, -0.32f, 0.022f);
    stroke(clawVertices, -0.43f, 0.31f, -0.30f, 0.02f, 0.024f);
    stroke(clawVertices, 0.70f, 0.42f, 0.88f, 0.12f, 0.035f);
    stroke(clawVertices, 0.88f, 0.12f, 0.76f, -0.19f, 0.026f);
    stroke(clawVertices, 0.92f, 0.35f, 1.08f, 0.02f, 0.030f);
    stroke(clawVertices, 1.08f, 0.02f, 0.00f + 0.96f, -0.34f, 0.022f);
    stroke(clawVertices, 0.55f, 0.28f, 0.67f, -0.08f, 0.024f);

    // Short frantic scratches and cuts.
    stroke(clawVertices, -1.10f, -0.42f, -0.94f, -0.51f, 0.014f);
    stroke(clawVertices, -0.88f, 0.55f, -0.78f, 0.49f, 0.012f);
    stroke(clawVertices, 0.96f, 0.54f, 1.08f, 0.48f, 0.013f);
    stroke(clawVertices, 0.83f, -0.53f, 1.00f, -0.59f, 0.015f);
    stroke(clawVertices, -0.38f, -0.58f, -0.23f, -0.64f, 0.012f);
    stroke(clawVertices, 0.48f, 0.61f, 0.60f, 0.55f, 0.012f);
    // Jagged claw marks surrounding and tearing through the warning.
    stroke(clawVertices, -1.00f, 0.43f, -0.79f, 0.12f, 0.035f);
    stroke(clawVertices, -0.79f, 0.12f, -0.91f, -0.12f, 0.025f);
    stroke(clawVertices, -0.72f, 0.39f, -0.55f, 0.05f, 0.030f);
    stroke(clawVertices, -0.55f, 0.05f, -0.68f, -0.32f, 0.022f);
    stroke(clawVertices, -0.43f, 0.31f, -0.30f, 0.02f, 0.024f);
    stroke(clawVertices, 0.70f, 0.42f, 0.88f, 0.12f, 0.035f);
    stroke(clawVertices, 0.88f, 0.12f, 0.76f, -0.19f, 0.026f);
    stroke(clawVertices, 0.92f, 0.35f, 1.08f, 0.02f, 0.030f);
    stroke(clawVertices, 1.08f, 0.02f, 0.00f + 0.96f, -0.34f, 0.022f);
    stroke(clawVertices, 0.55f, 0.28f, 0.67f, -0.08f, 0.024f);

    // Short frantic scratches and cuts.
    stroke(clawVertices, -1.10f, -0.42f, -0.94f, -0.51f, 0.014f);
    stroke(clawVertices, -0.88f, 0.55f, -0.78f, 0.49f, 0.012f);
    stroke(clawVertices, 0.96f, 0.54f, 1.08f, 0.48f, 0.013f);
    stroke(clawVertices, 0.83f, -0.53f, 1.00f, -0.59f, 0.015f);
    stroke(clawVertices, -0.38f, -0.58f, -0.23f, -0.64f, 0.012f);
    stroke(clawVertices, 0.48f, 0.61f, 0.60f, 0.55f, 0.012f);
    glBindTexture(GL_TEXTURE_2D, menuGraffitiSolidTexture);
    auto drawShape = [&](const std::vector<float> &data, float r, float g, float b, float a)
    {
        if (data.empty())
            return;
        glUniform4f(glGetUniformLocation(graffitiShader, "inkColor"), r, g, b, a);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(data.size() * sizeof(float)),
                     data.data(), GL_DYNAMIC_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(data.size() / 5));
    };

    drawShape(eyeInk, 0.055f, 0.012f, 0.014f, 0.98f);
    drawShape(clawVertices, 0.035f, 0.006f, 0.010f, 0.92f);
    drawShape(irisVertices, 0.30f, 0.018f, 0.025f, 1.0f);
    drawShape(pupilVertices, 0.008f, 0.003f, 0.004f, 1.0f);
    drawShape(bloodVertices, 0.25f, 0.008f, 0.016f, 0.94f);
    drawShape(bloodHighlights, 0.48f, 0.045f, 0.045f, 0.55f);

    glBindVertexArray(static_cast<GLuint>(oldVAO));
    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(oldBuffer));
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(oldTexture));
    glActiveTexture(static_cast<GLenum>(oldActiveTexture));
    glBlendFuncSeparate(oldSrcRGB, oldDstRGB, oldSrcAlpha, oldDstAlpha);
    glDepthMask(oldDepthMask);

    if (!oldBlend)
        glDisable(GL_BLEND);
    if (!oldDepthTest)
        glDisable(GL_DEPTH_TEST);
    glUseProgram(static_cast<GLuint>(oldProgram));
}
unsigned int compilePngWallDecalShader()
{
    const char *vertexSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPosition;
        layout (location = 1) in vec2 aTexCoord;

        uniform mat4 view;
        uniform mat4 projection;

        out vec2 TexCoord;

        void main()
        {
            TexCoord = aTexCoord;
            gl_Position = projection * view * vec4(aPosition, 1.0);
        }
    )";

    const char *fragmentSource = R"(
        #version 330 core
        in vec2 TexCoord;
        out vec4 FragColor;

        uniform sampler2D decalTexture;

        void main()
        {
            vec4 color = texture(decalTexture, TexCoord);
            if (color.a < 0.01)
                discard;
            FragColor = color;
        }
    )";

    auto compileStage = [](GLenum type, const char *source) -> GLuint
    {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        GLint success = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

        if (!success)
        {
            GLint length = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
            std::string log(static_cast<size_t>(std::max(1, length)), '\0');
            glGetShaderInfoLog(shader, length, nullptr, log.data());
            glDeleteShader(shader);
            throw std::runtime_error("PNG decal shader compilation failed: " + log);
        }

        return shader;
    };

    GLuint vertex = compileStage(GL_VERTEX_SHADER, vertexSource);
    GLuint fragment = 0;
    GLuint program = 0;

    try
    {
        fragment = compileStage(GL_FRAGMENT_SHADER, fragmentSource);
        program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glLinkProgram(program);

        GLint success = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &success);

        if (!success)
        {
            GLint length = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
            std::string log(static_cast<size_t>(std::max(1, length)), '\0');
            glGetProgramInfoLog(program, length, nullptr, log.data());
            throw std::runtime_error("PNG decal shader link failed: " + log);
        }
    }
    catch (...)
    {
        if (program)
            glDeleteProgram(program);
        if (fragment)
            glDeleteShader(fragment);
        glDeleteShader(vertex);
        throw;
    }

    glDetachShader(program, vertex);
    glDetachShader(program, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    return program;
}

void setupPngWallDecalRenderer()
{
    const std::string path =
        "C:/Users/Khen/Downloads/nowaytohide.png";

    int channels = 0;
    stbi_uc *pixels = stbi_load(
        path.c_str(),
        &pngWallDecalWidth,
        &pngWallDecalHeight,
        &channels,
        STBI_rgb_alpha);

    if (!pixels)
    {
        std::cerr << "[PNG DECAL] Failed to load " << path
                  << ": " << stbi_failure_reason() << "\n";
        return;
    }

    pngWallDecalShader = compilePngWallDecalShader();

    glGenTextures(1, &pngWallDecalTexture);
    glBindTexture(GL_TEXTURE_2D, pngWallDecalTexture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D, 0, GL_RGBA8,
        pngWallDecalWidth, pngWallDecalHeight, 0,
        GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(pixels);

    glGenVertexArrays(1, &pngWallDecalVAO);
    glGenBuffers(1, &pngWallDecalVBO);

    glBindVertexArray(pngWallDecalVAO);
    glBindBuffer(GL_ARRAY_BUFFER, pngWallDecalVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(6 * 5 * sizeof(float)),
        nullptr,
        GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        5 * sizeof(float), reinterpret_cast<void *>(0));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1, 2, GL_FLOAT, GL_FALSE,
        5 * sizeof(float),
        reinterpret_cast<void *>(3 * sizeof(float)));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    std::cout << "[PNG DECAL] Loaded original transparent PNG: "
              << pngWallDecalWidth << "x" << pngWallDecalHeight << "\n";
}

void drawPngWallDecal(
    const glm::mat4 &view,
    const glm::mat4 &projection,
    const glm::vec3 &wallCenter,
    const glm::vec3 &wallNormal,
    const glm::vec3 &wallRight,
    float requestedHeight,
    float maxWidth)
{
    if (!pngWallDecalShader || !pngWallDecalTexture ||
        !pngWallDecalVAO || !pngWallDecalVBO ||
        pngWallDecalWidth <= 0 || pngWallDecalHeight <= 0)
        return;

    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    const float aspect =
        static_cast<float>(pngWallDecalWidth) /
        static_cast<float>(pngWallDecalHeight);

    float height = requestedHeight;
    float width = height * aspect;

    if (width > maxWidth)
    {
        width = maxWidth;
        height = width / aspect;
    }

    const glm::vec3 center = wallCenter + wallNormal * 0.018f;

    const glm::vec3 topLeft =
        center - wallRight * (width * 0.5f) + up * (height * 0.5f);
    const glm::vec3 bottomLeft =
        center - wallRight * (width * 0.5f) - up * (height * 0.5f);
    const glm::vec3 bottomRight =
        center + wallRight * (width * 0.5f) - up * (height * 0.5f);
    const glm::vec3 topRight =
        center + wallRight * (width * 0.5f) + up * (height * 0.5f);

    std::vector<float> vertices;
    vertices.reserve(30);

    auto addVertex = [&](const glm::vec3 &p, float u, float v)
    {
        vertices.push_back(p.x);
        vertices.push_back(p.y);
        vertices.push_back(p.z);
        vertices.push_back(u);
        vertices.push_back(v);
    };

    // Flip V so the original top-down PNG is displayed upright.
    addVertex(topLeft, 0.0f, 1.0f);
    addVertex(bottomLeft, 0.0f, 0.0f);
    addVertex(bottomRight, 1.0f, 0.0f);

    addVertex(topLeft, 0.0f, 1.0f);
    addVertex(bottomRight, 1.0f, 0.0f);
    addVertex(topRight, 1.0f, 1.0f);

    GLint oldProgram = 0;
    GLint oldVAO = 0;
    GLint oldBuffer = 0;
    GLint oldActiveTexture = 0;
    GLint oldTexture0 = 0;
    GLint oldSrcRGB = 0;
    GLint oldDstRGB = 0;
    GLint oldSrcAlpha = 0;
    GLint oldDstAlpha = 0;
    GLboolean oldDepthMask = GL_TRUE;

    glGetIntegerv(GL_CURRENT_PROGRAM, &oldProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &oldVAO);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &oldBuffer);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &oldActiveTexture);

    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTexture0);

    glGetIntegerv(GL_BLEND_SRC_RGB, &oldSrcRGB);
    glGetIntegerv(GL_BLEND_DST_RGB, &oldDstRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &oldSrcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &oldDstAlpha);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &oldDepthMask);

    const GLboolean oldBlend = glIsEnabled(GL_BLEND);
    const GLboolean oldDepthTest = glIsEnabled(GL_DEPTH_TEST);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(pngWallDecalShader);

    glUniformMatrix4fv(
        glGetUniformLocation(pngWallDecalShader, "view"),
        1, GL_FALSE, glm::value_ptr(view));

    glUniformMatrix4fv(
        glGetUniformLocation(pngWallDecalShader, "projection"),
        1, GL_FALSE, glm::value_ptr(projection));

    glUniform1i(
        glGetUniformLocation(pngWallDecalShader, "decalTexture"), 0);

    glBindTexture(GL_TEXTURE_2D, pngWallDecalTexture);
    glBindVertexArray(pngWallDecalVAO);
    glBindBuffer(GL_ARRAY_BUFFER, pngWallDecalVBO);

    glBufferSubData(
        GL_ARRAY_BUFFER, 0,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
        vertices.data());

    glDrawArrays(GL_TRIANGLES, 0, 6);

    glBindVertexArray(static_cast<GLuint>(oldVAO));
    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(oldBuffer));
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(oldTexture0));
    glActiveTexture(static_cast<GLenum>(oldActiveTexture));

    glBlendFuncSeparate(oldSrcRGB, oldDstRGB, oldSrcAlpha, oldDstAlpha);
    glDepthMask(oldDepthMask);

    if (!oldBlend)
        glDisable(GL_BLEND);
    if (!oldDepthTest)
        glDisable(GL_DEPTH_TEST);

    glUseProgram(static_cast<GLuint>(oldProgram));
}

void cleanupPngWallDecalRenderer()
{
    if (pngWallDecalTexture)
        glDeleteTextures(1, &pngWallDecalTexture);
    if (pngWallDecalShader)
        glDeleteProgram(pngWallDecalShader);
    if (pngWallDecalVAO)
        glDeleteVertexArrays(1, &pngWallDecalVAO);
    if (pngWallDecalVBO)
        glDeleteBuffers(1, &pngWallDecalVBO);

    pngWallDecalTexture = 0;
    pngWallDecalShader = 0;
    pngWallDecalVAO = 0;
    pngWallDecalVBO = 0;
    pngWallDecalWidth = 0;
    pngWallDecalHeight = 0;
}

void cleanupGraffitiRenderer()
{
    if (menuWarningTexture)
        glDeleteTextures(1, &menuWarningTexture);
    if (menuWarningShader)
        glDeleteProgram(menuWarningShader);
    if (menuWarningVAO)
        glDeleteVertexArrays(1, &menuWarningVAO);
    if (menuWarningVBO)
        glDeleteBuffers(1, &menuWarningVBO);
    menuWarningTexture = menuWarningShader = menuWarningVAO = menuWarningVBO = 0;

    if (menuGraffitiSolidTexture)
        glDeleteTextures(1, &menuGraffitiSolidTexture);
    if (menuGraffitiAtlasTexture)
        glDeleteTextures(1, &menuGraffitiAtlasTexture);
    menuGraffitiSolidTexture = 0;
    menuGraffitiAtlasTexture = 0;
    if (graffitiAtlasTexture)
        glDeleteTextures(1, &graffitiAtlasTexture);

    if (graffitiVAO)
        glDeleteVertexArrays(1, &graffitiVAO);

    if (graffitiVBO)
        glDeleteBuffers(1, &graffitiVBO);

    if (graffitiShader)
        glDeleteProgram(graffitiShader);

    graffitiAtlasTexture = 0;
    graffitiVAO = 0;
    graffitiVBO = 0;
    graffitiShader = 0;
    graffitiWallConfigured = false;
}
void cleanupHudFontRenderer()
{
    if (hudFontTexture)
        glDeleteTextures(1, &hudFontTexture);
    if (hudFontVAO)
        glDeleteVertexArrays(1, &hudFontVAO);
    if (hudFontVBO)
        glDeleteBuffers(1, &hudFontVBO);
    if (hudFontShader)
        glDeleteProgram(hudFontShader);
    hudFontTexture = hudFontVAO = hudFontVBO = hudFontShader = 0;
}

void drawHudTextAt(
    const std::string &text,
    float centerX,
    float centerY,
    float pixelSize,
    const glm::vec4 &color)
{
    if (text.empty() || !hudFontShader || !hudFontTexture || pixelSize <= 0.0f)
        return;

    const float targetHeightPixels = pixelSize * 8.4f * (static_cast<float>(HEIGHT) * 0.5f);
    const float scale = targetHeightPixels / std::max(1.0f, hudFontLineHeight);
    float totalWidthPixels = 0.0f;
    for (unsigned char ch : text)
    {
        const int code = (ch >= 32 && ch <= 126) ? ch : static_cast<unsigned char>('?');
        totalWidthPixels += hudFontGlyphs[static_cast<size_t>(code - 32)].advance * scale;
    }

    const float centerPixelsX = (centerX + 1.0f) * static_cast<float>(WIDTH) * 0.5f;
    float cursorPixels = centerPixelsX - totalWidthPixels * 0.5f;
    const float centerPixelsY = (1.0f - centerY) * static_cast<float>(HEIGHT) * 0.5f;
    const float topPixels = centerPixelsY - targetHeightPixels * 0.5f;
    const float baselinePixels = topPixels + (hudFontAscent * scale) +
                                 std::max(0.0f, (targetHeightPixels - hudFontLineHeight * scale) * 0.5f);

    GLint previousProgram = 0;
    GLint previousTexture = 0;
    GLint previousActiveTexture = GL_TEXTURE0;
    const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(hudFontShader);
    glUniform1i(glGetUniformLocation(hudFontShader, "fontAtlas"), 0);
    glUniform4f(glGetUniformLocation(hudFontShader, "textColor"), color.r, color.g, color.b, color.a);
    glBindTexture(GL_TEXTURE_2D, hudFontTexture);
    glBindVertexArray(hudFontVAO);

    for (unsigned char ch : text)
    {
        const int code = (ch >= 32 && ch <= 126) ? ch : static_cast<unsigned char>('?');
        const HudFontGlyph &glyph = hudFontGlyphs[static_cast<size_t>(code - 32)];
        const float advance = glyph.advance * scale;
        const float quadWidth = std::max(1.0f, advance + 4.0f * scale);
        const float leftPixels = cursorPixels - 2.0f * scale;
        const float rightPixels = leftPixels + quadWidth;
        const float glyphTop = baselinePixels - hudFontAscent * scale -
                               std::max(0.0f, (targetHeightPixels - hudFontLineHeight * scale) * 0.5f);
        const float glyphBottom = glyphTop + hudFontLineHeight * scale;

        const float left = -1.0f + 2.0f * leftPixels / static_cast<float>(WIDTH);
        const float right = -1.0f + 2.0f * rightPixels / static_cast<float>(WIDTH);
        const float top = 1.0f - 2.0f * glyphTop / static_cast<float>(HEIGHT);
        const float bottom = 1.0f - 2.0f * glyphBottom / static_cast<float>(HEIGHT);
        const float vertices[] = {
            left, bottom, glyph.u0, glyph.v1,
            right, bottom, glyph.u1, glyph.v1,
            right, top, glyph.u1, glyph.v0,
            left, bottom, glyph.u0, glyph.v1,
            right, top, glyph.u1, glyph.v0,
            left, top, glyph.u0, glyph.v0};
        glBindBuffer(GL_ARRAY_BUFFER, hudFontVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        cursorPixels += advance;
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
    glUseProgram(static_cast<GLuint>(previousProgram));
    glActiveTexture(static_cast<GLenum>(previousActiveTexture));
    if (!blendWasEnabled)
        glDisable(GL_BLEND);
}

void drawHudTextCentered(
    const std::string &text,
    float centerY,
    float pixelSize,
    const glm::vec4 &color)
{
    drawHudTextAt(text, 0.0f, centerY, pixelSize, color);
}

void renderGameOverScreen()
{
    glDisable(GL_DEPTH_TEST);
    glUseProgram(hudShader);
    glUniform1i(
        glGetUniformLocation(hudShader, "screenEffectEnabled"),
        0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Darken the frozen game world behind the death message.
    drawHudRectangle(
        -1.0f, -1.0f, 1.0f, 1.0f,
        glm::vec4(0.006f, 0.003f, 0.006f, 0.88f));

    drawHudTextCentered(
        "YOU DIED", 0.22f, 0.026f,
        glm::vec4(1.0f, 0.035f, 0.025f, 1.0f));

    drawHudTextCentered(
        "PRESS R TO RESTART", -0.04f, 0.0105f,
        glm::vec4(0.94f, 0.91f, 0.86f, 1.0f));

    drawHudTextCentered(
        "PRESS ESC TO EXIT", -0.22f, 0.0105f,
        glm::vec4(0.72f, 0.70f, 0.68f, 1.0f));

    glDisable(GL_BLEND);
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
}

void beginMenuOverlay();
void endMenuOverlay();
// ============================================================
// STAGE 7 - VICTORY SCREEN
// ============================================================

void renderVictoryScreen()
{
    beginMenuOverlay();

    drawHudTextCentered(
        "YOU ESCAPED",
        0.22f,
        0.026f,
        glm::vec4(0.20f, 1.0f, 0.42f, 1.0f));

    drawHudTextCentered(
        "YOU FOUND THE EXIT",
        -0.02f,
        0.011f,
        glm::vec4(0.94f, 0.91f, 0.86f, 1.0f));

    drawHudTextCentered(
        "YOU SURVIVED LEVEL 0",
        -0.18f,
        0.010f,
        glm::vec4(0.75f, 0.88f, 0.78f, 1.0f));

    drawHudTextCentered(
        "PRESS R TO PLAY AGAIN",
        -0.43f,
        0.0105f,
        glm::vec4(0.94f, 0.91f, 0.86f, 1.0f));

    drawHudTextCentered(
        "PRESS ESC FOR MAIN MENU",
        -0.61f,
        0.0095f,
        glm::vec4(0.72f, 0.72f, 0.68f, 1.0f));

    endMenuOverlay();
}

void beginMenuOverlay()
{
    glDisable(GL_DEPTH_TEST);
    glUseProgram(hudShader);
    glUniform1i(
        glGetUniformLocation(hudShader, "screenEffectEnabled"),
        0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    drawHudRectangle(
        -1.0f, -1.0f, 1.0f, 1.0f,
        glm::vec4(0.004f, 0.006f, 0.004f, 0.84f));
}

void endMenuOverlay()
{
    glDisable(GL_BLEND);
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
}

void drawMenuOption(const std::string &label, float y, bool selected)
{
    const float menuX = -0.70f;
    if (selected)
    {
        // Small left-side selection marker instead of a solid menu panel.
        drawHudRectangle(
            -0.91f, y - 0.025f, -0.895f, y + 0.025f,
            glm::vec4(0.92f, 0.72f, 0.28f, 0.88f));
    }

    drawHudTextAt(
        label, menuX, y, 0.0145f,
        selected
            ? glm::vec4(1.0f, 0.83f, 0.35f, 1.0f)
            : glm::vec4(0.90f, 0.88f, 0.80f, 1.0f));
}

void renderMainMenu()
{
    // Keep the rendered 3D corridor fully visible. Other menus retain their
    // existing dark overlay through beginMenuOverlay().
    glDisable(GL_DEPTH_TEST);
    glUseProgram(hudShader);
    glUniform1i(
        glGetUniformLocation(hudShader, "screenEffectEnabled"), 0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const float time = static_cast<float>(glfwGetTime());
    const float flicker =
        0.92f + 0.08f * std::sin(time * 7.3f) * std::sin(time * 2.1f);

    // Subtle title glow; no opaque background, center rectangle, or framing.
    drawHudRectangle(
        -0.94f, 0.70f, -0.40f, 0.79f,
        glm::vec4(0.32f, 0.27f, 0.12f, 0.035f * flicker));

    // Intermittent RGB title glitch.
    const float glitchSignal =
        std::sin(time * 2.3f) * std::sin(time * 11.7f);

    const bool glitchActive = glitchSignal > 0.72f;

    const float glitchOffset =
        (3.0f + 5.0f * std::sin(time * 37.0f)) /
        static_cast<float>(WIDTH);

    const float glitchOffsetY =
        std::sin(time * 29.0f) / static_cast<float>(HEIGHT);

    const float boldNudgeX = 1.1f / static_cast<float>(WIDTH);

    if (glitchActive)
    {
        drawHudTextAt(
            "BACKROOMS",
            -0.55f - glitchOffset,
            0.66f - glitchOffsetY,
            0.0315f,
            glm::vec4(1.0f, 0.08f, 0.28f, 0.80f));

        drawHudTextAt(
            "BACKROOMS",
            -0.55f + glitchOffset,
            0.66f + glitchOffsetY,
            0.0315f,
            glm::vec4(0.05f, 1.0f, 0.55f, 0.80f));
    }

    // Always-visible title core.
    drawHudTextAt(
        "BACKROOMS", -0.55f, 0.66f, 0.0315f,
        glm::vec4(0.98f, 0.97f, 0.94f, 1.0f));

    drawHudTextAt(
        "BACKROOMS", -0.55f + boldNudgeX, 0.66f, 0.0315f,
        glm::vec4(0.98f, 0.97f, 0.94f, 0.85f));

    // Pixel-style filtering for main menu options only.
    glBindTexture(GL_TEXTURE_2D, hudFontTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    drawMenuOption("START GAME", 0.02f, mainMenuSelection == 0);
    drawMenuOption("OPTIONS", -0.15f, mainMenuSelection == 1);
    drawMenuOption("EXIT GAME", -0.32f, mainMenuSelection == 2);

    // Restore smooth font rendering for the rest of the game.
    glBindTexture(GL_TEXTURE_2D, hudFontTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);

    glDisable(GL_BLEND);
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
}

void renderPauseMenu()
{
    beginMenuOverlay();

    drawHudTextCentered(
        "PAUSED", 0.43f, 0.026f,
        glm::vec4(0.94f, 0.87f, 0.63f, 1.0f));

    drawMenuOption("RESUME", 0.18f, pauseMenuSelection == 0);
    drawMenuOption("RESTART", 0.02f, pauseMenuSelection == 1);
    drawMenuOption("OPTIONS", -0.14f, pauseMenuSelection == 2);
    drawMenuOption("MAIN MENU", -0.30f, pauseMenuSelection == 3);
    drawMenuOption("EXIT GAME", -0.46f, pauseMenuSelection == 4);

    drawHudTextCentered(
        "UP DOWN SELECT ENTER CONFIRM", -0.76f, 0.0075f,
        glm::vec4(0.60f, 0.60f, 0.57f, 1.0f));

    endMenuOverlay();
}

void renderOptionsMenu()
{
    beginMenuOverlay();

    const glm::vec4 headingColor(0.94f, 0.87f, 0.63f, 1.0f);
    const glm::vec4 textColor(0.90f, 0.90f, 0.86f, 1.0f);

    if (optionsPage == 0)
    {
        drawHudTextCentered(
            "OPTIONS", 0.48f, 0.024f, headingColor);

        drawMenuOption("CONTROLS", 0.22f, optionsSelection == 0);
        drawMenuOption("RESOLUTION", 0.04f, optionsSelection == 1);
        drawMenuOption("GRAPHICS QUALITY", -0.14f, optionsSelection == 2);
        drawMenuOption("BACK", -0.32f, optionsSelection == 3);

        drawHudTextCentered(
            "UP DOWN SELECT ENTER CONFIRM",
            -0.72f, 0.0085f, textColor);
    }
    else if (optionsPage == 1)
    {
        drawHudTextCentered(
            "CONTROLS", 0.48f, 0.024f, headingColor);

        drawHudTextCentered("WASD MOVE", 0.22f, 0.012f, textColor);
        drawHudTextCentered("MOUSE LOOK", 0.06f, 0.012f, textColor);
        drawHudTextCentered("SHIFT SPRINT", -0.10f, 0.012f, textColor);
        drawHudTextCentered("F FLASHLIGHT", -0.26f, 0.012f, textColor);
        drawHudTextCentered("E INTERACT", -0.42f, 0.012f, textColor);

        drawHudTextCentered(
            "PRESS ENTER OR ESC TO RETURN",
            -0.72f, 0.0085f, textColor);
    }
    else if (optionsPage == 2)
    {
        drawHudTextCentered(
            "RESOLUTION", 0.48f, 0.024f, headingColor);

        drawHudTextCentered(
            "DISPLAY SETTINGS", 0.08f, 0.013f, textColor);

        drawHudTextCentered(
            "RESOLUTION SELECTION COMING NEXT",
            -0.20f, 0.009f, textColor);

        drawHudTextCentered(
            "PRESS ENTER OR ESC TO RETURN",
            -0.72f, 0.0085f, textColor);
    }
    else if (optionsPage == 3)
    {
        drawHudTextCentered(
            "GRAPHICS QUALITY", 0.48f, 0.024f, headingColor);

        drawHudTextCentered(
            "LOW   MEDIUM   HIGH   ULTRA",
            0.08f, 0.011f, textColor);

        drawHudTextCentered(
            "QUALITY SETTINGS COMING NEXT",
            -0.20f, 0.009f, textColor);

        drawHudTextCentered(
            "PRESS ENTER OR ESC TO RETURN",
            -0.72f, 0.0085f, textColor);
    }

    endMenuOverlay();
}

void renderInventory()
{
    beginMenuOverlay();

    drawHudTextCentered(
        "INVENTORY", 0.48f, 0.026f,
        glm::vec4(0.94f, 0.87f, 0.63f, 1.0f));

    drawHudTextCentered(
        "MEDKITS", 0.22f, 0.014f,
        glm::vec4(0.95f, 0.95f, 0.92f, 1.0f));
    drawHudTextCentered(
        std::to_string(medkitCount), 0.08f, 0.013f,
        glm::vec4(1.0f, 0.45f, 0.40f, 1.0f));

    drawHudTextCentered(
        "BATTERIES", -0.10f, 0.014f,
        glm::vec4(0.95f, 0.95f, 0.92f, 1.0f));
    drawHudTextCentered(
        std::to_string(batteryCount), -0.24f, 0.013f,
        glm::vec4(0.35f, 0.85f, 1.0f, 1.0f));

    drawHudTextCentered(
        "FLASHLIGHT CHARGE " +
            std::to_string(static_cast<int>(flashlightBattery)) + "%",
        -0.39f, 0.0085f,
        glm::vec4(0.45f, 0.88f, 1.0f, 1.0f));

    drawHudTextCentered(
        "H USE MEDKIT", -0.52f, 0.0095f,
        glm::vec4(0.90f, 0.90f, 0.86f, 1.0f));
    drawHudTextCentered(
        "B USE BATTERY", -0.65f, 0.0095f,
        glm::vec4(0.90f, 0.90f, 0.86f, 1.0f));
    drawHudTextCentered(
        "TAB OR ESC CLOSE", -0.81f, 0.0080f,
        glm::vec4(0.72f, 0.72f, 0.68f, 1.0f));

    endMenuOverlay();
}

void renderPlayerHud()
{
    glDisable(GL_DEPTH_TEST);
    glUseProgram(hudShader);

    // Draw screen effects first so the health and stamina bars remain crisp.
    int framebufferWidth = WIDTH;
    int framebufferHeight = HEIGHT;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);

    const float damageFlash =
        glm::clamp(damageFlashTimer / DAMAGE_FLASH_DURATION, 0.0f, 1.0f);

    float lowHealthStrength = 0.0f;
    if (playerHealth <= 30.0f)
    {
        lowHealthStrength =
            1.0f - glm::clamp(playerHealth / 30.0f, 0.0f, 1.0f);
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUniform1i(
        glGetUniformLocation(hudShader, "screenEffectEnabled"),
        1);
    glUniform2f(
        glGetUniformLocation(hudShader, "screenSize"),
        static_cast<float>(framebufferWidth),
        static_cast<float>(framebufferHeight));
    glUniform1f(
        glGetUniformLocation(hudShader, "damageFlash"),
        damageFlash);
    glUniform1f(
        glGetUniformLocation(hudShader, "lowHealthStrength"),
        lowHealthStrength);
    glUniform1f(
        glGetUniformLocation(hudShader, "psychologicalTension"),
        psychologicalTension);
    glUniform1f(
        glGetUniformLocation(hudShader, "effectTime"),
        static_cast<float>(glfwGetTime()));

    drawHudRectangle(
        -1.0f, -1.0f, 1.0f, 1.0f,
        glm::vec4(1.0f, 1.0f, 1.0f, 0.0f));

    glDisable(GL_BLEND);
    glUniform1i(
        glGetUniformLocation(hudShader, "screenEffectEnabled"),
        0);

    // HEALTH: lower-left; red at 50 HP or below, or briefly after taking damage.
    const bool healthIsCritical = playerHealth <= 50.0f;
    const bool healthIsFlashing = damageFlashTimer > 0.0f;
    const glm::vec4 healthTextColor =
        (healthIsCritical || healthIsFlashing)
            ? glm::vec4(1.0f, 0.12f, 0.12f, 1.0f)
            : glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);

    const std::string healthText =
        "+" + std::to_string(static_cast<int>(std::ceil(playerHealth)));

    drawHudTextAt(
        healthText,
        -0.83f,
        -0.87f,
        0.014f,
        healthTextColor);

    // STAMINA: thin white line at the lower-middle of the screen.
    const float staminaRatio = glm::clamp(
        playerStamina / MAX_PLAYER_STAMINA, 0.0f, 1.0f);

    const float staminaLineLeft = -0.22f;
    const float staminaLineRight = 0.22f;
    const float staminaLineBottom = -0.925f;
    const float staminaLineTop = -0.915f;

    drawHudRectangle(
        staminaLineLeft,
        staminaLineBottom,
        staminaLineRight,
        staminaLineTop,
        glm::vec4(0.12f, 0.12f, 0.12f, 0.75f));

    drawHudRectangle(
        staminaLineLeft,
        staminaLineBottom,
        staminaLineLeft +
            (staminaLineRight - staminaLineLeft) * staminaRatio,
        staminaLineTop,
        glm::vec4(1.0f, 1.0f, 1.0f, 0.95f));

    // Flashlight PNG icon and remaining battery percentage.
    drawFlashlightIcon();

    const int batteryPercent = static_cast<int>(
        std::ceil(glm::clamp(flashlightBattery, 0.0f, 100.0f)));

    drawHudTextAt(
        std::to_string(batteryPercent) + "%",
        0.875f,
        -0.905f,
        0.0095f,
        glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
    // Current escape objective.
    const std::string objectiveText = keycardCollected
                                          ? "ESCAPE THE BACKROOMS"
                                          : "FIND THE KEYCARD";

    drawHudTextCentered(
        objectiveText,
        0.88f,
        0.0090f,
        glm::vec4(0.95f, 0.85f, 0.48f, 1.0f));

    // Interaction prompts.
    const float keycardDx = keycardPosition.x - cameraPosition.x;
    const float keycardDz = keycardPosition.z - cameraPosition.z;

    const float keycardDistanceSquared =
        keycardDx * keycardDx + keycardDz * keycardDz;

    const float exitDx = exitPosition.x - cameraPosition.x;
    const float exitDz = exitPosition.z - cameraPosition.z;

    const float exitDistanceSquared =
        exitDx * exitDx + exitDz * exitDz;

    if (!keycardCollected &&
        keycardDistanceSquared <=
            KEYCARD_INTERACTION_DISTANCE * KEYCARD_INTERACTION_DISTANCE)
    {
        drawHudTextCentered(
            "PRESS E TO COLLECT KEYCARD",
            -0.82f,
            0.0085f,
            glm::vec4(0.35f, 1.0f, 0.48f, 1.0f));
    }
    else if (exitDistanceSquared <=
             EXIT_INTERACTION_DISTANCE * EXIT_INTERACTION_DISTANCE)
    {
        drawHudTextCentered(
            keycardCollected
                ? "PRESS E TO ESCAPE"
                : "EXIT LOCKED NEED KEYCARD",
            -0.82f,
            0.0085f,
            glm::vec4(1.0f, 0.75f, 0.35f, 1.0f));
    }
    else
    {
        const int nearbyPickup = findNearbyPickup();

        if (nearbyPickup >= 0)
        {
            const std::string prompt =
                survivalPickups[nearbyPickup].type == PickupType::Medkit
                    ? "PRESS E TO COLLECT MEDKIT"
                    : "PRESS E TO COLLECT BATTERY";

            drawHudTextCentered(
                prompt,
                -0.82f,
                0.0085f,
                glm::vec4(1.0f, 0.91f, 0.63f, 1.0f));
        }
    }

    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
}

void updatePlayerWindowTitle()
{
    static int previousHealth = -1;
    static int previousStamina = -1;
    static bool previousCriticalState = false;
    static bool previousGameOver = false;

    const int healthValue = static_cast<int>(std::ceil(playerHealth));
    const int staminaValue = static_cast<int>(std::ceil(playerStamina));
    const bool criticalState = playerHealth <= 30.0f;

    if (healthValue == previousHealth &&
        staminaValue == previousStamina &&
        criticalState == previousCriticalState &&
        gameOver == previousGameOver)
        return;

    previousHealth = healthValue;
    previousStamina = staminaValue;
    previousCriticalState = criticalState;
    previousGameOver = gameOver;

    std::string title = "BACKROOMS - Level 0";

    if (gameOver)
    {
        title += " | YOU DIED";
    }
    else
    {
        title += " | HP: " + std::to_string(healthValue);

        if (criticalState)
            title += " | LOW HEALTH!";

        title += " | Stamina: " + std::to_string(staminaValue);
    }

    glfwSetWindowTitle(window, title.c_str());
}

// ============================================================
// MAIN
// ============================================================

// ============================================================
// 3D MAIN MENU BACKROOMS CORRIDOR
// ============================================================

void renderMenuCorridor(unsigned int shader, float time, const glm::mat4 &view, const glm::mat4 &projection)
{
    glUseProgram(shader);

    glUniform1i(glGetUniformLocation(shader, "environmentTexture"), 0);
    glUniform3f(glGetUniformLocation(shader, "viewPos"), 0.0f, 1.6f, 5.5f);

    // Keep general menu illumination steady.
    const float roomFlicker = 0.46f;

    glUniform1f(
        glGetUniformLocation(shader, "roomLightIntensity"),
        roomFlicker);

    glUniform1f(glGetUniformLocation(shader, "fluorescentTime"), time);
    glUniform3f(glGetUniformLocation(shader, "fogColor"), 0.13f, 0.12f, 0.085f);
    glUniform1f(glGetUniformLocation(shader, "fogStart"), 7.0f);
    glUniform1f(glGetUniformLocation(shader, "fogEnd"), 34.0f);
    glUniform1i(glGetUniformLocation(shader, "fogEnabled"), 1);
    glUniform1i(glGetUniformLocation(shader, "flashlightEnabled"), 0);

    // Isolate menu lighting to the six right-corridor fixtures.
    glUniform1i(glGetUniformLocation(shader, "menuLightingActive"), 1);
    glUniform1i(glGetUniformLocation(shader, "ceilingLightCount"), 6);

    float menuFlicker[6] = {};

    // Upload every light before drawing any corridor surfaces.
    for (int i = 0; i < 6; ++i)
    {
        const float z = 1.0f - static_cast<float>(i) * 6.0f;
        const float phase = static_cast<float>(i) * 1.83f;

        float flicker =
            0.93f +
            0.018f * std::sin(time * 13.0f + phase);

        const float faultCycle = std::fmod(
            time + static_cast<float>(i) * 1.71f,
            8.5f + static_cast<float>(i) * 0.43f);

        if (faultCycle < 0.045f)
            flicker = 0.025f;
        else if (faultCycle < 0.095f)
            flicker = 0.24f;
        else if (faultCycle < 0.135f)
            flicker = 0.78f;
        else if (faultCycle < 0.175f)
            flicker = 0.10f;

        menuFlicker[i] = std::clamp(flicker, 0.02f, 1.0f);

        const std::string positionName =
            "ceilingLightPositions[" + std::to_string(i) + "]";
        const std::string flickerName =
            "menuCeilingLightFlicker[" + std::to_string(i) + "]";

        glUniform3f(
            glGetUniformLocation(shader, positionName.c_str()),
            5.4f, 3.05f, z);

        glUniform1f(
            glGetUniformLocation(shader, flickerName.c_str()),
            menuFlicker[i]);
    }

    // Wide stained-carpet room.
    drawCube(shader, glm::vec3(0.0f, -0.12f, -17.0f),
             glm::vec3(18.0f, 0.24f, 46.0f), glm::vec3(1.0f),
             carpetTexture, glm::vec2(4.0f, 20.0f));

    // Low Backrooms ceiling.
    drawCube(shader, glm::vec3(0.0f, 3.45f, -17.0f),
             glm::vec3(18.0f, 0.24f, 46.0f), glm::vec3(1.0f),
             ceilingTexture, glm::vec2(4.0f, 20.0f));

    // Outer walls.
    drawCube(shader, glm::vec3(-9.0f, 1.65f, -17.0f),
             glm::vec3(0.22f, 3.3f, 46.0f), glm::vec3(1.0f),
             wallpaperTexture, glm::vec2(1.0f, 14.0f));

    drawCube(shader, glm::vec3(9.0f, 1.65f, -17.0f),
             glm::vec3(0.22f, 3.3f, 46.0f), glm::vec3(1.0f),
             wallpaperTexture, glm::vec2(1.0f, 14.0f));

    // Rear wall.
    drawCube(shader, glm::vec3(0.0f, 1.65f, -40.0f),
             glm::vec3(18.0f, 3.3f, 0.25f), glm::vec3(1.0f),
             wallpaperTexture, glm::vec2(5.0f, 1.0f));

    // Large offset partition wall, leaving the right side open.
    drawCube(shader, glm::vec3(-3.5f, 1.65f, -10.0f),
             glm::vec3(11.0f, 3.3f, 0.24f), glm::vec3(1.0f),
             wallpaperTexture, glm::vec2(3.0f, 1.0f));

    // Draw the six fluorescent fixtures using their uploaded brightness.
    for (int i = 0; i < 6; ++i)
    {
        const float z = 1.0f - static_cast<float>(i) * 6.0f;

        drawCube(shader, glm::vec3(5.4f, 3.28f, z),
                 glm::vec3(1.8f, 0.055f, 0.55f),
                 glm::vec3(menuFlicker[i]),
                 lightTexture, glm::vec2(1.0f), true);
    }

    // Exact original PNG, mounted on the front face of the menu partition.
    drawPngWallDecal(
        view,
        projection,
        glm::vec3(-4.0f, 1.65f, -9.88f),
        glm::vec3(0.0f, 0.0f, 1.0f),
        glm::vec3(1.0f, 0.0f, 0.0f),
        4.4f,
        10.5f);
}

int main()
{
    try
    {
        if (!glfwInit())
        {
            throw std::runtime_error(
                "Failed to initialize GLFW.");
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

        glfwWindowHint(
            GLFW_OPENGL_PROFILE,
            GLFW_OPENGL_CORE_PROFILE);

        GLFWmonitor *primaryMonitor = glfwGetPrimaryMonitor();
        if (!primaryMonitor)
        {
            glfwTerminate();
            throw std::runtime_error(
                "Failed to find primary monitor.");
        }

        const GLFWvidmode *videoMode =
            glfwGetVideoMode(primaryMonitor);

        if (!videoMode)
        {
            glfwTerminate();
            throw std::runtime_error(
                "Failed to get monitor video mode.");
        }

        glfwWindowHint(GLFW_REFRESH_RATE, videoMode->refreshRate);

        window = glfwCreateWindow(
            videoMode->width,
            videoMode->height,
            "BACKROOMS - Level 0",
            primaryMonitor,
            nullptr);

        if (!window)
        {
            glfwTerminate();

            throw std::runtime_error(
                "Failed to create game window.");
        }

        glfwMakeContextCurrent(window);

        glfwSetFramebufferSizeCallback(
            window,
            framebufferSizeCallback);

        glfwSetCursorPosCallback(
            window,
            mouseCallback);

        glfwSetInputMode(
            window,
            GLFW_CURSOR,
            GLFW_CURSOR_NORMAL);

        if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress))
        {
            glfwDestroyWindow(window);
            glfwTerminate();

            throw std::runtime_error(
                "Failed to initialize GLAD.");
        }

        glViewport(0, 0, WIDTH, HEIGHT);

        glEnable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);

        unsigned int shader = createShaderProgram();
        unsigned int entityShader = createEntityShaderProgram();
        AudioManager audio;

        audio.initialize(
            std::string(BACKROOMS_ASSET_DIR) + "/audio");

        setupGeometry();

        // Existing HUD resources.
        hudShader = createHudShader();
        setupHudGeometry();
        setupFlashlightIconRenderer();
        setupHudFontRenderer();
        setupGraffitiRenderer();
        setupPngWallDecalRenderer();
        setupMenuGraffitiFont();
        setupMenuWarningTexture();
        // Stage 3.6 post-processing resources.
        postProcessShader = createPostProcessShader();
        setupPostProcessGeometry();

        // Create the scene framebuffer using the actual window size.
        int initialFramebufferWidth = WIDTH;
        int initialFramebufferHeight = HEIGHT;

        glfwGetFramebufferSize(
            window,
            &initialFramebufferWidth,
            &initialFramebufferHeight);

        createSceneFramebuffer(
            initialFramebufferWidth,
            initialFramebufferHeight);

        // Load environment textures once.
        loadEnvironmentTextures();

        // STAGE 8.1 - OFFICE FURNITURE MODELS
        FurnitureModel officeDesk;
        FurnitureModel officeCabinet;
        FurnitureModel officeChair;
        FurnitureModel officePaperStack;

        std::cout << "[FURNITURE] Loading office furniture..." << std::endl;

        const std::string furnitureDirectory =
            std::string(BACKROOMS_ASSET_DIR) + "/models/office/";

        // SLENDER MAN - RIGGED ANIMATED ENTITY
        const std::string entityModelPath =
            std::string(BACKROOMS_ASSET_DIR) +
            "/models/SlenderMan_BACKROOMS_RIGGED.glb";

        const bool entityModelLoaded =
            entityAnimatedModel.load(entityModelPath);

        std::cout
            << "[SLENDER MAN] Model: "
            << (entityModelLoaded ? "LOADED" : "FAILED")
            << std::endl;

        if (entityModelLoaded)
        {
            const glm::vec3 boundsMin =
                entityAnimatedModel.getBoundsMin();

            const glm::vec3 boundsMax =
                entityAnimatedModel.getBoundsMax();

            const float rawHeight =
                boundsMax.y - boundsMin.y;

            if (rawHeight > 0.001f)
            {
                constexpr float TARGET_HEIGHT = 2.4384f;

                entityModelScale =
                    TARGET_HEIGHT / rawHeight;

                entityAnimatedModel.playAnimation(
                    EntityAnimation::Idle,
                    true);

                std::cout
                    << "[SLENDER MAN] Raw dimensions: "
                    << boundsMax.x - boundsMin.x << " x "
                    << rawHeight << " x "
                    << boundsMax.z - boundsMin.z
                    << std::endl;

                std::cout
                    << "[SLENDER MAN] Target height: 8 feet"
                    << " | Scale: " << entityModelScale
                    << std::endl;

                std::cout
                    << "[SLENDER MAN] Five animations initialized."
                    << std::endl;
            }
            else
            {
                std::cerr
                    << "[SLENDER MAN] Invalid model height."
                    << std::endl;

                entityAnimatedModel.unload();
            }
        }
        const bool deskLoaded = officeDesk.load(
            furnitureDirectory + "office-executive-desk-kit.glb",
            {"LR_*"});

        const bool cabinetLoaded = officeCabinet.load(
            furnitureDirectory + "office-filing-cabinet-kit.glb",
            {"V4_*"});

        const bool chairLoaded = officeChair.load(
            furnitureDirectory + "office-oa-chair-kit.glb",
            {"HB_*"});

        const bool paperStackLoaded = officePaperStack.load(
            furnitureDirectory + "paper_stack.glb");

        std::cout
            << "[FURNITURE] Desk: " << (deskLoaded ? "OK" : "FAILED")
            << " | Cabinet: " << (cabinetLoaded ? "OK" : "FAILED")
            << " | Chair: " << (chairLoaded ? "OK" : "FAILED")
            << " | Paper Stack: " << (paperStackLoaded ? "OK" : "FAILED")
            << std::endl;

        // STAGE 8.2 - CHECK FURNITURE MODEL ORIGINS

        std::cout << "[FURNITURE] Desk bounds: "
                  << officeDesk.getBoundsMin().x << ", "
                  << officeDesk.getBoundsMin().y << ", "
                  << officeDesk.getBoundsMin().z << " | "
                  << officeDesk.getBoundsMax().x << ", "
                  << officeDesk.getBoundsMax().y << ", "
                  << officeDesk.getBoundsMax().z << std::endl;

        std::cout << "[FURNITURE] Cabinet bounds: "
                  << officeCabinet.getBoundsMin().x << ", "
                  << officeCabinet.getBoundsMin().y << ", "
                  << officeCabinet.getBoundsMin().z << " | "
                  << officeCabinet.getBoundsMax().x << ", "
                  << officeCabinet.getBoundsMax().y << ", "
                  << officeCabinet.getBoundsMax().z << std::endl;

        std::cout << "[FURNITURE] Chair bounds: "
                  << officeChair.getBoundsMin().x << ", "
                  << officeChair.getBoundsMin().y << ", "
                  << officeChair.getBoundsMin().z << " | "
                  << officeChair.getBoundsMax().x << ", "
                  << officeChair.getBoundsMax().y << ", "
                  << officeChair.getBoundsMax().z << std::endl;

        // Generate procedural maze.
        maze.generate();

        // Place the collectible survival supplies throughout the maze.
        spawnSurvivalPickups();

        // Place the keycard and emergency exit.
        spawnEscapeObjectives();

        // Initialize local fluorescent light sources.
        setupCeilingLights(shader);
        setupCeilingLights(entityShader);

        auto spawn = maze.cellToWorld(1, 1);

        cameraPosition = glm::vec3(
            spawn.first,
            1.6f,
            spawn.second);

        configureGraffitiWall(maze, cameraPosition);
        if (backroomsEntity.initialize(maze, cameraPosition))
        {
            std::cout << "[ENTITY] A presence is somewhere in Level 0.\n";
        }
        else
        {
            std::cout << "[ENTITY WARNING] Could not find a spawn location.\n";
        }

        // STAGE 8.5 - FIND A SAFE OFFICE WORKSTATION LOCATION
        officeFurniture.clear();

        placeOfficeWorkstation(
            officeDesk,
            officeCabinet,
            officeChair,
            officeFurniture);
        // Slenderman uses the same rotated furniture bounds as the player.
        backroomsEntity.setFurnitureCollisionCheck(
            [](float x, float z)
            {
                return canPlayerOccupyFurnitureSpace(x, z, 0.45f);
            });

        std::cout
            << "Procedural maze generated: "
            << maze.getWidth() << " x "
            << maze.getHeight()
            << std::endl;

        std::cout << "\n";
        std::cout << "====================================\n";
        std::cout << "       BACKROOMS - LEVEL 0\n";
        std::cout << "====================================\n";
        std::cout << "WASD       - Move\n";
        std::cout << "MOUSE      - Look around\n";
        std::cout << "LEFT SHIFT - Sprint\n";
        std::cout << "F          - Toggle flashlight\n";
        std::cout << "ESC        - Pause / Back\n";
        std::cout << "UP/DOWN    - Navigate menus\n";
        std::cout << "ENTER      - Select menu option\n";
        std::cout << "R          - Restart after death\n";
        std::cout << "====================================\n";
        std::cout << "OpenGL: " << glGetString(GL_VERSION) << "\n";
        std::cout << "Flashlight: ON\n";
        std::cout << "Fluorescent lighting: ON\n";
        std::cout << "====================================\n\n";

        updatePlayerWindowTitle();

        std::cout << "HEALTH   - 100 (shown in HUD)\n";
        std::cout << "STAMINA  - Sprint drains it; walking restores it\n";

        float lastFrame = 0.0f;
        float gameplayElapsedTime = 0.0f;

        while (!glfwWindowShouldClose(window))
        {
            float currentFrame =
                static_cast<float>(glfwGetTime());

            float deltaTime =
                currentFrame - lastFrame;

            lastFrame = currentFrame;

            deltaTime = glm::clamp(
                deltaTime,
                0.0f,
                0.05f);

            // ========================================================
            // STAGE 3.6 - HANDLE FRAMEBUFFER RESIZING
            // ========================================================

            if (sceneFramebufferResizePending)
            {
                if (pendingFramebufferWidth > 0 &&
                    pendingFramebufferHeight > 0)
                {
                    createSceneFramebuffer(
                        pendingFramebufferWidth,
                        pendingFramebufferHeight);

                    sceneFramebufferResizePending = false;
                }
            }

            processInput(deltaTime);

            const bool gameplayActive =
                !gameOver && !victory && !mainMenuActive &&
                !pauseMenuActive && !optionsMenuActive && !inventoryOpen;

            if (gameplayActive)
                gameplayElapsedTime += deltaTime;

            const float blackoutCycle =
                std::fmod(gameplayElapsedTime, 240.0f);

            const bool fluorescentBlackout =
                blackoutCycle >= 120.0f;

            // ========================================================
            // STAGE 4.5 - CALCULATE ENVIRONMENTAL WALL DENSITY
            // ========================================================

            float wallDensity = 0.0f;

            if (gameplayActive)
            {
                const int playerRow = maze.worldToRow(cameraPosition.z);
                const int playerCol = maze.worldToCol(cameraPosition.x);

                int blockedNeighbors = 0;
                int checkedNeighbors = 0;

                // Inspect the eight cells surrounding the player.
                for (int rowOffset = -1; rowOffset <= 1; ++rowOffset)
                {
                    for (int colOffset = -1; colOffset <= 1; ++colOffset)
                    {
                        if (rowOffset == 0 && colOffset == 0)
                            continue;

                        ++checkedNeighbors;

                        if (!maze.isWalkable(
                                playerRow + rowOffset,
                                playerCol + colOffset))
                        {
                            ++blockedNeighbors;
                        }
                    }
                }

                wallDensity = static_cast<float>(blockedNeighbors) /
                              static_cast<float>(checkedNeighbors);
            }

            // ========================================================
            // STAGE 4.4 - UPDATE PLAYER BREATHING
            // ========================================================

            audio.updatePlayerBreathing(
                deltaTime,
                gameplayActive && playerIsMoving,
                gameplayActive && playerIsSprinting,
                playerStamina / MAX_PLAYER_STAMINA);

            if (gameplayActive)
            {

                // ========================================================
                // STAGE 4.1 - SYNC 3D AUDIO WITH PLAYER CAMERA
                // ========================================================

                audio.setListenerPosition(
                    cameraPosition.x,
                    cameraPosition.y,
                    cameraPosition.z);

                audio.setListenerDirection(
                    cameraFront.x,
                    cameraFront.y,
                    cameraFront.z);

                // Stage 4.5 - Update environmental ambience.
                audio.updateEnvironmentalAmbience(
                    deltaTime,
                    wallDensity);

                // Stage 4.3 - Update player footsteps.
                audio.updatePlayerFootsteps(
                    deltaTime,
                    playerIsMoving,
                    playerIsSprinting);

                // Stage 4.7 - Update horror audio with maze wall awareness.
                audio.update(
                    deltaTime,
                    maze);

                updateHorrorEvents(deltaTime);
                updateFlashlightBattery(deltaTime);

                damageFlashTimer = std::max(
                    0.0f, damageFlashTimer - deltaTime);

                if (backroomsEntity.update(
                        maze,
                        cameraPosition,
                        deltaTime,
                        playerIsMoving,
                        playerIsSprinting))
                {
                    if (entityAnimatedModel.isLoaded())
                    {
                        entityAnimatedModel.playAnimation(
                            EntityAnimation::Attack,
                            false);
                    }

                    playerHealth = std::max(0.0f, playerHealth - 20.0f);
                    damageFlashTimer = DAMAGE_FLASH_DURATION;

                    std::cout << "[ENTITY] You were attacked! Health: "
                              << playerHealth << "/100\n";

                    if (playerHealth <= 0.0f)
                    {
                        gameOver = true;
                        playerIsSprinting = false;
                        std::cout << "\nYOU DIED. The Backrooms entity caught you.\n";
                        std::cout << "Press R to restart or ESC to exit.\n";
                    }
                }
                // ========================================================
                // STAGE 6.3 - DETECT ENEMY CHASE TRANSITION
                // ========================================================

                const bool enemyIsChasing =
                    backroomsEntity.isChasing();

                // Play the transition sound only when entering Chase.
                if (enemyIsChasing && !wasEnemyChasing && !gameOver)
                {
                    audio.playChaseTransition();
                }

                wasEnemyChasing = enemyIsChasing;
                // ========================================================
                // STAGE 6.1 - UPDATE PSYCHOLOGICAL TENSION
                // ========================================================

                float targetTension = 0.0f;

                float enemyDistance = 999.0f;
                const bool enemyActive = backroomsEntity.isActive();

                if (enemyActive)
                {
                    enemyDistance = glm::distance(
                        cameraPosition,
                        backroomsEntity.getPosition());

                    // Tension begins increasing within 18 world units.
                    // Maximum proximity tension occurs at 4 units.
                    const float proximity = glm::clamp(
                        (18.0f - enemyDistance) / 14.0f,
                        0.0f,
                        1.0f);

                    // Smooth the transition instead of using a linear ramp.
                    targetTension =
                        proximity * proximity *
                        (3.0f - 2.0f * proximity);
                }

                // Gradually increase or decrease psychological tension.
                psychologicalTension = glm::mix(
                    psychologicalTension,
                    targetTension,
                    glm::clamp(deltaTime * 2.5f, 0.0f, 1.0f));

                // ========================================================
                // STAGE 6.2 - UPDATE ENEMY PROXIMITY AUDIO
                // ========================================================

                audio.updateEnemyProximity(
                    deltaTime,
                    enemyDistance,
                    enemyActive);

                // ========================================================
                // STAGE 6.4 - UPDATE ENEMY CHASE HEARTBEAT
                // ========================================================

                audio.updateChaseHeartbeat(
                    deltaTime,
                    enemyDistance,
                    enemyIsChasing && !gameOver);
            }

            updatePlayerWindowTitle();

            // ========================================================
            // STAGE 3.6 - RENDER SCENE INTO OFFSCREEN FRAMEBUFFER
            // ========================================================

            glBindFramebuffer(
                GL_FRAMEBUFFER,
                sceneFramebuffer);

            glViewport(
                0,
                0,
                sceneFramebufferWidth,
                sceneFramebufferHeight);

            glClearColor(
                0.12f,
                0.11f,
                0.07f,
                1.0f);

            glClear(
                GL_COLOR_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT);

            glEnable(GL_DEPTH_TEST);

            glUseProgram(shader);

            // Texture unit 0.
            glUniform1i(
                glGetUniformLocation(
                    shader,
                    "environmentTexture"),
                0);

            // Update fluorescent flickering.
            float fluorescentIntensity =
                calculateFluorescentIntensity(currentFrame);

            // Horror events can briefly disrupt the room's fluorescent lighting.
            fluorescentIntensity *=
                getHorrorLightingMultiplier(currentFrame);

            // Complete fluorescent blackout after two minutes.
            if (fluorescentBlackout)
                fluorescentIntensity = 0.0f;

            glUniform1f(
                glGetUniformLocation(
                    shader,
                    "roomLightIntensity"),
                fluorescentIntensity);

            // Animate individual fluorescent light fluctuations.
            glUniform1f(
                glGetUniformLocation(
                    shader,
                    "fluorescentTime"),
                currentFrame);

            const bool menuSceneActive =
                mainMenuActive ||
                (optionsMenuActive && !controlsFromPause);
            audio.setMainMenuMusicEnabled(menuSceneActive);

            const glm::vec3 renderCameraPosition =
                menuSceneActive
                    ? glm::vec3(0.0f, 1.6f,
                                5.5f + 0.08f * std::sin(currentFrame * 0.22f))
                    : cameraPosition;

            const glm::vec3 renderCameraTarget =
                menuSceneActive
                    ? glm::vec3(0.0f, 1.6f, -15.0f)
                    : cameraPosition + cameraFront;

            glm::mat4 view = glm::lookAt(
                renderCameraPosition,
                renderCameraTarget,
                cameraUp);

            // Projection uses the actual framebuffer dimensions.
            glm::mat4 projection = glm::perspective(
                glm::radians(75.0f),
                static_cast<float>(sceneFramebufferWidth) /
                    static_cast<float>(sceneFramebufferHeight),
                0.1f,
                100.0f);

            // Build the camera viewing frustum once per frame.
            glm::mat4 viewProjection = projection * view;

            glm::vec4 frustumPlanes[6];

            extractFrustumPlanes(
                viewProjection,
                frustumPlanes);

            glUniformMatrix4fv(
                glGetUniformLocation(shader, "view"),
                1,
                GL_FALSE,
                glm::value_ptr(view));

            glUniformMatrix4fv(
                glGetUniformLocation(shader, "projection"),
                1,
                GL_FALSE,
                glm::value_ptr(projection));

            // Room lighting position.
            glUniform3f(
                glGetUniformLocation(shader, "lightPos"),
                0.0f,
                3.8f,
                -5.0f);

            // Flashlight follows camera.
            glUniform3fv(
                glGetUniformLocation(shader, "viewPos"),
                1,
                glm::value_ptr(renderCameraPosition));

            // ========================================================
            // ATMOSPHERIC DISTANCE FOG
            // ========================================================

            glUniform3f(
                glGetUniformLocation(shader, "fogColor"),
                0.16f,
                0.145f,
                0.105f);

            glUniform1f(
                glGetUniformLocation(shader, "fogStart"),
                7.0f);

            glUniform1f(
                glGetUniformLocation(shader, "fogEnd"),
                28.0f);

            glUniform1i(
                glGetUniformLocation(shader, "fogEnabled"),
                1);

            glUniform3fv(
                glGetUniformLocation(
                    shader,
                    "flashlightDirection"),
                1,
                glm::value_ptr(cameraFront));

            glUniform1i(
                glGetUniformLocation(
                    shader,
                    "flashlightEnabled"),
                flashlightEnabled ? 1 : 0);

            if (menuSceneActive)
            {
                renderMenuCorridor(shader, currentFrame, view, projection);
            }
            else
            {
                glUseProgram(entityShader);

                glUniformMatrix4fv(
                    glGetUniformLocation(entityShader, "view"),
                    1, GL_FALSE, glm::value_ptr(view));

                glUniformMatrix4fv(
                    glGetUniformLocation(entityShader, "projection"),
                    1, GL_FALSE, glm::value_ptr(projection));

                glUniform3f(
                    glGetUniformLocation(entityShader, "lightPos"),
                    0.0f, 3.8f, -5.0f);

                glUniform3fv(
                    glGetUniformLocation(entityShader, "viewPos"),
                    1, glm::value_ptr(cameraPosition));

                glUniform1f(
                    glGetUniformLocation(entityShader, "roomLightIntensity"),
                    fluorescentIntensity);

                glUniform1f(
                    glGetUniformLocation(entityShader, "fluorescentTime"),
                    currentFrame);

                glUniform3f(
                    glGetUniformLocation(entityShader, "fogColor"),
                    0.16f, 0.145f, 0.105f);

                glUniform1f(
                    glGetUniformLocation(entityShader, "fogStart"), 7.0f);

                glUniform1f(
                    glGetUniformLocation(entityShader, "fogEnd"), 28.0f);

                glUniform1i(
                    glGetUniformLocation(entityShader, "fogEnabled"), 1);

                glUniform3fv(
                    glGetUniformLocation(entityShader, "flashlightDirection"),
                    1, glm::value_ptr(cameraFront));

                glUniform1i(
                    glGetUniformLocation(entityShader, "flashlightEnabled"),
                    flashlightEnabled ? 1 : 0);

                glUniform1i(
                    glGetUniformLocation(entityShader, "ceilingLightCount"),
                    static_cast<int>(ceilingLightPositions.size()));

                for (int i = 0;
                     i < static_cast<int>(ceilingLightPositions.size()); ++i)
                {
                    const std::string lightName =
                        "ceilingLightPositions[" + std::to_string(i) + "]";

                    glUniform3fv(
                        glGetUniformLocation(entityShader, lightName.c_str()),
                        1, glm::value_ptr(ceilingLightPositions[i]));
                }

                glUseProgram(shader);

                // Restore normal gameplay ceiling lighting.
                glUniform1i(
                    glGetUniformLocation(shader, "menuLightingActive"),
                    0);

                glUniform1i(
                    glGetUniformLocation(shader, "ceilingLightCount"),
                    static_cast<int>(ceilingLightPositions.size()));

                for (int i = 0;
                     i < static_cast<int>(ceilingLightPositions.size());
                     ++i)
                {
                    const std::string lightName =
                        "ceilingLightPositions[" + std::to_string(i) + "]";

                    glUniform3fv(
                        glGetUniformLocation(shader, lightName.c_str()),
                        1,
                        glm::value_ptr(ceilingLightPositions[i]));
                }

                renderRoom(shader, frustumPlanes, currentFrame, fluorescentBlackout);
                drawWallGraffiti(view, projection);


                // STAGE 8.5 - RENDER OFFICE FURNITURE
                for (const FurniturePlacement &furniture : officeFurniture)
                {
                    if (furniture.model != nullptr)
                    {
                        furniture.model->draw(
                            shader,
                            furniture.position,
                            furniture.scale,
                            furniture.rotationY);
                    }
                }

                // STAGE 8.11 - REALISTIC IMPORTED PAPER STACKS
                for (const FurniturePlacement &furniture : officeFurniture)
                {
                    if (furniture.model != &officeDesk)
                        continue;

                    const float radians =
                        glm::radians(furniture.rotationY);

                    const float cosine = std::cos(radians);
                    const float sine = std::sin(radians);

                    const glm::vec3 paperMin =
                        officePaperStack.getBoundsMin();

                    const glm::vec3 paperMax =
                        officePaperStack.getBoundsMax();

                    const glm::vec3 paperDimensions =
                        paperMax - paperMin;

                    const float paperScaleFactor =
                        0.45f / std::max(
                                    paperDimensions.x,
                                    paperDimensions.z);

                    const glm::vec3 paperScale(
                        paperScaleFactor,
                        paperScaleFactor,
                        paperScaleFactor);

                    // Use the actual desk model's top height.
                    const float deskTopY =
                        officeDesk.getBoundsMax().y;

                    const float paperBaseY =
                        deskTopY - paperMin.y * paperScaleFactor + 0.025f;

                    // Place two stacks near the center of the desktop.
                    for (int stack = 0; stack < 2; ++stack)
                    {
                        const float localX =
                            (stack == 0) ? -0.10f : 0.10f;

                        const float localZ = 0.45f;

                        const float paperX =
                            furniture.position.x +
                            localX * cosine +
                            localZ * sine;

                        const float paperZ =
                            furniture.position.z -
                            localX * sine +
                            localZ * cosine;

                        officePaperStack.draw(
                            shader,
                            glm::vec3(paperX, paperBaseY, paperZ),
                            paperScale,
                            furniture.rotationY);
                    }
                }

                renderSurvivalPickups(shader);
                renderEscapeObjectives(shader);
                renderBackroomsEntity(entityShader);
                renderHorrorSilhouette(shader);
            }

            // ========================================================
            // STAGE 3.6 - APPLY FULL-SCREEN POST-PROCESSING
            // ========================================================

            // Return to the actual window framebuffer.
            glBindFramebuffer(
                GL_FRAMEBUFFER,
                0);

            // Restore the window viewport.
            int windowFramebufferWidth = 0;
            int windowFramebufferHeight = 0;

            glfwGetFramebufferSize(
                window,
                &windowFramebufferWidth,
                &windowFramebufferHeight);

            glViewport(
                0,
                0,
                windowFramebufferWidth,
                windowFramebufferHeight);

            glClear(
                GL_COLOR_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT);

            // Draw the processed 3D scene.
            glDisable(GL_DEPTH_TEST);

            glUseProgram(postProcessShader);

            glActiveTexture(GL_TEXTURE0);

            glBindTexture(
                GL_TEXTURE_2D,
                sceneColorTexture);

            glUniform1i(
                glGetUniformLocation(
                    postProcessShader,
                    "sceneTexture"),
                0);

            glUniform1f(
                glGetUniformLocation(
                    postProcessShader,
                    "effectTime"),
                currentFrame);

            glBindVertexArray(postProcessVAO);

            glDrawArrays(
                GL_TRIANGLES,
                0,
                6);

            glBindVertexArray(0);

            glBindTexture(GL_TEXTURE_2D, 0);

            // Restore depth testing for subsequent rendering.
            glEnable(GL_DEPTH_TEST);

            // ========================================================
            // EXISTING HUD AND MENUS - PRESERVED
            // ========================================================

            if (gameOver)
                renderGameOverScreen();
            else if (victory)
                renderVictoryScreen();
            else if (optionsMenuActive)
                renderOptionsMenu();
            else if (mainMenuActive)
                renderMainMenu();
            else if (pauseMenuActive)
                renderPauseMenu();
            else if (inventoryOpen)
                renderInventory();
            else
                renderPlayerHud();

            glfwSwapBuffers(window);
            glfwPollEvents();
        }

        // Cleanup textures.
        glDeleteTextures(1, &wallpaperTexture);
        glDeleteTextures(1, &carpetTexture);
        glDeleteTextures(1, &ceilingTexture);
        glDeleteTextures(1, &lightTexture);

        // Cleanup geometry and shader.
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);

        glDeleteProgram(entityShader);
        glDeleteProgram(shader);
        cleanupFlashlightIconRenderer();
        cleanupGraffitiRenderer();
        cleanupHudFontRenderer();
        glDeleteProgram(hudShader);

        // STAGE 3.6 - CLEANUP POST-PROCESSING RESOURCES
        if (sceneFramebuffer != 0)
            glDeleteFramebuffers(1, &sceneFramebuffer);

        if (sceneColorTexture != 0)
            glDeleteTextures(1, &sceneColorTexture);

        if (sceneDepthBuffer != 0)
            glDeleteRenderbuffers(1, &sceneDepthBuffer);

        if (postProcessVAO != 0)
            glDeleteVertexArrays(1, &postProcessVAO);

        if (postProcessVBO != 0)
            glDeleteBuffers(1, &postProcessVBO);

        if (postProcessShader != 0)
            glDeleteProgram(postProcessShader);

        glDeleteVertexArrays(1, &hudVAO);
        glDeleteBuffers(1, &hudVBO);

        // STAGE 8.1 - RELEASE OFFICE FURNITURE GPU RESOURCES
        officeDesk.unload();
        officeCabinet.unload();
        officeChair.unload();

        entityAnimatedModel.unload();

        audio.shutdown();
        glfwDestroyWindow(window);
        glfwTerminate();

        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr
            << "\nBACKROOMS ERROR:\n"
            << error.what()
            << std::endl;

        if (window)
        {
            glfwMakeContextCurrent(window);
            cleanupFlashlightIconRenderer();
            cleanupGraffitiRenderer();
            cleanupHudFontRenderer();
            glfwDestroyWindow(window);
        }

        glfwTerminate();

        return -1;
    }
}
