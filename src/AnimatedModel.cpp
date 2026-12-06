#include "AnimatedModel.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <stb_image.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <unordered_map>
#include <vector>
#include <utility>

namespace
{
    struct Vertex
    {
        glm::vec3 position{0.0f};
        glm::vec3 normal{0.0f, 1.0f, 0.0f};
        glm::vec2 uv{0.0f};
        glm::ivec4 boneIds{-1};
        glm::vec4 weights{0.0f};
        float skinRegion = 0.0f;
    };

    struct Mesh
    {
        GLuint vao = 0;
        GLuint vbo = 0;
        GLuint ebo = 0;
        GLsizei indexCount = 0;
        GLuint texture = 0;
        glm::vec3 materialColor{1.0f};
        std::vector<Vertex> vertices;
    };

    struct BoneInfo
    {
        std::string name;
        aiMatrix4x4 offset;
    };

    glm::mat4 toGlm(const aiMatrix4x4 &m)
    {
        glm::mat4 result(1.0f);

        result[0][0] = m.a1;
        result[1][0] = m.a2;
        result[2][0] = m.a3;
        result[3][0] = m.a4;

        result[0][1] = m.b1;
        result[1][1] = m.b2;
        result[2][1] = m.b3;
        result[3][1] = m.b4;

        result[0][2] = m.c1;
        result[1][2] = m.c2;
        result[2][2] = m.c3;
        result[3][2] = m.c4;

        result[0][3] = m.d1;
        result[1][3] = m.d2;
        result[2][3] = m.d3;
        result[3][3] = m.d4;

        return result;
    }

    template <typename T>
    unsigned int findKeyIndex(
        const T *keys,
        unsigned int count,
        double time)
    {
        if (count < 2)
            return 0;

        for (unsigned int i = 0; i < count - 1; ++i)
        {
            if (time < keys[i + 1].mTime)
                return i;
        }

        return count - 2;
    }

    aiVector3D interpolateVector(
        const aiVectorKey *keys,
        unsigned int count,
        double time,
        const aiVector3D &fallback)
    {
        if (!keys || count == 0)
            return fallback;

        if (count == 1 || time <= keys[0].mTime)
            return keys[0].mValue;

        if (time >= keys[count - 1].mTime)
            return keys[count - 1].mValue;

        const unsigned int index = findKeyIndex(keys, count, time);
        const double span = keys[index + 1].mTime - keys[index].mTime;

        if (span <= 0.0)
            return keys[index].mValue;

        const float factor = static_cast<float>(
            (time - keys[index].mTime) / span);

        return keys[index].mValue +
            (keys[index + 1].mValue - keys[index].mValue) * factor;
    }

    aiQuaternion interpolateQuaternion(
        const aiQuatKey *keys,
        unsigned int count,
        double time,
        const aiQuaternion &fallback)
    {
        if (!keys || count == 0)
            return fallback;

        if (count == 1 || time <= keys[0].mTime)
            return keys[0].mValue;

        if (time >= keys[count - 1].mTime)
            return keys[count - 1].mValue;

        const unsigned int index = findKeyIndex(keys, count, time);
        const double span = keys[index + 1].mTime - keys[index].mTime;

        if (span <= 0.0)
            return keys[index].mValue;

        const ai_real factor = static_cast<ai_real>(
            (time - keys[index].mTime) / span);

        aiQuaternion result;
        aiQuaternion::Interpolate(
            result,
            keys[index].mValue,
            keys[index + 1].mValue,
            factor);

        result.Normalize();
        return result;
    }

    void addBoneWeight(
        Vertex &vertex,
        int boneId,
        float weight)
    {
        if (weight <= 0.0f)
            return;

        for (int i = 0; i < 4; ++i)
        {
            if (vertex.boneIds[i] == boneId)
            {
                vertex.weights[i] += weight;
                return;
            }
        }

        for (int i = 0; i < 4; ++i)
        {
            if (vertex.boneIds[i] < 0)
            {
                vertex.boneIds[i] = boneId;
                vertex.weights[i] = weight;
                return;
            }
        }

        int smallest = 0;

        for (int i = 1; i < 4; ++i)
        {
            if (vertex.weights[i] < vertex.weights[smallest])
                smallest = i;
        }

        if (weight > vertex.weights[smallest])
        {
            vertex.boneIds[smallest] = boneId;
            vertex.weights[smallest] = weight;
        }
    }

