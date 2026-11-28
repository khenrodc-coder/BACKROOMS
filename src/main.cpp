
#include <iostream>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>
#include <cmath>
#include <cstdint>

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Maze.h"
#include "AudioManager.h"
#include "BackroomsEntity.h"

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
float playerHealth = 100.0f;

unsigned int wallpaperTexture = 0;
unsigned int carpetTexture = 0;
unsigned int ceilingTexture = 0;
unsigned int lightTexture = 0;

// Positions of all fluorescent ceiling lights.
std::vector<glm::vec3> ceilingLightPositions;

const int MAX_CEILING_LIGHTS = 32;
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
    bool emissive = false)
{
    glm::mat4 model(1.0f);

    model = glm::translate(model, position);
    model = glm::scale(model, scale);

    glUniformMatrix4fv(
        glGetUniformLocation(shader, "model"),
        1,
        GL_FALSE,
        glm::value_ptr(model));

    glUniform3fv(
        glGetUniformLocation(shader, "objectColor"),
        1,
        glm::value_ptr(color));

    glUniform2fv(
        glGetUniformLocation(shader, "textureRepeat"),
        1,
        glm::value_ptr(textureRepeat));

    // Tell the shader whether this surface emits light.
    glUniform1i(
        glGetUniformLocation(shader, "isEmissive"),
        emissive ? 1 : 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

// ============================================================
// BACKROOMS ENVIRONMENT
// ============================================================

void renderRoom(unsigned int shader)
{
    for (int row = 0; row < maze.getHeight(); row++)
    {
        for (int col = 0; col < maze.getWidth(); col++)
        {
            auto position = maze.cellToWorld(row, col);

            const float x = position.first;
            const float z = position.second;

            if (maze.isWalkable(row, col))
            {
                // Textured carpet floor.
                drawCube(
                    shader,
                    {x, -0.12f, z},
                    {Maze::CELL_SIZE,
                     0.2f,
                     Maze::CELL_SIZE},
                    {1.0f, 1.0f, 1.0f},
                    carpetTexture,
                    {Maze::CELL_SIZE,
                     Maze::CELL_SIZE});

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
                     Maze::CELL_SIZE});

                // Fluorescent ceiling panels.
                if (row % 6 == 1 && col % 6 == 1)
                {
                    drawCube(
                        shader,
                        {x, 3.91f, z},
                        {1.3f, 0.04f, 1.3f},
                        {1.0f, 1.0f, 1.0f},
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
                    {1.0f, 1.0f, 1.0f},
                    wallpaperTexture,
                    {Maze::CELL_SIZE,
                     Maze::WALL_HEIGHT});
            }
        }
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
}

// ============================================================
// PLAYER MOVEMENT
// ============================================================

void processInput(float deltaTime)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, true);
    }

    // Flashlight toggle with F.
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS)
    {
        if (!flashlightKeyPressed)
        {
            flashlightEnabled = !flashlightEnabled;
            flashlightKeyPressed = true;

            std::cout << "Flashlight: "
                      << (flashlightEnabled ? "ON" : "OFF")
                      << std::endl;
        }
    }
    else
    {
        flashlightKeyPressed = false;
    }

    float currentSpeed = movementSpeed;

    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
    {
        currentSpeed = sprintSpeed;
    }

    float velocity = currentSpeed * deltaTime;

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

    if (glm::length(movement) > 0.001f)
    {
        movement = glm::normalize(movement);

        glm::vec3 nextPosition =
            cameraPosition + movement * velocity;

        // Prevent walking through maze walls.
        if (maze.canOccupy(nextPosition.x, cameraPosition.z))
        {
            cameraPosition.x = nextPosition.x;
        }

        if (maze.canOccupy(cameraPosition.x, nextPosition.z))
        {
            cameraPosition.z = nextPosition.z;
        }
    }

    cameraPosition.y = 1.6f;
}

// ============================================================
// BACKROOMS ENTITY RENDERING
// ============================================================

