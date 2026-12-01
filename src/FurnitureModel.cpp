
#include "FurnitureModel.h"

#include <iostream>
#include <filesystem>
#include <cstring>
#include <cstddef>
#include <utility>
#include <algorithm>

#include <glm/gtc/type_ptr.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <assimp/material.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace
{
    unsigned int loadEmbeddedTexture(
        const aiTexture *texture)
    {
        if (!texture)
            return 0;

        int width = 0;
        int height = 0;
        int channels = 0;

        unsigned char *pixels = nullptr;

        if (texture->mHeight == 0)
        {
            pixels = stbi_load_from_memory(
                reinterpret_cast<const unsigned char *>(texture->pcData),
                static_cast<int>(texture->mWidth),
                &width,
                &height,
                &channels,
                4);
        }
        else
        {
            pixels = stbi_load_from_memory(
                reinterpret_cast<const unsigned char *>(texture->pcData),
                static_cast<int>(texture->mWidth * texture->mHeight * sizeof(aiTexel)),
                &width,
                &height,
                &channels,
                4);
        }

        if (!pixels)
            return 0;

        unsigned int textureID = 0;

        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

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

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(pixels);

        glBindTexture(GL_TEXTURE_2D, 0);

        return textureID;
    }
}

FurnitureMesh::FurnitureMesh(
    const std::vector<FurnitureVertex> &meshVertices,
    const std::vector<unsigned int> &meshIndices,
    const std::vector<FurnitureTexture> &meshTextures,
    const glm::vec3 &meshMaterialColor)
    : vertices(meshVertices),
      indices(meshIndices),
      textures(meshTextures),
      materialColor(meshMaterialColor)
{
    setupMesh();
}

FurnitureMesh::~FurnitureMesh()
{
    if (VAO != 0)
        glDeleteVertexArrays(1, &VAO);

    if (VBO != 0)
        glDeleteBuffers(1, &VBO);

    if (EBO != 0)
        glDeleteBuffers(1, &EBO);
}

FurnitureMesh::FurnitureMesh(FurnitureMesh &&other) noexcept
    : vertices(std::move(other.vertices)),
      indices(std::move(other.indices)),
      textures(std::move(other.textures)),
      materialColor(other.materialColor),
      VAO(std::exchange(other.VAO, 0)),
      VBO(std::exchange(other.VBO, 0)),
      EBO(std::exchange(other.EBO, 0))
{
}

FurnitureMesh &FurnitureMesh::operator=(FurnitureMesh &&other) noexcept
{
    if (this == &other)
        return *this;

    if (VAO != 0)
        glDeleteVertexArrays(1, &VAO);

    if (VBO != 0)
        glDeleteBuffers(1, &VBO);

    if (EBO != 0)
        glDeleteBuffers(1, &EBO);

    vertices = std::move(other.vertices);
    indices = std::move(other.indices);
    textures = std::move(other.textures);
    materialColor = other.materialColor;

    VAO = std::exchange(other.VAO, 0);
    VBO = std::exchange(other.VBO, 0);
    EBO = std::exchange(other.EBO, 0);

    return *this;
}