    void normalizeWeights(Vertex &vertex)
    {
        const float total =
            vertex.weights.x +
            vertex.weights.y +
            vertex.weights.z +
            vertex.weights.w;

        if (total > 0.00001f)
            vertex.weights /= total;
    }

    const char *animationName(EntityAnimation animation)
    {
        switch (animation)
        {
        case EntityAnimation::Idle:       return "Idle";
        case EntityAnimation::Walk:       return "Walk";
        case EntityAnimation::Run:        return "Run";
        case EntityAnimation::Attack:     return "Attack";
        case EntityAnimation::LookAround: return "Look Around";
        }

        return "Idle";
    }
}

struct AnimatedModel::Impl
{
    Assimp::Importer importer;
    const aiScene *scene = nullptr;

    std::vector<Mesh> meshes;
    std::vector<BoneInfo> bones;

    std::unordered_map<std::string, int> boneIndices;
    std::unordered_map<std::string, const aiNode *> nodes;
    std::unordered_map<std::string, GLuint> embeddedTextures;
    std::unordered_map<std::string, const aiNodeAnim *> animationChannels;
    std::unordered_map<std::string, const aiNodeAnim *> previousAnimationChannels;

    std::array<glm::mat4, MAX_BONES> boneMatrices;
    glm::vec3 animatedBoundsMin{0.0f};
    std::array<const aiAnimation *, 5> animations{};

    GLuint boneBuffer = 0;

    aiMatrix4x4 inverseRoot;
    glm::vec3 boundsMin{
        std::numeric_limits<float>::max()};
    glm::vec3 boundsMax{
        std::numeric_limits<float>::lowest()};

    EntityAnimation currentAnimation = EntityAnimation::Idle;
    double animationTime = 0.0;
    bool animationLooping = true;
    bool animationPlaying = false;

    EntityAnimation previousAnimation = EntityAnimation::Idle;
    double previousAnimationTime = 0.0;
    bool previousAnimationLooping = true;
    float crossfadeTime = 0.0f;
    static constexpr float CROSSFADE_DURATION = 0.20f;

    bool loaded = false;

    Impl()
    {
        for (auto &matrix : boneMatrices)
            matrix = glm::mat4(1.0f);
    }

    void collectNodes(const aiNode *node)
    {
        if (!node)
            return;

        nodes[node->mName.C_Str()] = node;

        for (unsigned int i = 0; i < node->mNumChildren; ++i)
            collectNodes(node->mChildren[i]);
    }

    GLuint loadEmbeddedTexture(const aiString &texturePath)
    {
        const std::string key = texturePath.C_Str();

        auto existing = embeddedTextures.find(key);

        if (existing != embeddedTextures.end())
            return existing->second;

        if (!scene || !scene->mTextures)
            return 0;

        const aiTexture *texture = scene->GetEmbeddedTexture(key.c_str());

        if (!texture)
            return 0;

        unsigned char *pixels = nullptr;
        int width = 0;
        int height = 0;
        int channels = 0;

        if (texture->mHeight == 0)
        {
            pixels = stbi_load_from_memory(
                reinterpret_cast<const stbi_uc *>(texture->pcData),
                static_cast<int>(texture->mWidth),
                &width,
                &height,
                &channels,
                STBI_rgb_alpha);
        }
        else
        {
            pixels = stbi_load_from_memory(
                reinterpret_cast<const stbi_uc *>(texture->pcData),
                static_cast<int>(
                    texture->mWidth * texture->mHeight * sizeof(aiTexel)),
                &width,
                &height,
                &channels,
                STBI_rgb_alpha);
        }

        if (!pixels)
        {
            std::cerr
                << "[ANIMATED MODEL] Texture decode failed: "
                << key << std::endl;
            return 0;
        }

        GLuint textureId = 0;
        glGenTextures(1, &textureId);
        glBindTexture(GL_TEXTURE_2D, textureId);

        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RGBA8,
            width,
            height,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            pixels);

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

        stbi_image_free(pixels);

