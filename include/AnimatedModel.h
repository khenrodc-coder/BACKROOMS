#pragma once

#include <string>
#include <vector>
#include <unordered_map>

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

struct AnimatedVertex
{
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 texCoords{0.0f};
    glm::ivec4 boneIDs{-1};
    glm::vec4 weights{0.0f};
};

struct AnimatedMesh
{
    unsigned int VAO = 0;
    unsigned int VBO = 0;
    unsigned int EBO = 0;
    unsigned int indexCount = 0;
    unsigned int textureID = 0;
    glm::vec3 materialColor{1.0f};
};

struct AnimatedBone
{
    std::string name;
    int id = -1;
    glm::mat4 offset{1.0f};
};

struct AnimatedNode
{
    std::string name;
    glm::mat4 transform{1.0f};
    std::vector<AnimatedNode> children;
};

class AnimatedModel
{
public:
    AnimatedModel() = default;
    ~AnimatedModel();

    AnimatedModel(const AnimatedModel&) = delete;
    AnimatedModel& operator=(const AnimatedModel&) = delete;

    bool load(const std::string& path);

    void update(float deltaTime, const std::string& animationName);
    void draw(
        unsigned int shader,
        const glm::vec3& position,
        const glm::vec3& scale,
        float rotationY = 0.0f) const;

    bool isLoaded() const;
    bool hasAnimation(const std::string& name) const;
    float getBoundsMinY() const;

private:
    Assimp::Importer importer;
    const aiScene* scene = nullptr;

    std::vector<AnimatedMesh> meshes;
    std::vector<AnimatedBone> bones;
    std::unordered_map<std::string, unsigned int> boneMapping;

    std::vector<glm::mat4> finalBoneMatrices;

    std::unordered_map<std::string, const aiAnimation*> animations;

    glm::mat4 globalInverseTransform{1.0f};
    glm::vec3 boundsMin{0.0f};

    double animationTime = 0.0;
    const aiAnimation* currentAnimation = nullptr;

    bool loaded = false;
    unsigned int fallbackTexture = 0;

    void processNode(aiNode* node);
    void processMesh(aiMesh* mesh);

    void readHierarchy(
        aiNode* node,
        const glm::mat4& parentTransform);

    glm::mat4 interpolateNode(
        const aiNodeAnim* channel,
        double time,
        const aiMatrix4x4& baseTransform) const;

    const aiNodeAnim* findChannel(
        const aiAnimation* animation,
        const std::string& nodeName) const;

    glm::mat4 toGlm(const aiMatrix4x4& matrix) const;
    void cleanup();
};