void FurnitureMesh::setupMesh()
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(FurnitureVertex),
        vertices.data(),
        GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        indices.size() * sizeof(unsigned int),
        indices.data(),
        GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        sizeof(FurnitureVertex),
        reinterpret_cast<void *>(offsetof(FurnitureVertex, position)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE,
        sizeof(FurnitureVertex),
        reinterpret_cast<void *>(offsetof(FurnitureVertex, normal)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(
        2, 2, GL_FLOAT, GL_FALSE,
        sizeof(FurnitureVertex),
        reinterpret_cast<void *>(offsetof(FurnitureVertex, texCoords)));

    glBindVertexArray(0);
}

void FurnitureMesh::draw(
    unsigned int shader,
    const glm::vec3 &colorMultiplier) const
{
    const GLint colorLocation =
        glGetUniformLocation(shader, "objectColor");

    const GLint surfaceLocation =
        glGetUniformLocation(shader, "surfaceType");

    const GLint emissiveLocation =
        glGetUniformLocation(shader, "isEmissive");

    const GLint textureLocation =
        glGetUniformLocation(shader, "environmentTexture");

    const GLint repeatLocation =
        glGetUniformLocation(shader, "textureRepeat");

    glUniform3fv(
        colorLocation,
        1,
        glm::value_ptr(materialColor * colorMultiplier));

    glUniform1i(surfaceLocation, 0);
    glUniform1i(emissiveLocation, 0);
    glUniform2f(repeatLocation, 1.0f, 1.0f);
    glUniform1i(textureLocation, 0);

    glActiveTexture(GL_TEXTURE0);

    if (!textures.empty() && textures[0].id != 0)
    {
        glBindTexture(GL_TEXTURE_2D, textures[0].id);
    }
    else
    {
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    glBindVertexArray(VAO);

    glDrawElements(
        GL_TRIANGLES,
        static_cast<GLsizei>(indices.size()),
        GL_UNSIGNED_INT,
        nullptr);

    glBindVertexArray(0);
}

FurnitureModel::~FurnitureModel()
{
    cleanup();
}

void FurnitureModel::cleanup()
{
    meshes.clear();

    for (unsigned int texture : loadedTextures)
    {
        if (texture != 0)
            glDeleteTextures(1, &texture);
    }

    loadedTextures.clear();
    fallbackTexture = 0;
}

void FurnitureModel::unload()
{
    cleanup();
}

bool FurnitureModel::load(
    const std::string &path,
    const std::vector<std::string> &meshNames)
{
    cleanup();
    selectedMeshNames = meshNames;
    hasBounds = false;
    boundsMin = glm::vec3(0.0f);
    boundsMax = glm::vec3(0.0f);

    // Create a 1x1 white texture for meshes without image textures.
    const unsigned char whitePixel[] = {
        255, 255, 255, 255};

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
        GL_LINEAR);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);

    if (fallbackTexture != 0)
        loadedTextures.push_back(fallbackTexture);

    Assimp::Importer importer;

    const aiScene *scene = importer.ReadFile(
        path,
        aiProcess_Triangulate |
            aiProcess_GenSmoothNormals |
            aiProcess_JoinIdenticalVertices |
            aiProcess_ImproveCacheLocality |
            aiProcess_SortByPType |
            aiProcess_PreTransformVertices);

    if (!scene || !scene->mRootNode)
    {
        std::cerr
            << "[FURNITURE] Failed to load model: "
            << path << "\n"
            << importer.GetErrorString()
            << std::endl;

        return false;
    }

    const std::filesystem::path modelPath(path);

    // TEMPORARY STAGE 8.4 - LIST ALL IMPORTED MESH NAMES
    std::cout
        << "\n[FURNITURE DIAGNOSTIC] All imported meshes: "
        << path << std::endl;

    for (unsigned int i = 0; i < scene->mNumMeshes; ++i)
    {
        std::cout
            << "  [" << i << "] "
            << scene->mMeshes[i]->mName.C_Str()
            << std::endl;
    }

    std::cout << std::endl;

    processNode(
        scene->mRootNode,
        scene,
        modelPath.parent_path().string());

    if (hasBounds)
    {
        const glm::vec3 dimensions = boundsMax - boundsMin;

        std::cout
            << "[FURNITURE] Dimensions: "
            << dimensions.x << " x "
            << dimensions.y << " x "
            << dimensions.z
            << std::endl;
    }

    std::cout
        << "[FURNITURE] Loaded "
        << path
        << " | Meshes: "
        << meshes.size()
        << std::endl;

    return !meshes.empty();
}