        embeddedTextures[key] = textureId;
        return textureId;
    }

    GLuint getMaterialTexture(unsigned int materialIndex)
    {
        if (!scene || materialIndex >= scene->mNumMaterials)
            return 0;

        const aiMaterial *material = scene->mMaterials[materialIndex];
        aiString texturePath;

        if (material->GetTexture(
                aiTextureType_BASE_COLOR,
                0,
                &texturePath) == AI_SUCCESS)
        {
            return loadEmbeddedTexture(texturePath);
        }

        if (material->GetTexture(
                aiTextureType_DIFFUSE,
                0,
                &texturePath) == AI_SUCCESS)
        {
            return loadEmbeddedTexture(texturePath);
        }

        return 0;
    }

    glm::vec3 getMaterialColor(unsigned int materialIndex)
    {
        if (!scene || materialIndex >= scene->mNumMaterials)
            return glm::vec3(1.0f);

        const aiMaterial *material = scene->mMaterials[materialIndex];
        aiColor4D color(1.0f, 1.0f, 1.0f, 1.0f);

        if (aiGetMaterialColor(
                material,
                AI_MATKEY_BASE_COLOR,
                &color) != AI_SUCCESS)
        {
            aiGetMaterialColor(
                material,
                AI_MATKEY_COLOR_DIFFUSE,
                &color);
        }

        glm::vec3 materialColor(color.r, color.g, color.b);

        return materialColor;
    }

    bool collectBones()
    {
        if (!scene)
            return false;

        for (unsigned int meshIndex = 0;
             meshIndex < scene->mNumMeshes;
             ++meshIndex)
        {
            const aiMesh *mesh = scene->mMeshes[meshIndex];

            for (unsigned int boneIndex = 0;
                 boneIndex < mesh->mNumBones;
                 ++boneIndex)
            {
                const aiBone *bone = mesh->mBones[boneIndex];
                const std::string name = bone->mName.C_Str();

                auto found = boneIndices.find(name);

                if (found == boneIndices.end())
                {
                    if (bones.size() >= MAX_BONES)
                    {
                        std::cerr
                            << "[ANIMATED MODEL] Bone limit exceeded: "
                            << name << std::endl;
                        return false;
                    }

                    const int newIndex =
                        static_cast<int>(bones.size());

                    boneIndices[name] = newIndex;

                    BoneInfo info;
                    info.name = name;
                    info.offset = bone->mOffsetMatrix;
                    bones.push_back(info);
                }
            }
        }

        return !bones.empty();
    }

    bool buildMesh(const aiMesh *source)
    {
        std::vector<Vertex> vertices(source->mNumVertices);
        std::vector<unsigned int> indices;

        for (unsigned int i = 0; i < source->mNumVertices; ++i)
        {
            Vertex &vertex = vertices[i];

            const aiVector3D &position = source->mVertices[i];

            vertex.position = glm::vec3(
                position.x,
                position.y,
                position.z);

            if (source->HasNormals())
            {
                const aiVector3D &normal = source->mNormals[i];

                vertex.normal = glm::normalize(glm::vec3(
                    normal.x,
                    normal.y,
                    normal.z));
            }

            if (source->HasTextureCoords(0))
            {
                const aiVector3D &uv = source->mTextureCoords[0][i];
                vertex.uv = glm::vec2(uv.x, uv.y);
            }

            boundsMin = glm::min(boundsMin, vertex.position);
            boundsMax = glm::max(boundsMax, vertex.position);
        }

        for (unsigned int boneIndex = 0;
             boneIndex < source->mNumBones;
             ++boneIndex)
        {
            const aiBone *bone = source->mBones[boneIndex];

            auto found = boneIndices.find(bone->mName.C_Str());

            if (found == boneIndices.end())
                return false;

            const int globalBoneIndex = found->second;

            for (unsigned int weightIndex = 0;
                 weightIndex < bone->mNumWeights;
                 ++weightIndex)
            {
                const aiVertexWeight &weight =
                    bone->mWeights[weightIndex];

                if (weight.mVertexId >= vertices.size())
                    continue;

                addBoneWeight(
                    vertices[weight.mVertexId],
                    globalBoneIndex,
                    weight.mWeight);
            }
        }

        for (Vertex &vertex : vertices)
        {
            normalizeWeights(vertex);

            float regionWeight = 0.0f;

            for (int i = 0; i < 4; ++i)
            {
                const int boneId = vertex.boneIds[i];

                if (boneId < 0 ||
                    boneId >= static_cast<int>(bones.size()))
                {
                    continue;
                }

                const std::string &boneName =
                    bones[static_cast<size_t>(boneId)].name;

                if (boneName == "Head" ||
                    boneName == "Hand_L" ||
                    boneName == "Hand_R")
                {
                    regionWeight += vertex.weights[i];
                }
            }

            vertex.skinRegion =
                std::clamp(regionWeight, 0.0f, 1.0f);
        }



        for (unsigned int faceIndex = 0;
             faceIndex < source->mNumFaces;
             ++faceIndex)
        {
            const aiFace &face = source->mFaces[faceIndex];

            for (unsigned int i = 0; i < face.mNumIndices; ++i)
                indices.push_back(face.mIndices[i]);
        }

        if (indices.empty())
            return false;

        Mesh mesh;
        mesh.indexCount = static_cast<GLsizei>(indices.size());
        mesh.texture = getMaterialTexture(source->mMaterialIndex);
        mesh.materialColor = getMaterialColor(source->mMaterialIndex);
        mesh.vertices = vertices;

        glGenVertexArrays(1, &mesh.vao);
        glGenBuffers(1, &mesh.vbo);
        glGenBuffers(1, &mesh.ebo);

        glBindVertexArray(mesh.vao);

        glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(
                vertices.size() * sizeof(Vertex)),
            vertices.data(),
            GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.ebo);
        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(
                indices.size() * sizeof(unsigned int)),
            indices.data(),
            GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(
            0, 3, GL_FLOAT, GL_FALSE,
            sizeof(Vertex),
            reinterpret_cast<void *>(offsetof(Vertex, position)));

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(
            1, 3, GL_FLOAT, GL_FALSE,
            sizeof(Vertex),
            reinterpret_cast<void *>(offsetof(Vertex, normal)));

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(
            2, 2, GL_FLOAT, GL_FALSE,
            sizeof(Vertex),
            reinterpret_cast<void *>(offsetof(Vertex, uv)));

        glEnableVertexAttribArray(3);
        glVertexAttribIPointer(
            3, 4, GL_INT,
            sizeof(Vertex),
            reinterpret_cast<void *>(offsetof(Vertex, boneIds)));

        glEnableVertexAttribArray(4);
        glVertexAttribPointer(
            4, 4, GL_FLOAT, GL_FALSE,
            sizeof(Vertex),
            reinterpret_cast<void *>(offsetof(Vertex, weights)));

        glEnableVertexAttribArray(5);
        glVertexAttribPointer(
            5, 1, GL_FLOAT, GL_FALSE,
            sizeof(Vertex),
            reinterpret_cast<void *>(offsetof(Vertex, skinRegion)));

        glBindVertexArray(0);

        meshes.push_back(mesh);
        return true;
    }

    const aiAnimation *findAnimation(const char *name) const
    {
        if (!scene)
            return nullptr;

        for (unsigned int i = 0; i < scene->mNumAnimations; ++i)
        {
            const aiAnimation *animation = scene->mAnimations[i];

            if (std::string(animation->mName.C_Str()) == name)
                return animation;
        }

        return nullptr;
    }
    void evaluateNode(
        const aiNode *node,
        const aiMatrix4x4 &parentTransform,
        double time,
        double previousTime,
        float blendFactor,
        bool blending)
    {
        if (!node)
            return;

        aiVector3D originalScale;
        aiVector3D originalPosition;
        aiQuaternion originalRotation;

        node->mTransformation.Decompose(
            originalScale,
            originalRotation,
            originalPosition);

        const std::string nodeName = node->mName.C_Str();

        aiVector3D currentPosition = originalPosition;
        aiVector3D currentScale = originalScale;
        aiQuaternion currentRotation = originalRotation;

        aiVector3D previousPosition = originalPosition;
        aiVector3D previousScale = originalScale;
        aiQuaternion previousRotation = originalRotation;

        auto currentFound = animationChannels.find(nodeName);

        if (currentFound != animationChannels.end())
        {
            const aiNodeAnim *channel = currentFound->second;

            currentPosition = interpolateVector(
                channel->mPositionKeys,
                channel->mNumPositionKeys,
                time,
                originalPosition);

            currentRotation = interpolateQuaternion(
                channel->mRotationKeys,
                channel->mNumRotationKeys,
                time,
                originalRotation);

            currentScale = interpolateVector(
                channel->mScalingKeys,
                channel->mNumScalingKeys,
                time,
                originalScale);
        }

        auto previousFound =
            previousAnimationChannels.find(nodeName);

        if (blending &&
            previousFound != previousAnimationChannels.end())
        {
            const aiNodeAnim *channel = previousFound->second;

            previousPosition = interpolateVector(
                channel->mPositionKeys,
                channel->mNumPositionKeys,
                previousTime,
                originalPosition);

            previousRotation = interpolateQuaternion(
                channel->mRotationKeys,
                channel->mNumRotationKeys,
                previousTime,
                originalRotation);

            previousScale = interpolateVector(
                channel->mScalingKeys,
                channel->mNumScalingKeys,
                previousTime,
                originalScale);
        }

        if (nodeName == "root")
        {
            currentPosition = originalPosition;
            previousPosition = originalPosition;
        }

        aiVector3D position = currentPosition;
        aiVector3D scale = currentScale;
        aiQuaternion rotation = currentRotation;

        if (blending)
        {
            const float factor = std::clamp(
                blendFactor,
                0.0f,
                1.0f);

            position =
                previousPosition +
                (currentPosition - previousPosition) * factor;

            scale =
                previousScale +
                (currentScale - previousScale) * factor;

            aiQuaternion blendedRotation;

            aiQuaternion::Interpolate(
                blendedRotation,
                previousRotation,
                currentRotation,
                factor);

            blendedRotation.Normalize();
            rotation = blendedRotation;
        }

        aiMatrix4x4 localTransform = node->mTransformation;

        if (currentFound != animationChannels.end() ||
            (blending &&
             previousFound != previousAnimationChannels.end()))
        {
            localTransform = aiMatrix4x4(
                scale,
                rotation,
                position);
        }

        const aiMatrix4x4 globalTransform =
            parentTransform * localTransform;

        auto boneFound = boneIndices.find(nodeName);

        if (boneFound != boneIndices.end())
        {
            const int index = boneFound->second;

            boneMatrices[index] = toGlm(
                inverseRoot *
                globalTransform *
                bones[index].offset);
        }

        for (unsigned int i = 0; i < node->mNumChildren; ++i)
        {
            evaluateNode(
                node->mChildren[i],
                globalTransform,
                time,
                previousTime,
                blendFactor,
                blending);
        }
    }
    void updatePose()
    {
        if (!scene || bones.empty())
            return;

        for (auto &matrix : boneMatrices)
            matrix = glm::mat4(1.0f);

        const int currentIndex = static_cast<int>(currentAnimation);

        if (currentIndex < 0 || currentIndex >= 5)
            return;

        const aiAnimation *animation = animations[currentIndex];

        if (!animation)
            return;

        const double ticksPerSecond =
            animation->mTicksPerSecond > 0.0
                ? animation->mTicksPerSecond
                : 25.0;

        const double duration = animation->mDuration;

        double time = animationTime * ticksPerSecond;

        if (duration > 0.0)
        {
            if (animationLooping)
            {
                time = std::fmod(time, duration);

                if (time < 0.0)
                    time += duration;
            }
            else
            {
                time = std::min(time, duration);
            }
        }

        animationChannels.clear();

        for (unsigned int i = 0;
             i < animation->mNumChannels;
             ++i)
        {
            const aiNodeAnim *channel = animation->mChannels[i];
            animationChannels[channel->mNodeName.C_Str()] = channel;
        }

        const bool blending =
            previousAnimation != currentAnimation &&
            crossfadeTime < CROSSFADE_DURATION;

        double previousTime = 0.0f;
        float blendFactor = 1.0f;

        previousAnimationChannels.clear();

        if (blending)
        {
            const int previousIndex =
                static_cast<int>(previousAnimation);

            if (previousIndex >= 0 && previousIndex < 5)
            {
                const aiAnimation *previous =
                    animations[previousIndex];

                if (previous)
                {
                    const double previousTicksPerSecond =
                        previous->mTicksPerSecond > 0.0
                            ? previous->mTicksPerSecond
                            : 25.0;

                    const double previousDuration =
                        previous->mDuration;

                    previousTime =
                        previousAnimationTime *
                        previousTicksPerSecond;

                    if (previousDuration > 0.0)
                    {
                        if (previousAnimationLooping)
                        {
                            previousTime = std::fmod(
                                previousTime,
                                previousDuration);

                            if (previousTime < 0.0)
                                previousTime += previousDuration;
                        }
                        else
                        {
                            previousTime = std::min(
                                previousTime,
                                previousDuration);
                        }
                    }

                    for (unsigned int i = 0;
                         i < previous->mNumChannels;
                         ++i)
                    {
                        const aiNodeAnim *channel =
                            previous->mChannels[i];

                        previousAnimationChannels[
                            channel->mNodeName.C_Str()] = channel;
                    }

                    blendFactor = std::clamp(
                        crossfadeTime / CROSSFADE_DURATION,
                        0.0f,
                        1.0f);
                }
            }
        }

        evaluateNode(
            scene->mRootNode,
            aiMatrix4x4(),
            time,
            previousTime,
            blendFactor,
            blending);

        animatedBoundsMin = glm::vec3(
            std::numeric_limits<float>::max());

        bool foundVertex = false;

        for (const Mesh &mesh : meshes)
        {
            for (const Vertex &vertex : mesh.vertices)
            {
                glm::mat4 skinMatrix(0.0f);
                float totalWeight = 0.0f;

                for (int i = 0; i < 4; ++i)
                {
                    const int boneId = vertex.boneIds[i];
                    const float weight = vertex.weights[i];

                    if (boneId >= 0 &&
                        boneId < static_cast<int>(MAX_BONES) &&
                        weight > 0.0f)
                    {
                        skinMatrix += boneMatrices[boneId] * weight;
                        totalWeight += weight;
                    }
                }

                glm::vec3 position = vertex.position;

                if (totalWeight > 0.0001f)
                {
                    skinMatrix /= totalWeight;
                    position = glm::vec3(
                        skinMatrix * glm::vec4(vertex.position, 1.0f));
                }

                animatedBoundsMin = glm::min(
                    animatedBoundsMin, position);
                foundVertex = true;
            }
        }

        if (!foundVertex)
            animatedBoundsMin = boundsMin;
    }

    void destroy()
    {
        for (Mesh &mesh : meshes)
        {
            if (mesh.ebo)
                glDeleteBuffers(1, &mesh.ebo);

            if (mesh.vbo)
                glDeleteBuffers(1, &mesh.vbo);

            if (mesh.vao)
                glDeleteVertexArrays(1, &mesh.vao);
        }

        meshes.clear();

        for (const auto &entry : embeddedTextures)
        {
            if (entry.second)
                glDeleteTextures(1, &entry.second);
        }

        embeddedTextures.clear();

        if (boneBuffer)
        {
            glDeleteBuffers(1, &boneBuffer);
            boneBuffer = 0;
        }

        bones.clear();
        boneIndices.clear();
        nodes.clear();
        animationChannels.clear();
        animations.fill(nullptr);

        scene = nullptr;
        importer.FreeScene();

        loaded = false;
        animationPlaying = false;
        animationTime = 0.0;
    }
};

