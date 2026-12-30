#type vertex
#version 460 core

// Animated noise distortion: the surface is displaced by 3D fractal noise (in rest space, so it
// follows skinning) and dissolved into irregular holes in the fragment stage.
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in vec3 aTangent;
layout (location = 4) in vec3 aBiTangent;
layout (location = 5) in uvec4 aBoneID;
layout (location = 6) in vec4 aBoneWeight;

const int MAX_BONES = 100;
uniform mat4 MVP = mat4(1.0);
uniform mat4 model = mat4(1.0);
uniform mat4 gBones[MAX_BONES];
uniform float t = 0.0;                      // playback seconds, engine supplied
uniform float noiseScale = 2.5;             // spatial frequency (lower for large models)
uniform float noiseSpeed = 0.4;
uniform vec3 noiseOffset = vec3(0.0);
uniform float distortionAmplitude = 0.12;   // displacement in model units, 0 disables it

out vec2 vUv;
out vec3 vNormal;
out vec3 vTangent;
out vec3 vBiTangent;
out vec3 vWorldPos;
out vec3 vNoisePos;

// Cheap hash without trigonometry, stable across GPUs.
float hash(vec3 point) {
    point = fract(point * 0.1031);
    point += dot(point, point.yzx + 33.33);
    return fract((point.x + point.y) * point.z);
}

// Trilinear value noise with smooth interpolation.
float noise(vec3 point) {
    vec3 cell = floor(point);
    vec3 blend = fract(point);
    blend = blend * blend * (3.0 - 2.0 * blend);
    return mix(
        mix(mix(hash(cell), hash(cell + vec3(1, 0, 0)), blend.x),
            mix(hash(cell + vec3(0, 1, 0)), hash(cell + vec3(1, 1, 0)), blend.x), blend.y),
        mix(mix(hash(cell + vec3(0, 0, 1)), hash(cell + vec3(1, 0, 1)), blend.x),
            mix(hash(cell + vec3(0, 1, 1)), hash(cell + vec3(1)), blend.x), blend.y), blend.z);
}

// Four octaves of noise normalized to [0, 1].
float fractalNoise(vec3 point) {
    float value = 0.0;
    float weight = 0.5;
    for (int octave = 0; octave < 4; ++octave) {
        value += weight * noise(point);
        point = point * 2.03 + vec3(17.1, 9.2, 13.7);
        weight *= 0.5;
    }
    return value / 0.9375;
}

// Signed offset along the normal for a rest-space position.
float displacement(vec3 position) {
    vec3 drift = vec3(0.31, 0.23, 0.17) * t * noiseSpeed;
    return (2.0 * fractalNoise(position * max(noiseScale, 0.001) + noiseOffset + drift) - 1.0)
         * distortionAmplitude;
}

void main() {
    // Build an orthonormal tangent frame (some meshes have no tangents).
    vec3 normal = normalize(aNormal);
    vec3 helper = abs(normal.y) < 0.99 ? vec3(0, 1, 0) : vec3(1, 0, 0);
    vec3 tangent = dot(aTangent, aTangent) > 1e-6 ? aTangent : cross(helper, normal);
    tangent = normalize(tangent - normal * dot(tangent, normal));
    vec3 bitangent = cross(normal, tangent);
    float handedness = dot(bitangent, aBiTangent) < 0.0 ? -1.0 : 1.0;

    vec3 deformedTangent = tangent;
    vec3 deformedBitangent = bitangent;
    vec3 deformedNormal = normal;
    float height = 0.0;
    if (distortionAmplitude != 0.0) {
        // Finite differences of the displacement so lighting follows the deformed surface.
        height = displacement(aPos);
        float stepSize = 0.01 / max(noiseScale, 0.001);
        deformedTangent += normal * (displacement(aPos + tangent * stepSize) - height) / stepSize;
        deformedBitangent += normal * (displacement(aPos + bitangent * stepSize) - height) / stepSize;
        deformedNormal = normalize(cross(deformedTangent, deformedBitangent));
    }

    mat4 skin = mat4(1.0);
    if (dot(aBoneWeight, vec4(1.0)) > 0.0) {
        skin = gBones[aBoneID.x] * aBoneWeight.x + gBones[aBoneID.y] * aBoneWeight.y
             + gBones[aBoneID.z] * aBoneWeight.z + gBones[aBoneID.w] * aBoneWeight.w;
    }
    vec4 position = skin * vec4(aPos + normal * height, 1.0);
    mat3 basis = mat3(model) * mat3(skin);
    // Cofactor matrix: correct for non-uniform scale and cheaper than transpose(inverse()).
    vNormal = mat3(cross(basis[1], basis[2]), cross(basis[2], basis[0]), cross(basis[0], basis[1]))
            * deformedNormal * sign(determinant(basis));  // sign keeps mirrored models lit
    vTangent = basis * deformedTangent;
    vBiTangent = basis * deformedBitangent * handedness;
    vWorldPos = vec3(model * position);
    vNoisePos = aPos;
    vUv = aTexCoords;
    gl_Position = MVP * position;
}

