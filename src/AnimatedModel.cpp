#include "AnimatedModel.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>

#include <glm/gtc/type_ptr.hpp>

AnimatedModel::~AnimatedModel()
{
    cleanup();
}

glm::mat4 AnimatedModel::toGlm(const aiMatrix4x4 &a) const
{
    glm::mat4 m(1.0f);

    m[0][0] = a.a1;
    m[1][0] = a.a2;
    m[2][0] = a.a3;
    m[3][0] = a.a4;
    m[0][1] = a.b1;
    m[1][1] = a.b2;
    m[2][1] = a.b3;
    m[3][1] = a.b4;
    m[0][2] = a.c1;
    m[1][2] = a.c2;
    m[2][2] = a.c3;
    m[3][2] = a.c4;
    m[0][3] = a.d1;
    m[1][3] = a.d2;
    m[2][3] = a.d3;
    m[3][3] = a.d4;

    return m;
}

void AnimatedModel::cleanup()
{
    for (auto &mesh : meshes)
    {
        if (mesh.EBO)
            glDeleteBuffers(1, &mesh.EBO);
        if (mesh.VBO)
            glDeleteBuffers(1, &mesh.VBO);
        if (mesh.VAO)
            glDeleteVertexArrays(1, &mesh.VAO);
        if (mesh.textureID)
            glDeleteTextures(1, &mesh.textureID);
    }

    meshes.clear();
    bones.clear();
    boneMapping.clear();
    finalBoneMatrices.clear();
    animations.clear();

    if (fallbackTexture != 0)
    {
        glDeleteTextures(1, &fallbackTexture);
        fallbackTexture = 0;
    }

    scene = nullptr;
    currentAnimation = nullptr;
    loaded = false;
}

bool AnimatedModel::load(const std::string &path)
{
    cleanup();

    scene = importer.ReadFile(
        path,
        aiProcess_Triangulate |
            aiProcess_GenSmoothNormals |
            aiProcess_JoinIdenticalVertices |
            aiProcess_ImproveCacheLocality |
            aiProcess_LimitBoneWeights);

    if (!scene || !scene->mRootNode ||
        (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE))
    {
        std::cerr << "[ANIMATED MODEL] Import failed: "
                  << importer.GetErrorString() << std::endl;
        return false;
    }

    // Create a white fallback texture for meshes without imported textures.
    const unsigned char whitePixel[] = {255, 255, 255, 255};

    glGenTextures(1, &fallbackTexture);
    glBindTexture(GL_TEXTURE_2D, fallbackTexture);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        1,
        1,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        whitePixel);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    globalInverseTransform =
        glm::inverse(toGlm(scene->mRootNode->mTransformation));

    for (unsigned int i = 0; i < scene->mNumAnimations; ++i)
    {
        const aiAnimation *animation = scene->mAnimations[i];

        if (animation && animation->mName.length > 0)
        {
            animations[animation->mName.C_Str()] = animation;
            std::cout << "[ANIMATION] "
                      << animation->mName.C_Str() << std::endl;
        }
    }

    processNode(scene->mRootNode);

    finalBoneMatrices.assign(
        bones.size(),
        glm::mat4(1.0f));

    loaded = !meshes.empty() && !bones.empty();

    std::cout << "[ANIMATED MODEL] "
              << (loaded ? "Loaded" : "Failed")
              << " | Meshes: " << meshes.size()
              << " | Bones: " << bones.size()
              << " | Animations: " << animations.size()
              << std::endl;

    if (!loaded)
        cleanup();

    return loaded;
}

void AnimatedModel::processNode(aiNode *node)
{
    for (unsigned int i = 0; i < node->mNumMeshes; ++i)
    {
        processMesh(scene->mMeshes[node->mMeshes[i]]);
    }

    for (unsigned int i = 0; i < node->mNumChildren; ++i)
    {
        processNode(node->mChildren[i]);
    }
}