AnimatedModel::AnimatedModel()
    : implementation(std::make_unique<Impl>())
{
}

AnimatedModel::~AnimatedModel()
{
    unload();
}

AnimatedModel::AnimatedModel(AnimatedModel &&) noexcept = default;

AnimatedModel &AnimatedModel::operator=(AnimatedModel &&) noexcept = default;

bool AnimatedModel::load(const std::string &path)
{
    unload();

    Impl &impl = *implementation;

    const unsigned int flags =
        aiProcess_Triangulate |
        aiProcess_GenSmoothNormals |
        aiProcess_JoinIdenticalVertices |
        aiProcess_ImproveCacheLocality |
        aiProcess_LimitBoneWeights |
        aiProcess_ValidateDataStructure;

    impl.scene = impl.importer.ReadFile(path, flags);

    if (!impl.scene ||
        !impl.scene->mRootNode ||
        (impl.scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE))
    {
        std::cerr
            << "[ANIMATED MODEL] Import failed: "
            << impl.importer.GetErrorString()
            << std::endl;

        impl.scene = nullptr;
        return false;
    }

    if (!impl.collectBones())
    {
        std::cerr << "[ANIMATED MODEL] No valid skeleton found."
                  << std::endl;
        impl.destroy();
        return false;
    }

    impl.collectNodes(impl.scene->mRootNode);

    std::cout << "\n[SLENDER ANIMATION DIAGNOSTIC]\n";
    std::cout << "Imported nodes: " << impl.nodes.size() << "\n";
    std::cout << "Imported bones: " << impl.bones.size() << "\n";

    for (unsigned int a = 0; a < impl.scene->mNumAnimations; ++a)
    {
        const aiAnimation *animation = impl.scene->mAnimations[a];
        unsigned int matched = 0;

        for (unsigned int c = 0; c < animation->mNumChannels; ++c)
        {
            const std::string name =
                animation->mChannels[c]->mNodeName.C_Str();

            if (impl.nodes.find(name) != impl.nodes.end())
                ++matched;
        }

        std::cout
            << "Animation: " << animation->mName.C_Str()
            << " | Channels: " << animation->mNumChannels
            << " | Matched nodes: " << matched
            << "\n";
    }

    aiMatrix4x4 rootTransform = impl.scene->mRootNode->mTransformation;
    rootTransform.Inverse();
    impl.inverseRoot = rootTransform;

    const char *requiredAnimations[5] = {
        "Idle",
        "Walk",
        "Run",
        "Attack",
        "Look Around"
    };

    for (int i = 0; i < 5; ++i)
    {
        impl.animations[i] =
            impl.findAnimation(requiredAnimations[i]);

        if (!impl.animations[i])
        {
            std::cerr
                << "[ANIMATED MODEL] Required animation missing: "
                << requiredAnimations[i]
                << std::endl;

            impl.destroy();
            return false;
        }
    }

    for (unsigned int i = 0;
         i < impl.scene->mNumMeshes;
         ++i)
    {
        if (!impl.buildMesh(impl.scene->mMeshes[i]))
        {
            std::cerr
                << "[ANIMATED MODEL] Mesh processing failed at index "
                << i << std::endl;

            impl.destroy();
            return false;
        }
    }

    if (impl.meshes.empty())
    {
        std::cerr << "[ANIMATED MODEL] No renderable meshes found."
                  << std::endl;
        impl.destroy();
        return false;
    }

    glGenBuffers(1, &impl.boneBuffer);
    glBindBuffer(GL_UNIFORM_BUFFER, impl.boneBuffer);

    glBufferData(
        GL_UNIFORM_BUFFER,
        sizeof(glm::mat4) * MAX_BONES,
        nullptr,
        GL_DYNAMIC_DRAW);

    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    impl.loaded = true;
    impl.currentAnimation = EntityAnimation::Idle;
    impl.animationTime = 0.0;
    impl.animationLooping = true;
    impl.animationPlaying = true;
    impl.updatePose();

    std::cout
        << "[ANIMATED MODEL] Loaded successfully"
        << " | Meshes: " << impl.meshes.size()
        << " | Bones: " << impl.bones.size()
        << " | Animations: 5"
        << std::endl;

    return true;
}

