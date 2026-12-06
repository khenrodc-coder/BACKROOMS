#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
layout(location = 5) in float aSkinRegion;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;
out float SkinRegion;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec2 textureRepeat;

void main()
{
    vec4 worldPosition = model * vec4(aPos, 1.0);

    FragPos = worldPosition.xyz;
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoord = aTexCoord * textureRepeat;
    SkinRegion = aSkinRegion;

    gl_Position = projection * view * worldPosition;
}
