
#version 440 core

///////////////////////////////////////////////////////////////////////////////
// fragmentShader.glsl
// ===================
// Dungeon Adventures - Alpha 0.2
//
// Original CS-330 lighting shader
// CS-499 lighting enhancement, 2026
//
// REVISION: Torch-based dungeon illumination
// STATUS: UNTESTED
//
// Features:
// - Low ambient illumination
// - Minimal directional fill lighting
// - Warm, distance-attenuated local lights
// - Up to four positional light sources
// - Bright, self-illuminated torch flames
// - Preserved texture, material, and alpha support
///////////////////////////////////////////////////////////////////////////////


// ========================================
// MATERIAL PROPERTIES
// ========================================

struct Material
{
    vec3 ambientColor;
    float ambientStrength;

    vec3 diffuseColor;
    vec3 specularColor;

    float shininess;
};


// ========================================
// LIGHT SOURCE PROPERTIES
// ========================================

struct LightSource
{
    vec3 position;

    vec3 ambientColor;
    vec3 diffuseColor;
    vec3 specularColor;

    float focalStrength;
    float specularIntensity;
};


#define TOTAL_LIGHTS 4


// ========================================
// DATA FROM VERTEX SHADER
// ========================================

in vec3 fragmentPosition;
in vec3 fragmentVertexNormal;
in vec2 fragmentTextureCoordinate;

out vec4 outFragmentColor;


// ========================================
// UNIFORMS
// ========================================

uniform bool bUseTexture = false;
uniform bool bUseLighting = false;

uniform vec4 objectColor = vec4(1.0);

uniform sampler2D objectTexture;

uniform vec3 viewPosition;

uniform vec2 UVscale = vec2(1.0, 1.0);

uniform LightSource lightSources[TOTAL_LIGHTS];

uniform Material material;


// ========================================
// DUNGEON LIGHTING SETTINGS
// ========================================

// Minimal global illumination allows players
// to navigate areas between the torches.

const float GLOBAL_AMBIENT = 0.16;


// Very subtle directional light preserves
// some detail on surfaces facing away
// from nearby light sources.

const float GLOBAL_DIFFUSE = 0.035;

const vec3 GLOBAL_LIGHT_DIRECTION =
    vec3(-0.40, 0.85, 0.35);


// Torch light is substantially stronger than
// in the previous shader.

const float TORCH_LIGHT_STRENGTH = 2.25;


// Keep the original scene light from
// overpowering the torch illumination.

const float PRIMARY_LIGHT_STRENGTH = 0.06;


// Light attenuation determines the radius
// of visible torch illumination.
//
// Increasing these values makes light
// fall off more quickly with distance.

const float ATTENUATION_LINEAR = 0.08;

const float ATTENUATION_QUADRATIC = 0.028;


// ========================================
// POSITIONAL LIGHT CONTRIBUTION
// ========================================

vec3 CalculateLocalLight(
    LightSource light,
    int lightIndex,
    vec3 normal,
    vec3 viewDirection)
{
    vec3 toLight =
        light.position - fragmentPosition;

    float distanceToLight =
        max(length(toLight), 0.001);

    vec3 lightDirection =
        toLight / distanceToLight;


    // ========================================
    // DISTANCE ATTENUATION
    // ========================================

    float attenuation =
        1.0 /
        (
            1.0 +
            ATTENUATION_LINEAR * distanceToLight +
            ATTENUATION_QUADRATIC *
            distanceToLight * distanceToLight
        );


    // ========================================
    // SURFACE DIFFUSE LIGHT
    // ========================================

    float diffuseAmount = max(
        dot(normal, lightDirection),
        0.0
    );


    // Light source zero retains a small
    // contribution from the original scene.
    //
    // Lights one through three supply
    // the primary torch illumination.

    float lightStrength =
        lightIndex == 0
        ? PRIMARY_LIGHT_STRENGTH
        : TORCH_LIGHT_STRENGTH;


    vec3 diffuse =
        light.diffuseColor *
        diffuseAmount *
        attenuation *
        lightStrength;


    // ========================================
    // SPECULAR HIGHLIGHTS
    // ========================================

    vec3 reflectedDirection = reflect(
        -lightDirection,
        normal
    );

    float specularAmount = pow(
        max(
            dot(viewDirection, reflectedDirection),
            0.0
        ),
        max(light.focalStrength, 1.0)
    );

    float materialShininess =
        clamp(
            material.shininess / 32.0,
            0.0,
            1.0
        );

    vec3 specular =
        light.specularColor *
        material.specularColor *
        specularAmount *
        materialShininess *
        light.specularIntensity *
        attenuation *
        0.12 *
        lightStrength;


    return diffuse + specular;
}


// ========================================
// MAIN FRAGMENT SHADER
// ========================================

void main()
{
    // ========================================
    // SELECT BASE COLOR
    // ========================================

    vec4 baseColor;

    if (bUseTexture)
    {
        baseColor = texture(
            objectTexture,
            fragmentTextureCoordinate * UVscale
        );
    }
    else
    {
        baseColor = objectColor;
    }


    // ========================================
    // UNLIT RENDERING
    // ========================================

    if (!bUseLighting)
    {
        outFragmentColor = baseColor;
        return;
    }


    // ========================================
    // SELF-ILLUMINATED TORCH FLAMES
    // ========================================

    // The torch flame material currently uses
    // an ambientStrength of 0.95.
    //
    // Other current dungeon materials use
    // substantially lower values.
    //
    // This allows flames to remain bright
    // without adding a new shader uniform.

    if (!bUseTexture &&
        material.ambientStrength >= 0.90)
    {
        outFragmentColor = vec4(
            baseColor.rgb,
            baseColor.a
        );

        return;
    }


    // ========================================
    // SURFACE NORMAL
    // ========================================

    vec3 normal =
        normalize(fragmentVertexNormal);


    // ========================================
    // VIEW DIRECTION
    // ========================================

    vec3 viewVector =
        viewPosition - fragmentPosition;

    float viewDistance =
        max(length(viewVector), 0.001);

    vec3 viewDirection =
        viewVector / viewDistance;


    // ========================================
    // LOW GLOBAL AMBIENT LIGHT
    // ========================================

    vec3 ambient =
        vec3(GLOBAL_AMBIENT);


    // ========================================
    // VERY SUBTLE DIRECTIONAL FILL
    // ========================================

    vec3 globalLightDirection =
        normalize(GLOBAL_LIGHT_DIRECTION);

    float directionalAmount = max(
        dot(normal, globalLightDirection),
        0.0
    );

    vec3 directionalLight =
        vec3(
            GLOBAL_DIFFUSE * directionalAmount
        );


    // ========================================
    // COMBINE BASE ILLUMINATION
    // ========================================

    vec3 totalLighting =
        ambient + directionalLight;


    // ========================================
    // ADD POSITIONAL LIGHTS
    // ========================================

    for (int i = 0; i < TOTAL_LIGHTS; ++i)
    {
        totalLighting += CalculateLocalLight(
            lightSources[i],
            i,
            normal,
            viewDirection
        );
    }


    // ========================================
    // FINAL LIGHT INTENSITY
    // ========================================

    totalLighting = clamp(
        totalLighting,
        vec3(0.0),
        vec3(1.0)
    );


    // ========================================
    // FINAL PIXEL COLOR
    // ========================================

    outFragmentColor = vec4(
        baseColor.rgb * totalLighting,
        baseColor.a
    );
}