#type fragment
#version 460 core

in vec2 vUv;
in vec3 vNormal;
in vec3 vTangent;
in vec3 vBiTangent;
in vec3 vWorldPos;
in vec3 vNoisePos;
out vec4 FragColor;

uniform float t = 0.0;
uniform float noiseScale = 2.5;
uniform float noiseSpeed = 0.4;
uniform vec3 noiseOffset = vec3(0.0);
uniform float dissolveAmount = 0.4;    // 0 keeps everything, 1 removes the whole surface
uniform float edgeWidth = 0.035;       // glowing border of the holes
uniform vec3 edgeColor = vec3(0.85, 0.92, 1.0);
uniform float edgeStrength = 0.5;
uniform float uvDistortion = 0.025;    // warps every material map

uniform sampler2D texture_diffuse1;
uniform sampler2D texture_normal1;
uniform sampler2D texture_height1;
uniform sampler2D texture_metalness1;
uniform sampler2D texture_roughness1;
uniform sampler2D texture_specular1;
uniform sampler2D texture_emissive1;
uniform bool hasDiffuseTexture = false;
uniform bool hasNormalMap = false;
uniform bool hasHeightMap = false;
uniform bool hasPbrTextures = false;
uniform bool hasPbrWorkflow = false;
uniform bool hasSpecularMap = false;
uniform bool hasEmissiveTexture = false;
uniform vec3 Mat_Kd = vec3(0.8);
uniform vec3 Mat_Ks = vec3(0.0);
uniform float Mat_KsStrenght = 0.0;
uniform float metallicFactor = 0.0;
uniform float roughnessFactor = 0.5;
uniform vec3 emissiveFactor = vec3(0.0);
uniform float materialOpacity = 1.0;
uniform float transmissionFactor = 0.0;
uniform vec3 lightPosition = vec3(3.0, 4.0, 5.0);
uniform bool directionalLight = true;  // treat lightPosition as a direction
uniform vec3 lightColor = vec3(1.0, 0.96, 0.9);
uniform vec3 uCameraPos = vec3(0.0, 0.0, 4.0);
uniform float ambientStrength = 1.0;

const float PI = 3.14159265359;

// The same rest-space noise as the vertex stage, so erosion does not depend on tessellation.
float hash(vec3 point) {
    point = fract(point * 0.1031);
    point += dot(point, point.yzx + 33.33);
    return fract((point.x + point.y) * point.z);
}

float noise(vec3 point) {
    vec3 cell = floor(point);
    vec3 blend = fract(point);
    blend = blend * blend * (3.0 - 2.0 * blend);
    return mix(
        mix(mix(hash(cell), hash(cell + vec3(1, 0, 0)), blend.x),
            mix(hash(cell + vec3(0, 1, 0)), hash(cell + vec3(1, 1, 0)), blend.x), blend.y),
        mix(mix(hash(cell + vec3(0, 0, 1)), hash(cell + vec3(1, 0, 1)), blend.x),
            mix(hash(cell + vec3(0, 1, 1)), hash(cell + vec3(1)), blend.x), blend.y), blend.z);
}

float fractalNoise(vec3 point) {
    float value = 0.0;
    float weight = 0.5;
    for (int octave = 0; octave < 4; ++octave) {
        value += weight * noise(point);
        point = point * 2.03 + vec3(17.1, 9.2, 13.7);
        weight *= 0.5;
    }
    return value / 0.9375;
}