void AnimatedModel::unload()
{
    if (implementation)
        implementation->destroy();
}

bool AnimatedModel::isLoaded() const
{
    return implementation && implementation->loaded;
}

bool AnimatedModel::playAnimation(
    EntityAnimation animation,
    bool loop)
{
    if (!isLoaded())
        return false;

    Impl &impl = *implementation;
    const int index = static_cast<int>(animation);

    if (index < 0 || index >= 5 || !impl.animations[index])
        return false;

    if (impl.currentAnimation == animation &&
        impl.animationPlaying &&
        impl.animationLooping == loop)
    {
        return true;
    }

    impl.previousAnimation = impl.currentAnimation;
    impl.previousAnimationTime = impl.animationTime;
    impl.previousAnimationLooping = impl.animationLooping;
    impl.crossfadeTime = 0.0f;

    impl.currentAnimation = animation;
    impl.animationTime = 0.0;
    impl.animationLooping = loop;
    impl.animationPlaying = true;

    impl.updatePose();

    return true;
}

void AnimatedModel::update(float deltaTime)
{
    if (!isLoaded())
        return;

    Impl &impl = *implementation;

    const float safeDeltaTime = std::max(0.0f, deltaTime);

    if (impl.animationPlaying)
    {
        impl.animationTime +=
            static_cast<double>(safeDeltaTime);

        const aiAnimation *animation =
            impl.animations[static_cast<int>(impl.currentAnimation)];

        if (animation && !impl.animationLooping)
        {
            const double ticksPerSecond =
                animation->mTicksPerSecond > 0.0
                    ? animation->mTicksPerSecond
                    : 25.0;

            const double durationSeconds =
                animation->mDuration / ticksPerSecond;

            if (impl.animationTime >= durationSeconds)
            {
                impl.animationTime = durationSeconds;
                impl.animationPlaying = false;
            }
        }
    }

    if (impl.previousAnimation != impl.currentAnimation &&
        impl.crossfadeTime < Impl::CROSSFADE_DURATION)
    {
        impl.crossfadeTime = std::min(
            Impl::CROSSFADE_DURATION,
            impl.crossfadeTime + safeDeltaTime);

        const int previousIndex =
            static_cast<int>(impl.previousAnimation);

        if (previousIndex >= 0 && previousIndex < 5)
        {
            const aiAnimation *previous =
                impl.animations[previousIndex];

            if (previous)
            {
                const double previousTicksPerSecond =
                    previous->mTicksPerSecond > 0.0
                        ? previous->mTicksPerSecond
                        : 25.0;

                if (impl.previousAnimationLooping)
                {
                    impl.previousAnimationTime +=
                        static_cast<double>(safeDeltaTime);
                }
                else
                {
                    const double previousDurationSeconds =
                        previous->mDuration /
                        previousTicksPerSecond;

                    impl.previousAnimationTime = std::min(
                        impl.previousAnimationTime +
                            static_cast<double>(safeDeltaTime),
                        previousDurationSeconds);
                }
            }
        }
    }

    impl.updatePose();
}

