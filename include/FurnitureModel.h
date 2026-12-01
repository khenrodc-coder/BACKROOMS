#pragma once

#include <string>
#include <vector>

#include <glad/gl.h>
#include <glm/glm.hpp>

struct FurnitureVertex
{
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 texCoords{0.0f};
};

struct FurnitureTexture
{
    unsigned int id = 0;
    std::string type;
    std::string path;
};

struct FurnitureMesh
{
    std::vector<FurnitureVertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<FurnitureTexture> textures;

    glm::vec3 materialColor{1.0f};

    unsigned int VAO = 0;
    unsigned int VBO = 0;
    unsigned int EBO = 0;

    FurnitureMesh(
        const std::vector<FurnitureVertex> &vertices,
        const std::vector<unsigned int> &indices,
        const std::vector<FurnitureTexture> &textures,
        const glm::vec3 &materialColor);

    ~FurnitureMesh();

    FurnitureMesh(const FurnitureMesh &) = delete;
    FurnitureMesh &operator=(const FurnitureMesh &) = delete;

    FurnitureMesh(FurnitureMesh &&other) noexcept;
    FurnitureMesh &operator=(FurnitureMesh &&other) noexcept;

    void draw(
        unsigned int shader,
        const glm::vec3 &colorMultiplier = glm::vec3(1.0f)) const;

private:
    void setupMesh();
};

class FurnitureModel
{
public:
    FurnitureModel() = default;
    ~FurnitureModel();

    FurnitureModel(const FurnitureModel &) = delete;
    FurnitureModel &operator=(const FurnitureModel &) = delete;

    bool load(
        const std::string &path,
        const std::vector<std::string> &selectedMeshNames = {});
    void unload();

    void draw(
        unsigned int shader,
        const glm::vec3 &position,
        const glm::vec3 &scale,
        float rotationY = 0.0f) const;

    bool isLoaded() const;
    glm::vec3 getBoundsMin() const;
    glm::vec3 getBoundsMax() const;

    // Optional model-wide color override.
    void setColorOverride(const glm::vec3 &color);
    void clearColorOverride();

private:
    std::vector<FurnitureMesh> meshes;
    std::vector<std::string> selectedMeshNames;
    std::vector<unsigned int> loadedTextures;
    unsigned int fallbackTexture = 0;

    glm::vec3 boundsMin{0.0f};
    glm::vec3 boundsMax{0.0f};
    bool hasBounds = false;

    glm::vec3 colorOverride{1.0f};
    bool useColorOverride = false;

    void processNode(
        void *node,
        const void *scene,
        const std::string &directory);

    void cleanup();
};
