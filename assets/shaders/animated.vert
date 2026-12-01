#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
layout(location = 3) in ivec4 aBoneIDs;
layout(location = 4) in vec4 aWeights;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec2 textureRepeat;

const int MAX_BONES = 100;
uniform mat4 finalBonesMatrices[MAX_BONES];

void main()
{
    mat4 boneTransform = mat4(0.0);
    float totalWeight = 0.0;

    for (int i = 0; i < 4; ++i)
    {
        int boneID = aBoneIDs[i];
        float weight = aWeights[i];

        if (boneID >= 0 && boneID < MAX_BONES && weight > 0.0)
        {
            boneTransform += finalBonesMatrices[boneID] * weight;
            totalWeight += weight;
        }
    }

    vec4 localPosition = vec4(aPos, 1.0);
    vec3 localNormal = aNormal;

    if (totalWeight > 0.0001)
    {
        localPosition = boneTransform * localPosition;
        localNormal = mat3(boneTransform) * localNormal;
    }

    vec4 worldPosition = model * localPosition;

    FragPos = worldPosition.xyz;
    Normal = mat3(transpose(inverse(model))) * localNormal;
    TexCoord = aTexCoord * textureRepeat;

    gl_Position = projection * view * worldPosition;
}