void AnimatedModel::draw(
    unsigned int shader,
    const glm::vec3 &position,
    const glm::vec3 &scale,
    float rotationY) const
{
    if (!isLoaded())
        return;

    const Impl &impl = *implementation;

    const glm::mat4 model =
        glm::translate(glm::mat4(1.0f), position) *
        glm::rotate(
            glm::mat4(1.0f),
            glm::radians(rotationY),
            glm::vec3(0.0f, 1.0f, 0.0f)) *
        glm::scale(glm::mat4(1.0f), scale);

    glUseProgram(shader);

    glUniformMatrix4fv(
        glGetUniformLocation(shader, "model"),
        1,
        GL_FALSE,
        glm::value_ptr(model));

    glUniform1i(
        glGetUniformLocation(shader, "environmentTexture"),
        0);

    glUniform1i(
        glGetUniformLocation(shader, "surfaceType"),
        0);

    glUniform1i(
        glGetUniformLocation(shader, "entitySkinMode"),
        1);

    glUniform1i(
        glGetUniformLocation(shader, "isEmissive"),
        0);

    glUniform2f(
        glGetUniformLocation(shader, "textureRepeat"),
        1.0f,
        1.0f);

    glBindBuffer(GL_UNIFORM_BUFFER, impl.boneBuffer);

    glBufferSubData(
        GL_UNIFORM_BUFFER,
        0,
        sizeof(glm::mat4) * MAX_BONES,
        impl.boneMatrices.data());

    glBindBufferBase(
        GL_UNIFORM_BUFFER,
        0,
        impl.boneBuffer);

    glActiveTexture(GL_TEXTURE0);

    for (const Mesh &mesh : impl.meshes)
    {
        const glm::vec3 entityMaterialColor(1.0f);

        glUniform3fv(
            glGetUniformLocation(shader, "objectColor"),
            1,
            glm::value_ptr(entityMaterialColor));

        glBindTexture(GL_TEXTURE_2D, mesh.texture);
        glBindVertexArray(mesh.vao);

        glDrawElements(
            GL_TRIANGLES,
            mesh.indexCount,
            GL_UNSIGNED_INT,
            nullptr);
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    glUniform1i(
        glGetUniformLocation(shader, "entitySkinMode"),
        0);
}

glm::vec3 AnimatedModel::getBoundsMin() const
{
    return isLoaded()
        ? implementation->boundsMin
        : glm::vec3(0.0f);
}

glm::vec3 AnimatedModel::getAnimatedBoundsMin() const
{
    return isLoaded()
        ? implementation->animatedBoundsMin
        : glm::vec3(0.0f);
}

glm::vec3 AnimatedModel::getBoundsMax() const
{
    return isLoaded()
        ? implementation->boundsMax
        : glm::vec3(0.0f);
}

bool AnimatedModel::isAnimationPlaying() const
{
    return isLoaded() && implementation->animationPlaying;
}

EntityAnimation AnimatedModel::getCurrentAnimation() const
{
    return isLoaded()
        ? implementation->currentAnimation
        : EntityAnimation::Idle;
}