void FurnitureModel::processNode(
    void *nodePointer,
    const void *scenePointer,
    const std::string &directory)
{
    const aiNode *node =
        static_cast<const aiNode *>(nodePointer);

    const aiScene *scene =
        static_cast<const aiScene *>(scenePointer);

    for (unsigned int i = 0; i < node->mNumMeshes; ++i)
    {
        const aiMesh *mesh =
            scene->mMeshes[node->mMeshes[i]];
        // Select exact mesh names or all meshes matching a prefix ending in '*'.
        if (!selectedMeshNames.empty())
        {
            const std::string meshName = mesh->mName.C_Str();
            bool meshSelected = false;

            for (const std::string &selection : selectedMeshNames)
            {
                if (!selection.empty() && selection.back() == '*')
                {
                    const std::string prefix =
                        selection.substr(0, selection.size() - 1);

                    if (meshName.rfind(prefix, 0) == 0)
                    {
                        meshSelected = true;
                        break;
                    }
                }
                else if (meshName == selection)
                {
                    meshSelected = true;
                    break;
                }
            }

            if (!meshSelected)
                continue;
        }
        // STAGE 8.3 - INDIVIDUAL FURNITURE MESH DIMENSIONS

        glm::vec3 meshMin(
            mesh->mVertices[0].x,
            mesh->mVertices[0].y,
            mesh->mVertices[0].z);

        glm::vec3 meshMax = meshMin;

        for (unsigned int vertexIndex = 1;
             vertexIndex < mesh->mNumVertices;
             ++vertexIndex)
        {
            const glm::vec3 vertexPosition(
                mesh->mVertices[vertexIndex].x,
                mesh->mVertices[vertexIndex].y,
                mesh->mVertices[vertexIndex].z);

            meshMin = glm::min(meshMin, vertexPosition);
            meshMax = glm::max(meshMax, vertexPosition);
        }

        const glm::vec3 meshDimensions = meshMax - meshMin;

        std::cout
            << "[FURNITURE MESH] "
            << (mesh->mName.length > 0
                    ? mesh->mName.C_Str()
                    : "Unnamed")
            << " | Dimensions: "
            << meshDimensions.x << " x "
            << meshDimensions.y << " x "
            << meshDimensions.z
            << " | Min: "
            << meshMin.x << ", "
            << meshMin.y << ", "
            << meshMin.z
            << " | Max: "
            << meshMax.x << ", "
            << meshMax.y << ", "
            << meshMax.z
            << std::endl;

        std::vector<FurnitureVertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<FurnitureTexture> textures;

        for (unsigned int v = 0; v < mesh->mNumVertices; ++v)
        {
            FurnitureVertex vertex;

            vertex.position = glm::vec3(
                mesh->mVertices[v].x,
                mesh->mVertices[v].y,
                mesh->mVertices[v].z);

            if (!hasBounds)
            {
                boundsMin = vertex.position;
                boundsMax = vertex.position;
                hasBounds = true;
            }
            else
            {
                boundsMin = glm::min(boundsMin, vertex.position);
                boundsMax = glm::max(boundsMax, vertex.position);
            }

            if (mesh->HasNormals())
            {
                vertex.normal = glm::vec3(
                    mesh->mNormals[v].x,
                    mesh->mNormals[v].y,
                    mesh->mNormals[v].z);
            }

            if (mesh->HasTextureCoords(0))
            {
                vertex.texCoords = glm::vec2(
                    mesh->mTextureCoords[0][v].x,
                    mesh->mTextureCoords[0][v].y);
            }

            vertices.push_back(vertex);
        }

        for (unsigned int f = 0; f < mesh->mNumFaces; ++f)
        {
            const aiFace &face = mesh->mFaces[f];

            for (unsigned int j = 0; j < face.mNumIndices; ++j)
                indices.push_back(face.mIndices[j]);
        }

        glm::vec3 materialColor(1.0f);

        if (mesh->mMaterialIndex < scene->mNumMaterials)
        {
            aiMaterial *material =
                scene->mMaterials[mesh->mMaterialIndex];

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

            materialColor = glm::vec3(
                color.r,
                color.g,
                color.b);

            aiString texturePath;

            if (material->GetTexture(
                    aiTextureType_BASE_COLOR,
                    0,
                    &texturePath) == AI_SUCCESS ||
                material->GetTexture(
                    aiTextureType_DIFFUSE,
                    0,
                    &texturePath) == AI_SUCCESS)
            {
                const aiTexture *embedded =
                    scene->GetEmbeddedTexture(texturePath.C_Str());

                if (embedded)
                {
                    const unsigned int textureID =
                        loadEmbeddedTexture(embedded);

                    if (textureID != 0)
                    {
                        loadedTextures.push_back(textureID);

                        textures.push_back({textureID,
                                            "diffuse",
                                            texturePath.C_Str()});
                    }
                }
            }
        }

        if (textures.empty() && fallbackTexture != 0)
        {
            textures.push_back({fallbackTexture,
                                "diffuse",
                                "fallback_white"});
        }

        meshes.emplace_back(
            vertices,
            indices,
            textures,
            materialColor);
    }

    for (unsigned int i = 0; i < node->mNumChildren; ++i)
    {
        processNode(
            node->mChildren[i],
            scene,
            directory);
    }
}

void FurnitureModel::draw(
    unsigned int shader,
    const glm::vec3 &position,
    const glm::vec3 &scale,
    float rotationY) const
{
    if (meshes.empty())
        return;

    glm::mat4 model(1.0f);

    model = glm::translate(model, position);
    model = glm::rotate(
        model,
        glm::radians(rotationY),
        glm::vec3(0.0f, 1.0f, 0.0f));

    model = glm::scale(model, scale);
    // Center the model horizontally without changing its floor height.
    const glm::vec3 modelCenter(
        (boundsMin.x + boundsMax.x) * 0.5f,
        0.0f,
        (boundsMin.z + boundsMax.z) * 0.5f);

    model = glm::translate(model, -modelCenter);

    const GLint modelLocation =
        glGetUniformLocation(shader, "model");

    glUniformMatrix4fv(
        modelLocation,
        1,
        GL_FALSE,
        glm::value_ptr(model));
    const glm::vec3 multiplier =
        useColorOverride
            ? colorOverride
            : glm::vec3(1.0f);

    for (const FurnitureMesh &mesh : meshes)
        mesh.draw(shader, multiplier);
}

bool FurnitureModel::isLoaded() const
{
    return !meshes.empty();
}
glm::vec3 FurnitureModel::getBoundsMin() const
{
    return boundsMin;
}

glm::vec3 FurnitureModel::getBoundsMax() const
{
    return boundsMax;
}
void FurnitureModel::setColorOverride(const glm::vec3 &color)
{
    colorOverride = glm::clamp(color, glm::vec3(0.0f), glm::vec3(1.0f));
    useColorOverride = true;
}

void FurnitureModel::clearColorOverride()
{
    colorOverride = glm::vec3(1.0f);
    useColorOverride = false;
}
