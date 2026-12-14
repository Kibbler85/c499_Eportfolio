
#version 440 core

///////////////////////////////////////////////////////////////////////////////
// fragmentShader.glsl
// ===================
// Calculates the final color of each rendered fragment.
//
// Original CS-330 lighting shader
// CS-499 Lighting Enhancement, 2026
//
// Improvements:
// - Consistent global ambient illumination
// - Directional shading across the entire dungeon
// - Distance attenuation for positional lights
// - Controlled specular highlights
// - Preserved texture and object color support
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
// DATA FROM THE VERTEX SHADER
// ========================================

in vec3 fragmentPosition;
in vec3 fragmentVertexNormal;
in vec2 fragmentTextureCoordinate;


// Final fragment color.
out vec4 outFragmentColor;


// ========================================
// SHADER UNIFORMS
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
// GLOBAL DUNGEON LIGHTING
// ========================================

// Ambient light is applied once to every fragment.
//
// This ensures that room visibility does not depend
// on distance from the original scene's light source.
const float GLOBAL_AMBIENT = 0.48;


// A soft directional light illuminates the dungeon.
//
// Because its direction is constant, surfaces
// throughout the dungeon receive consistent shading.
const vec3 GLOBAL_LIGHT_DIRECTION =
    vec3(-0.40, 0.85, 0.35);


// Controls how strongly surfaces facing the
// directional light become brighter.
const float GLOBAL_DIFFUSE = 0.42;


// Positional lights are now subtle supplements
// rather than the main source of illumination.
const float LOCAL_LIGHT_STRENGTH = 0.14;


// ========================================
// POSITIONAL LIGHT CONTRIBUTION
// ========================================

vec3 CalculateLocalLight(
    LightSource light,
    vec3 normal,
    vec3 viewDirection)
{
    // Determine the direction from the fragment
    // toward the existing positional light.
    vec3 toLight =
        light.position - fragmentPosition;

    float distanceToLight = length(toLight);

    // Avoid division by zero.
    if (distanceToLight < 0.001)
    {
        distanceToLight = 0.001;
    }

    vec3 lightDirection =
        normalize(toLight);


    // ========================================
    // DISTANCE ATTENUATION
    // ========================================

    // Light influence decreases with distance.
    //
    // This prevents a light in the starting area
    // from affecting distant rooms excessively.
    float attenuation =
        1.0 /
        (
            1.0 +
            0.02 * distanceToLight +
            0.004 * distanceToLight * distanceToLight
        );


    // ========================================
    // DIFFUSE LIGHT
    // ========================================

    // A surface is illuminated more strongly when
    // it faces the positional light.
    float diffuseAmount = max(
        dot(normal, lightDirection),
        0.0
    );

    vec3 diffuse =
        light.diffuseColor *
        diffuseAmount *
        attenuation *
        LOCAL_LIGHT_STRENGTH;


    // ========================================
    // SPECULAR HIGHLIGHT
    // ========================================

    // Specular lighting creates a small highlight
    // on surfaces that reflect light toward the
    // camera.
    //
    // Keep this subtle so the dungeon does not
    // develop excessively shiny walls or floors.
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

    // Limit the highlight strength.
    float materialShininess =
        clamp(material.shininess / 32.0, 0.0, 1.0);

    vec3 specular =
        light.specularColor *
        material.specularColor *
        specularAmount *
        materialShininess *
        light.specularIntensity *
        attenuation *
        0.04;


    return diffuse + specular;
}


// ========================================
// MAIN FRAGMENT SHADER
// ========================================

void main()
{
    // ========================================
    // DETERMINE BASE OBJECT COLOR
    // ========================================

    // Preserve texture rendering when enabled.
    //
    // Otherwise, use the object's assigned color.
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
    // LIGHTING DISABLED
    // ========================================

    // Preserve the existing diagnostic option.
    //
    // When lighting is disabled, display the
    // unlit texture or object color.
    if (!bUseLighting)
    {
        outFragmentColor = baseColor;
        return;
    }


    // ========================================
    // SURFACE NORMAL
    // ========================================

    // The normal describes which direction
    // the surface is facing.
    vec3 normal =
        normalize(fragmentVertexNormal);


    // ========================================
    // VIEW DIRECTION
    // ========================================

    // Used to calculate specular reflections.
    vec3 viewDirection =
        normalize(viewPosition - fragmentPosition);


    // ========================================
    // GLOBAL AMBIENT LIGHT
    // ========================================

    // This lighting is independent of position.
    //
    // Every generated room begins with the same
    // baseline level of visibility.
    vec3 ambient =
        vec3(GLOBAL_AMBIENT);


    // ========================================
    // GLOBAL DIRECTIONAL LIGHT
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
    // COMBINE GLOBAL LIGHTING
    // ========================================

    vec3 totalLighting =
        ambient + directionalLight;


    // ========================================
    // ADD EXISTING POSITIONAL LIGHTS
    // ========================================

    // Local lights add subtle variation.
    //
    // They no longer provide the dungeon's
    // baseline ambient illumination.
    for (int i = 0; i < TOTAL_LIGHTS; ++i)
    {
        totalLighting += CalculateLocalLight(
            lightSources[i],
            normal,
            viewDirection
        );
    }


    // ========================================
    // CONTROL FINAL BRIGHTNESS
    // ========================================

    // Prevent accumulated light values from
    // becoming excessively bright.
    totalLighting = clamp(
        totalLighting,
        vec3(0.0),
        vec3(1.0)
    );


    // ========================================
    // FINAL OBJECT COLOR
    // ========================================

    // Apply lighting to the selected object
    // color or texture.
    //
    // Preserve the object's alpha value.
    outFragmentColor = vec4(
        baseColor.rgb * totalLighting,
        baseColor.a
    );
}
