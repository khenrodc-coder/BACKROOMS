
#version 330 core

out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
in float SkinRegion;

uniform vec3 objectColor;
uniform int entitySkinMode;
uniform vec3 lightPos;

uniform vec3 viewPos;
uniform vec3 flashlightDirection;
uniform int flashlightEnabled;

uniform sampler2D environmentTexture;

uniform float roomLightIntensity;
uniform float fluorescentTime;
uniform int isEmissive;
uniform int surfaceType;

// ============================================================
// ATMOSPHERIC DISTANCE FOG
// ============================================================

uniform vec3 fogColor;
uniform float fogStart;
uniform float fogEnd;
uniform int fogEnabled;

// Local fluorescent light sources.
#define MAX_CEILING_LIGHTS 32

uniform int ceilingLightCount;
uniform vec3 ceilingLightPositions[MAX_CEILING_LIGHTS];
uniform int menuLightingActive;
uniform float menuCeilingLightFlicker[6];

// ============================================================
// PROCEDURAL ENVIRONMENT WEAR
// ============================================================

float hashNoise(vec2 p)
{
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);

    return fract(p.x * p.y);
}

float valueNoise(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);

    f = f * f * (3.0 - 2.0 * f);

    float a = hashNoise(i);
    float b = hashNoise(i + vec2(1.0, 0.0));
    float c = hashNoise(i + vec2(0.0, 1.0));
    float d = hashNoise(i + vec2(1.0, 1.0));

    return mix(
        mix(a, b, f.x),
        mix(c, d, f.x),
        f.y
    );
}

// Selects stable world-space coordinates for the surface.
// This avoids relying on UV repetition for the wear patterns.
vec2 getSurfaceCoordinates(vec3 worldPosition, vec3 normal)
{
    vec3 n = abs(normalize(normal));

    if (n.y > n.x && n.y > n.z)
    {
        return worldPosition.xz;
    }

    if (n.x > n.z)
    {
        return worldPosition.zy;
    }

    return worldPosition.xy;
}

vec3 applySurfaceWear(
    vec3 baseColor,
    vec3 worldPosition,
    vec3 normal)
{
    vec2 surfaceUV =
        getSurfaceCoordinates(worldPosition, normal);

    // --------------------------------------------------------
    // CARPET: irregular dirt and worn patches
    // --------------------------------------------------------

    if (surfaceType == 1)
    {
        float broadWear = valueNoise(
            surfaceUV * 0.75
        );

        float fineWear = valueNoise(
            surfaceUV * 3.8
        );

        float dirtMask = smoothstep(
            0.38,
            0.78,
            broadWear * 0.72 + fineWear * 0.28
        );

        vec3 dirtColor = vec3(
            0.48,
            0.39,
            0.27
        );

        baseColor = mix(
            baseColor,
            baseColor * dirtColor,
            dirtMask * 0.19
        );

        // Slightly uneven carpet aging.
        float aging = valueNoise(surfaceUV * 1.7);

        baseColor *= 0.94 + aging * 0.06;
    }

    // --------------------------------------------------------
    // WALLPAPER: grime and vertical water discoloration
    // --------------------------------------------------------

    else if (surfaceType == 2)
    {
        float grime = valueNoise(
            surfaceUV * 1.15
        );

        float fineGrime = valueNoise(
            surfaceUV * 4.2
        );

        float grimeMask = smoothstep(
            0.43,
            0.79,
            grime * 0.75 + fineGrime * 0.25
        );

        vec3 grimeColor = vec3(
            0.56,
            0.46,
            0.32
        );

        baseColor = mix(
            baseColor,
            baseColor * grimeColor,
            grimeMask * 0.14
        );

        // Long, irregular vertical discoloration.
        // The horizontal coordinate changes quickly while
        // the vertical coordinate changes slowly.
        float waterStains = valueNoise(
            vec2(
                surfaceUV.x * 2.8,
                surfaceUV.y * 0.22
            )
        );

        float stainMask = smoothstep(
            0.59,
            0.79,
            waterStains
        );

        vec3 stainColor = vec3(
            0.69,
            0.61,
            0.46
        );

        baseColor = mix(
            baseColor,
            baseColor * stainColor,
            stainMask * 0.15
        );
    }

    // --------------------------------------------------------
    // CEILING: subtle aging and discoloration
    // --------------------------------------------------------

    else if (surfaceType == 3)
    {
        float ceilingWear = valueNoise(
            surfaceUV * 0.85
        );

        float fineWear = valueNoise(
            surfaceUV * 3.0
        );

        float wearMask = smoothstep(
            0.42,
            0.80,
            ceilingWear * 0.75 + fineWear * 0.25
        );

        vec3 agedColor = vec3(
            0.72,
            0.69,
            0.61
        );

        baseColor = mix(
            baseColor,
            baseColor * agedColor,
            wearMask * 0.10
        );
    }

        // --------------------------------------------------------
    // SUPPORT COLUMNS: subtle aged concrete texture
    // --------------------------------------------------------

    else if (surfaceType == 4)
    {
        float concreteNoise = valueNoise(
            surfaceUV * 2.4
        );

        float fineConcrete = valueNoise(
            surfaceUV * 8.0
        );

        float mottling =
            concreteNoise * 0.72 +
            fineConcrete * 0.28;

        float concreteWear = smoothstep(
            0.35,
            0.82,
            mottling
        );

        vec3 concreteTone = vec3(
            0.78,
            0.76,
            0.71
        );

        baseColor = mix(
            baseColor,
            baseColor * concreteTone,
            concreteWear * 0.22
        );
    }

    return baseColor;
}

