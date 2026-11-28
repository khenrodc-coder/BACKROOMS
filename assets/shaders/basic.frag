#version 330 core

out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

uniform vec3 objectColor;
uniform vec3 lightPos;

uniform vec3 viewPos;
uniform vec3 flashlightDirection;
uniform int flashlightEnabled;

uniform sampler2D environmentTexture;

void main()
{
    vec3 texel = texture(environmentTexture, TexCoord).rgb;
    vec3 surfaceColor = texel * objectColor;
    vec3 normal = normalize(Normal);

    // Soft ambient room illumination.
    vec3 roomLightDirection = normalize(lightPos - FragPos);
    float roomDiffuse = max(dot(normal, roomLightDirection), 0.0);
    vec3 lighting = surfaceColor * (0.48 + roomDiffuse * 0.22);

    // Player flashlight.
    if (flashlightEnabled == 1)
    {
        vec3 lightDirection = normalize(viewPos - FragPos);
        vec3 fragmentDirection = normalize(FragPos - viewPos);

        float theta = dot(
            fragmentDirection,
            normalize(flashlightDirection)
        );

        float innerCutoff = cos(radians(12.5));
        float outerCutoff = cos(radians(19.0));

        float intensity = clamp(
            (theta - outerCutoff) / (innerCutoff - outerCutoff),
            0.0,
            1.0
        );

        float diffuse = max(dot(normal, lightDirection), 0.0);
        float distanceToFragment = length(viewPos - FragPos);

        float attenuation = 1.0 / (
            1.0 +
            0.075 * distanceToFragment +
            0.018 * distanceToFragment * distanceToFragment
        );

        vec3 flashlightColor = vec3(1.0, 0.96, 0.84);
        lighting += surfaceColor *
                    flashlightColor *
                    diffuse *
                    intensity *
                    attenuation *
                    3.2;
    }

    FragColor = vec4(lighting, 1.0);
}