void main() {
    // Dissolve first: discarded fragments skip all texture and lighting work.
    vec3 drift = vec3(0.31, 0.23, 0.17) * t * noiseSpeed;
    vec3 noisePoint = vNoisePos * max(noiseScale, 0.001) + noiseOffset + drift;
    float field = fractalNoise(noisePoint);
    float threshold = clamp(dissolveAmount, 0.0, 1.0);
    if (threshold >= 1.0 || (threshold > 0.0 && field < threshold)) discard;

    vec2 uv = vUv;
    if (uvDistortion != 0.0) {
        uv += (vec2(field, fractalNoise(noisePoint + vec3(5.2, 1.3, 7.1))) - 0.5) * uvDistortion;
    }

    // Tangent space normal mapping (or a cheap height slope).
    vec3 normal = normalize(vNormal);
    vec3 viewDirection = normalize(uCameraPos - vWorldPos);
    if (dot(normal, viewDirection) < -0.2) {
        normal = -normal;  // the inside seen through the holes
    }
    if (hasNormalMap) {
        vec3 tangent = normalize(vTangent - normal * dot(vTangent, normal));
        float handedness = dot(cross(normal, tangent), vBiTangent) < 0.0 ? -1.0 : 1.0;
        mat3 tbn = mat3(tangent, cross(normal, tangent) * handedness, normal);
        normal = normalize(tbn * (texture(texture_normal1, uv).rgb * 2.0 - 1.0));
    } else if (hasHeightMap) {
        float height = texture(texture_height1, uv).r;
        normal = normalize(normal + vec3(dFdx(height), dFdy(height), 0.0) * 0.5);
    }

    vec3 lightDirection = normalize(directionalLight ? lightPosition : lightPosition - vWorldPos);
    vec3 halfway = normalize(viewDirection + lightDirection);
    float nDotL = max(dot(normal, lightDirection), 0.0);
    vec3 color;
    if (hasPbrWorkflow) {
        // Cook-Torrance (glTF metallic-roughness), with sRGB textures converted to linear.
        vec3 albedo = hasDiffuseTexture ? pow(texture(texture_diffuse1, uv).rgb, vec3(2.2)) : Mat_Kd;
        float metallic = clamp(hasPbrTextures ? texture(texture_metalness1, uv).b : metallicFactor, 0.0, 1.0);
        float roughness = clamp(hasPbrTextures ? texture(texture_roughness1, uv).g : roughnessFactor, 0.05, 1.0);
        float nDotV = max(dot(normal, viewDirection), 0.0001);
        float nDotH = max(dot(normal, halfway), 0.0);
        float a2 = roughness * roughness * roughness * roughness;
        float denominator = nDotH * nDotH * (a2 - 1.0) + 1.0;
        float distribution = a2 / (PI * denominator * denominator);
        float k = (roughness + 1.0) * (roughness + 1.0) / 8.0;
        float geometry = nDotV / (nDotV * (1.0 - k) + k)
                       * nDotL / max(nDotL * (1.0 - k) + k, 0.0001);
        vec3 f0 = mix(vec3(0.04), albedo, metallic);
        vec3 fresnel = f0 + (1.0 - f0) * pow(1.0 - max(dot(halfway, viewDirection), 0.0), 5.0);
        vec3 specular = distribution * geometry * fresnel / (4.0 * nDotV * nDotL + 0.0001);
        vec3 diffuse = (1.0 - fresnel) * (1.0 - metallic) * albedo / PI;
        color = (diffuse + specular) * lightColor * nDotL * 3.0 + albedo * 0.12 * ambientStrength;
        color = pow(color / (color + vec3(1.0)), vec3(1.0 / 2.2));
    } else {
        vec3 albedo = hasDiffuseTexture ? texture(texture_diffuse1, uv).rgb : Mat_Kd;
        vec3 specularColor = hasSpecularMap ? texture(texture_specular1, uv).rgb * Mat_Ks : Mat_Ks;
        float specular = Mat_KsStrenght > 0.0 && nDotL > 0.0
            ? pow(max(dot(normal, halfway), 0.0), max(Mat_KsStrenght, 1.0)) : 0.0;
        color = albedo * 0.12 * max(ambientStrength, 0.0)
              + (albedo * nDotL + specularColor * specular) * lightColor;
    }
    color += hasEmissiveTexture ? texture(texture_emissive1, uv).rgb * emissiveFactor : emissiveFactor;

    // Glowing border around the holes.
    float edge = threshold > 0.0 && edgeWidth > 0.0
        ? 1.0 - smoothstep(threshold, threshold + max(edgeWidth, 0.0001), field) : 0.0;
    color = mix(color, edgeColor, clamp(edge * edgeStrength, 0.0, 1.0));
    FragColor = vec4(color, min(materialOpacity, 1.0 - transmissionFactor));
}