void AnimatedModel::processMesh(aiMesh *mesh)
{
    glm::vec3 meshMin(
        mesh->mVertices[0].x,
        mesh->mVertices[0].y,
        mesh->mVertices[0].z);

    glm::vec3 meshMax = meshMin;

    for (unsigned int i = 1; i < mesh->mNumVertices; ++i)
    {
        glm::vec3 p(
            mesh->mVertices[i].x,
            mesh->mVertices[i].y,
            mesh->mVertices[i].z);

        meshMin = glm::min(meshMin, p);
        meshMax = glm::max(meshMax, p);
    }

    std::cout
        << "[KITTY MESH] "
        << (mesh->mName.length > 0 ? mesh->mName.C_Str() : "Unnamed")
        << " | vertices=" << mesh->mNumVertices
        << " | bones=" << mesh->mNumBones
        << " | size=("
        << meshMax.x - meshMin.x << ", "
        << meshMax.y - meshMin.y << ", "
        << meshMax.z - meshMin.z << ")"
        << std::endl;

    std::vector<AnimatedVertex> vertices(mesh->mNumVertices);
    std::vector<unsigned int> indices;

    for (unsigned int i = 0; i < mesh->mNumVertices; ++i)
    {
        vertices[i].position = glm::vec3(
            mesh->mVertices[i].x,
            mesh->mVertices[i].y,
            mesh->mVertices[i].z);

        if (mesh->HasNormals())
        {
            vertices[i].normal = glm::vec3(
                mesh->mNormals[i].x,
                mesh->mNormals[i].y,
                mesh->mNormals[i].z);
        }

        if (mesh->HasTextureCoords(0))
        {
            vertices[i].texCoords = glm::vec2(
                mesh->mTextureCoords[0][i].x,
                mesh->mTextureCoords[0][i].y);
        }

        if (meshes.empty() && i == 0)
            boundsMin = vertices[i].position;
        else
            boundsMin = glm::min(boundsMin, vertices[i].position);
    }

    for (unsigned int i = 0; i < mesh->mNumBones; ++i)
    {
        aiBone *bone = mesh->mBones[i];
        const std::string name = bone->mName.C_Str();

        unsigned int boneID;

        auto found = boneMapping.find(name);

        if (found == boneMapping.end())
        {
            boneID = static_cast<unsigned int>(bones.size());
            boneMapping[name] = boneID;

            AnimatedBone entry;
            entry.name = name;
            entry.id = static_cast<int>(boneID);
            entry.offset = toGlm(bone->mOffsetMatrix);

            bones.push_back(entry);
        }
        else
        {
            boneID = found->second;
        }

        for (unsigned int w = 0; w < bone->mNumWeights; ++w)
        {
            const aiVertexWeight &weight = bone->mWeights[w];
            AnimatedVertex &vertex = vertices[weight.mVertexId];

            for (int slot = 0; slot < 4; ++slot)
            {
                if (vertex.weights[slot] == 0.0f)
                {
                    vertex.boneIDs[slot] = static_cast<int>(boneID);
                    vertex.weights[slot] = weight.mWeight;
                    break;
                }
            }
        }
    }

    for (auto &vertex : vertices)
    {
        const float total =
            vertex.weights.x +
            vertex.weights.y +
            vertex.weights.z +
            vertex.weights.w;

        if (total > 0.00001f)
            vertex.weights /= total;
    }

    for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
    {
        const aiFace &face = mesh->mFaces[i];

        for (unsigned int j = 0; j < face.mNumIndices; ++j)
            indices.push_back(face.mIndices[j]);
    }

    AnimatedMesh result;
    result.indexCount = static_cast<unsigned int>(indices.size());

    glGenVertexArrays(1, &result.VAO);
    glGenBuffers(1, &result.VBO);
    glGenBuffers(1, &result.EBO);

    glBindVertexArray(result.VAO);

    glBindBuffer(GL_ARRAY_BUFFER, result.VBO);
    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(AnimatedVertex),
        vertices.data(),
        GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, result.EBO);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        indices.size() * sizeof(unsigned int),
        indices.data(),
        GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        sizeof(AnimatedVertex),
        reinterpret_cast<void *>(offsetof(AnimatedVertex, position)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE,
        sizeof(AnimatedVertex),
        reinterpret_cast<void *>(offsetof(AnimatedVertex, normal)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(
        2, 2, GL_FLOAT, GL_FALSE,
        sizeof(AnimatedVertex),
        reinterpret_cast<void *>(offsetof(AnimatedVertex, texCoords)));

    glEnableVertexAttribArray(3);
    glVertexAttribIPointer(
        3, 4, GL_INT,
        sizeof(AnimatedVertex),
        reinterpret_cast<void *>(offsetof(AnimatedVertex, boneIDs)));

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(
        4, 4, GL_FLOAT, GL_FALSE,
        sizeof(AnimatedVertex),
        reinterpret_cast<void *>(offsetof(AnimatedVertex, weights)));

    glBindVertexArray(0);

    meshes.push_back(result);
}

bool AnimatedModel::isLoaded() const
{
    return loaded;
}

bool AnimatedModel::hasAnimation(const std::string &name) const
{
    return animations.find(name) != animations.end();
}

float AnimatedModel::getBoundsMinY() const
{
    return boundsMin.y;
}

const aiNodeAnim *AnimatedModel::findChannel(
    const aiAnimation *animation,
    const std::string &nodeName) const
{
    if (!animation)
        return nullptr;

    for (unsigned int i = 0; i < animation->mNumChannels; ++i)
    {
        const aiNodeAnim *channel = animation->mChannels[i];

        if (channel->mNodeName.C_Str() == nodeName)
            return channel;
    }

    return nullptr;
}

glm::mat4 AnimatedModel::interpolateNode(
    const aiNodeAnim *channel,
    double time,
    const aiMatrix4x4 &baseTransform) const
{
    aiVector3D position;
    aiVector3D scaling;
    aiQuaternion rotation;

    baseTransform.Decompose(scaling, rotation, position);

    if (channel->mNumPositionKeys > 0)
    {
        unsigned int index = 0;
        while (index + 1 < channel->mNumPositionKeys &&
               time >= channel->mPositionKeys[index + 1].mTime)
            ++index;

        const auto &a = channel->mPositionKeys[index];

        if (index + 1 < channel->mNumPositionKeys)
        {
            const auto &b = channel->mPositionKeys[index + 1];
            const double duration = b.mTime - a.mTime;
            const float factor = duration > 0.0
                                     ? static_cast<float>((time - a.mTime) / duration)
                                     : 0.0f;
            position = a.mValue + (b.mValue - a.mValue) * factor;
        }
        else
            position = a.mValue;
    }

    if (channel->mNumRotationKeys > 0)
    {
        unsigned int index = 0;
        while (index + 1 < channel->mNumRotationKeys &&
               time >= channel->mRotationKeys[index + 1].mTime)
            ++index;

        const auto &a = channel->mRotationKeys[index];

        if (index + 1 < channel->mNumRotationKeys)
        {
            const auto &b = channel->mRotationKeys[index + 1];
            const double duration = b.mTime - a.mTime;
            const float factor = duration > 0.0
                                     ? static_cast<float>((time - a.mTime) / duration)
                                     : 0.0f;

            aiQuaternion::Interpolate(rotation, a.mValue, b.mValue, factor);
            rotation.Normalize();
        }
        else
            rotation = a.mValue;
    }

    if (channel->mNumScalingKeys > 0)
    {
        unsigned int index = 0;
        while (index + 1 < channel->mNumScalingKeys &&
               time >= channel->mScalingKeys[index + 1].mTime)
            ++index;

        const auto &a = channel->mScalingKeys[index];

        if (index + 1 < channel->mNumScalingKeys)
        {
            const auto &b = channel->mScalingKeys[index + 1];
            const double duration = b.mTime - a.mTime;
            const float factor = duration > 0.0
                                     ? static_cast<float>((time - a.mTime) / duration)
                                     : 0.0f;
            scaling = a.mValue + (b.mValue - a.mValue) * factor;
        }
        else
            scaling = a.mValue;
    }

    glm::quat q(rotation.w, rotation.x, rotation.y, rotation.z);

    glm::mat4 result = glm::translate(
        glm::mat4(1.0f),
        glm::vec3(position.x, position.y, position.z));

    result *= glm::mat4_cast(q);

    return glm::scale(
        result,
        glm::vec3(scaling.x, scaling.y, scaling.z));
}

void AnimatedModel::readHierarchy(
    aiNode *node,
    const glm::mat4 &parentTransform)
{
    const std::string nodeName = node->mName.C_Str();

    glm::mat4 nodeTransform = toGlm(node->mTransformation);

    if (const aiNodeAnim *channel =
            findChannel(currentAnimation, nodeName))
    {
        nodeTransform = interpolateNode(channel, animationTime, node->mTransformation);
    }

    const glm::mat4 globalTransform =
        parentTransform * nodeTransform;

    auto found = boneMapping.find(nodeName);

    if (found != boneMapping.end())
    {
        const unsigned int id = found->second;

        finalBoneMatrices[id] =
            globalInverseTransform *
            globalTransform *
            bones[id].offset;
    }

    for (unsigned int i = 0; i < node->mNumChildren; ++i)
        readHierarchy(node->mChildren[i], globalTransform);
}

void AnimatedModel::update(
    float deltaTime,
    const std::string &animationName)
{
    if (!loaded)
        return;

    auto found = animations.find(animationName);
    if (found == animations.end())
        return;

    if (currentAnimation != found->second)
    {
        currentAnimation = found->second;
        animationTime = 0.0;
    }

    const double ticksPerSecond =
        currentAnimation->mTicksPerSecond > 0.0
            ? currentAnimation->mTicksPerSecond
            : 25.0;

    const double duration = currentAnimation->mDuration;

    animationTime +=
        static_cast<double>(std::max(0.0f, deltaTime)) * ticksPerSecond;

    if (duration > 0.0)
        animationTime = std::fmod(animationTime, duration);
    else
        animationTime = 0.0;

    readHierarchy(scene->mRootNode, glm::mat4(1.0f));
}

void AnimatedModel::draw(
    unsigned int shader,
    const glm::vec3 &position,
    const glm::vec3 &scale,
    float rotationY) const
{
    if (!loaded)
        return;

    glm::mat4 model = glm::translate(
        glm::mat4(1.0f),
        position);

    model = glm::rotate(
        model,
        glm::radians(rotationY),
        glm::vec3(0.0f, 1.0f, 0.0f));

    model = glm::scale(model, scale);

    glUseProgram(shader);

    glUniformMatrix4fv(
        glGetUniformLocation(shader, "model"),
        1,
        GL_FALSE,
        glm::value_ptr(model));

    glUniform3f(
        glGetUniformLocation(shader, "objectColor"),
        1.0f, 1.0f, 1.0f);

    glUniform1i(
        glGetUniformLocation(shader, "isEmissive"),
        0);

    glUniform1i(
        glGetUniformLocation(shader, "surfaceType"),
        0);

    glUniform2f(
        glGetUniformLocation(shader, "textureRepeat"),
        1.0f, 1.0f);

    glUniform1i(
        glGetUniformLocation(shader, "environmentTexture"),
        0);

    for (unsigned int i = 0; i < finalBoneMatrices.size(); ++i)
    {
        const std::string name =
            "finalBonesMatrices[" + std::to_string(i) + "]";

        glUniformMatrix4fv(
            glGetUniformLocation(shader, name.c_str()),
            1,
            GL_FALSE,
            glm::value_ptr(finalBoneMatrices[i]));
    }

    glActiveTexture(GL_TEXTURE0);

    int meshIndex = 0;

    for (const auto &mesh : meshes)
    {
        const float r = (meshIndex & 1) ? 1.0f : 0.2f;
        const float g = (meshIndex & 2) ? 1.0f : 0.2f;
        const float b = (meshIndex & 4) ? 1.0f : 0.2f;

        glUniform3f(
            glGetUniformLocation(shader, "objectColor"),
            r, g, b);

        glBindTexture(
            GL_TEXTURE_2D,
            mesh.textureID != 0 ? mesh.textureID : fallbackTexture);

        glBindVertexArray(mesh.VAO);

        glDrawElements(
            GL_TRIANGLES,
            static_cast<GLsizei>(mesh.indexCount),
            GL_UNSIGNED_INT,
            nullptr);

        std::cout << "[KITTY DEBUG] Mesh " << meshIndex << std::endl;
        ++meshIndex;
    }

    glBindVertexArray(0);
}