void main()
{
    vec3 texel =
        texture(environmentTexture, TexCoord).rgb;

    vec3 surfaceColor =
        texel * objectColor;

    if (entitySkinMode == 1)
    {
        const vec3 bodyColor = vec3(0.025, 0.025, 0.025);
        const vec3 dirtyWhite = vec3(0.72, 0.70, 0.64);

        vec3 regionColor = mix(
            bodyColor,
            dirtyWhite,
            clamp(SkinRegion, 0.0, 1.0)
        );

        // Retain subtle original texture detail.
        vec3 textureDetail = mix(
            vec3(1.0),
            texel,
            0.35
        );

        // Subtle procedural material detail for the Entity.
        float fabricFine = valueNoise(TexCoord * 150.0);
        float fabricBroad = valueNoise(TexCoord * 32.0);
        float skinMottle = valueNoise(TexCoord * 20.0);
        float skinFine = valueNoise(TexCoord * 85.0);

        float skinMask = clamp(SkinRegion, 0.0, 1.0);

        float bodyVariation =
            0.82 + fabricFine * 0.24 + fabricBroad * 0.12;

        float skinVariation =
            0.84 + skinMottle * 0.20 + skinFine * 0.08;

        float materialVariation = mix(
            bodyVariation,
            skinVariation,
            skinMask
        );

        surfaceColor =
            regionColor * textureDetail * materialVariation;
    }

    // Apply wear only to the designated environment materials.
    if (surfaceType != 0)
    {
        surfaceColor = applySurfaceWear(
            surfaceColor,
            FragPos,
            Normal
        );
    }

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

        float attenuation = 1.0 / (
            1.0 +
            0.12 * distanceToLight +
            0.055 * distanceToLight * distanceToLight
        );

        // Fluorescent light gradually fades into surrounding darkness.
        float rangeFade = 1.0 - smoothstep(
            4.5,
            9.5,
            distanceToLight
        );

        float lightPhase = dot(
            ceilingLightPositions[i].xz,
            vec2(1.73, 2.41)
        );

        float individualFlicker = 1.0;

        if (menuLightingActive == 1)
        {
            individualFlicker = menuCeilingLightFlicker[i];
        }
        else
        {
            // Preserve the existing gameplay flicker behavior.
            float lampSeed = floor(lightPhase * 17.0);

            float eventCycle = mod(
                fluorescentTime * (1.0 + fract(lampSeed * 0.137) * 0.35)
                    + lampSeed * 2.71,
                7.0 + fract(lampSeed * 0.071) * 3.0
            );

            if (eventCycle < 0.045)
                individualFlicker = 0.025;
            else if (eventCycle < 0.085)
                individualFlicker = 0.30;
            else if (eventCycle < 0.12)
                individualFlicker = 0.82;
            else if (eventCycle < 0.15)
                individualFlicker = 0.12;

            individualFlicker *=
                1.0 +
                sin(fluorescentTime * 21.0 + lightPhase) * 0.025;
        }
        float localIntensity =
            diffuse *
            attenuation *
            rangeFade *
            roomLightIntensity *
            individualFlicker *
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

        // Smooth flashlight beam with a soft outer edge.
float innerCutoff = cos(radians(12.5));
float outerCutoff = cos(radians(19.0));

float intensity = smoothstep(
    outerCutoff,
    innerCutoff,
    theta
);

// Brighter central hotspot.
float beamCore = smoothstep(
    cos(radians(10.0)),
    cos(radians(2.5)),
    theta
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
    (3.2 + beamCore * 0.7);
    }

    // ========================================================
// ATMOSPHERIC DISTANCE FOG
// ========================================================

if (fogEnabled == 1)
{
    float cameraDistance = length(viewPos - FragPos);

    float fogFactor = clamp(
        (cameraDistance - fogStart) /
        (fogEnd - fogStart),
        0.0,
        1.0
    );

    // Smooth the transition into the distant fog.
    fogFactor = fogFactor * fogFactor *
                (3.0 - 2.0 * fogFactor);

    lighting = mix(
        lighting,
        fogColor,
        fogFactor
    );
}

// ========================================================
// CINEMATIC BACKROOMS COLOR GRADING
// ========================================================

// Slightly increase cinematic contrast.
vec3 gradedColor =
    (lighting - vec3(0.18)) * 1.08 + vec3(0.18);

// Subtle aged-yellow environmental color.
gradedColor *= vec3(1.025, 1.0, 0.965);

// Preserve most original color while slightly
// reducing the overly clean appearance.
float luminance = dot(
    gradedColor,
    vec3(0.299, 0.587, 0.114)
);

gradedColor = mix(
    vec3(luminance),
    gradedColor,
    1.06
);

// Prevent invalid negative color values.
gradedColor = max(gradedColor, vec3(0.0));

FragColor = vec4(gradedColor, 1.0);
}
