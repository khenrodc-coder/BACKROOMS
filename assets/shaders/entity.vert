#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
layout(location = 3) in ivec4 aBoneIds;
layout(location = 4) in vec4 aWeights;
layout(location = 5) in float aSkinRegion;

layout(std140) uniform BoneMatrices
{
    mat4 bones[80];
};

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec2 textureRepeat;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;
out float SkinRegion;

void main()
{
    mat4 skinMatrix = mat4(0.0);
    float totalWeight = 0.0;

    for (int i = 0; i < 4; ++i)
    {
        int boneId = aBoneIds[i];
        float weight = aWeights[i];

        if (boneId >= 0 && boneId < 80 && weight > 0.0)
        {
            skinMatrix += bones[boneId] * weight;
            totalWeight += weight;
        }
    }

    vec4 localPosition;
    vec3 localNormal;

    if (totalWeight > 0.0001)
    {
        skinMatrix /= totalWeight;

        localPosition = skinMatrix * vec4(aPosition, 1.0);

        localNormal =
            transpose(inverse(mat3(skinMatrix))) * aNormal;
    }
    else
    {
        localPosition = vec4(aPosition, 1.0);
        localNormal = aNormal;
    }

    vec4 worldPosition = model * localPosition;

    FragPos = worldPosition.xyz;

    Normal =
        mat3(transpose(inverse(model))) * localNormal;

    TexCoord = aTexCoord * textureRepeat;
SkinRegion = aSkinRegion;

    gl_Position = projection * view * worldPosition;
}