void renderBackroomsEntity(unsigned int shader)
{
    if (!backroomsEntity.isActive())
        return;

    const glm::vec3 p = backroomsEntity.getPosition();
    const glm::vec3 forward = backroomsEntity.getForward();
    const glm::vec3 right = glm::normalize(
        glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));

    const glm::vec3 bodyColor(0.035f, 0.025f, 0.025f);
    const glm::vec2 uv(1.0f, 1.0f);

    // Torso and head.
    drawCube(shader, p + glm::vec3(0.0f, 1.25f, 0.0f),
             {0.62f, 1.15f, 0.38f}, bodyColor,
             wallpaperTexture, uv);

    drawCube(shader, p + glm::vec3(0.0f, 2.05f, 0.0f),
             {0.43f, 0.48f, 0.42f}, bodyColor,
             wallpaperTexture, uv);

    // Arms.
    drawCube(shader, p + glm::vec3(-0.43f, 1.30f, 0.0f),
             {0.20f, 0.95f, 0.22f}, bodyColor,
             wallpaperTexture, uv);

    drawCube(shader, p + glm::vec3(0.43f, 1.30f, 0.0f),
             {0.20f, 0.95f, 0.22f}, bodyColor,
             wallpaperTexture, uv);

    // Legs.
    drawCube(shader, p + glm::vec3(-0.17f, 0.45f, 0.0f),
             {0.23f, 0.88f, 0.25f}, bodyColor,
             wallpaperTexture, uv);

    drawCube(shader, p + glm::vec3(0.17f, 0.45f, 0.0f),
             {0.23f, 0.88f, 0.25f}, bodyColor,
             wallpaperTexture, uv);

    // Glowing red eyes facing the entity's current direction.
    const glm::vec3 eyeCenter =
        p + glm::vec3(0.0f, 2.08f, 0.0f) + forward * 0.225f;

    const glm::vec3 eyeColor(1.0f, 0.015f, 0.01f);

    drawCube(shader, eyeCenter - right * 0.105f,
             {0.075f, 0.065f, 0.045f}, eyeColor,
             lightTexture, uv, true);

    drawCube(shader, eyeCenter + right * 0.105f,
             {0.075f, 0.065f, 0.045f}, eyeColor,
             lightTexture, uv, true);
}

// ============================================================
// MAIN
// ============================================================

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

        window = glfwCreateWindow(
            WIDTH,
            HEIGHT,
            "BACKROOMS - Level 0",
            nullptr,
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
            GLFW_CURSOR_DISABLED);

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
        AudioManager audio;

        audio.initialize(
            std::string(BACKROOMS_ASSET_DIR) + "/audio");

        setupGeometry();

        // Load environment textures once.
        loadEnvironmentTextures();

        // Generate procedural maze.
        maze.generate();

        // Initialize local fluorescent light sources.
        setupCeilingLights(shader);

        auto spawn = maze.cellToWorld(1, 1);

        cameraPosition = glm::vec3(
            spawn.first,
            1.6f,
            spawn.second);

        if (backroomsEntity.initialize(maze, cameraPosition))
        {
            std::cout << "[ENTITY] A presence is somewhere in Level 0.\n";
        }
        else
        {
            std::cout << "[ENTITY WARNING] Could not find a spawn location.\n";
        }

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
        std::cout << "ESC        - Exit\n";
        std::cout << "====================================\n";
        std::cout << "OpenGL: " << glGetString(GL_VERSION) << "\n";
        std::cout << "Flashlight: ON\n";
        std::cout << "Fluorescent lighting: ON\n";
        std::cout << "====================================\n\n";

        float lastFrame = 0.0f;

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

            processInput(deltaTime);
            audio.update(deltaTime);

            if (backroomsEntity.update(maze, cameraPosition, deltaTime))
            {
                playerHealth = std::max(0.0f, playerHealth - 20.0f);

                std::cout << "[ENTITY] You were attacked! Health: "
                          << playerHealth << "/100\n";

                const std::string title =
                    "BACKROOMS - Level 0 | Health: " +
                    std::to_string(static_cast<int>(playerHealth));

                glfwSetWindowTitle(window, title.c_str());

                if (playerHealth <= 0.0f)
                {
                    std::cout << "\\nYOU DIED. The Backrooms entity caught you.\n";
                    glfwSetWindowShouldClose(window, true);
                }
            }

            glClearColor(
                0.12f,
                0.11f,
                0.07f,
                1.0f);

            glClear(
                GL_COLOR_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT);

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

            glUniform1f(
                glGetUniformLocation(
                    shader,
                    "roomLightIntensity"),
                fluorescentIntensity);

            // Camera view.
            glm::mat4 view = glm::lookAt(
                cameraPosition,
                cameraPosition + cameraFront,
                cameraUp);

            // Projection.
            glm::mat4 projection = glm::perspective(
                glm::radians(75.0f),
                static_cast<float>(WIDTH) /
                    static_cast<float>(HEIGHT),
                0.1f,
                100.0f);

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
                glm::value_ptr(cameraPosition));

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

            renderRoom(shader);
            renderBackroomsEntity(shader);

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
        glDeleteProgram(shader);

        glfwDestroyWindow(window);
        glfwTerminate();
        audio.shutdown();

        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr
            << "\nBACKROOMS ERROR:\n"
            << error.what()
            << std::endl;

        if (window)
            glfwDestroyWindow(window);

        glfwTerminate();

        return -1;
    }
}
