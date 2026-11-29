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

uniform float roomLightIntensity;
uniform int isEmissive;

// Local fluorescent light sources.
#define MAX_CEILING_LIGHTS 32

uniform int ceilingLightCount;
uniform vec3 ceilingLightPositions[MAX_CEILING_LIGHTS];

void main()
{
    vec3 texel = texture(environmentTexture, TexCoord).rgb;
    vec3 surfaceColor = texel * objectColor;

    // Fluorescent ceiling panels are emissive.
    if (isEmissive == 1)
    {
        vec3 glowColor = vec3(1.0, 0.96, 0.82);

        FragColor = vec4(
            surfaceColor * glowColor *
            (0.85 + roomLightIntensity * 0.65),
            1.0
        );

        return;
    }

    vec3 normal = normalize(Normal);

    // Existing general room illumination.
    vec3 roomLightDirection =
        normalize(lightPos - FragPos);

    float roomDiffuse = max(
        dot(normal, roomLightDirection),
        0.0
    );

    vec3 lighting =
        surfaceColor *
        (0.48 + roomDiffuse * 0.22) *
        roomLightIntensity;

    // ========================================================
    // LOCAL FLUORESCENT LIGHT SPILL
    // ========================================================

    vec3 fluorescentColor = vec3(1.0, 0.91, 0.70);

    for (int i = 0; i < ceilingLightCount; i++)
    {
        vec3 toLight =
            ceilingLightPositions[i] - FragPos;

        float distanceToLight = length(toLight);

        vec3 lightDirection = normalize(toLight);

        float diffuse = max(
            dot(normal, lightDirection),
            0.0
        );

        // Light gradually loses strength with distance.
        float attenuation = 1.0 / (
            1.0 +
            0.12 * distanceToLight +
            0.055 * distanceToLight * distanceToLight
        );

        // Fade the light out smoothly beyond its range.
        float rangeFade = 1.0 - smoothstep(
            5.0,
            11.0,
            distanceToLight
        );

        float localIntensity =
            diffuse *
            attenuation *
            rangeFade *
            roomLightIntensity *
            3.0;

        lighting +=
            surfaceColor *
            fluorescentColor *
            localIntensity;
    }

    // ========================================================
    // PLAYER FLASHLIGHT
    // ========================================================

    if (flashlightEnabled == 1)
    {
        vec3 lightDirection =
            normalize(viewPos - FragPos);

        vec3 fragmentDirection =
            normalize(FragPos - viewPos);

        float theta = dot(
            fragmentDirection,
            normalize(flashlightDirection)
        );

        float innerCutoff = cos(radians(12.5));
        float outerCutoff = cos(radians(19.0));

        float intensity = clamp(
            (theta - outerCutoff) /
            (innerCutoff - outerCutoff),
            0.0,
            1.0
        );

        float diffuse = max(
            dot(normal, lightDirection),
            0.0
        );

        float distanceToFragment =
            length(viewPos - FragPos);

        float flashlightAttenuation = 1.0 / (
            1.0 +
            0.075 * distanceToFragment +
            0.018 * distanceToFragment *
            distanceToFragment
        );

        vec3 flashlightColor =
            vec3(1.0, 0.96, 0.84);

        lighting +=
            surfaceColor *
            flashlightColor *
            diffuse *
            intensity *
            flashlightAttenuation *
            3.2;
    }

    FragColor = vec4(lighting, 1.0);
}
