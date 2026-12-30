#type vertex
#version 460 core

// model_mega_material for the instanced sections (drawSceneMatrixInstanced and
// drawSceneMatrixInstancedFolder). Those draw all copies in one call: each instance matrix
// already includes the copy transform and the mesh node, so there is no "model" or "MVP".
// The fragment stage is the same as the mega material.
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in vec3 aTangent;
layout (location = 4) in vec3 aBiTangent;
layout (location = 5) in uvec4 aBoneID;
layout (location = 6) in vec4 aBoneWeight;
layout (location = 7) in mat4 aInstanceMatrix;  // per instance, locations 7 to 10

const int MAX_BONES = 100;

uniform mat4 view = mat4(1.0);        // engine supplied
uniform mat4 projection = mat4(1.0);  // engine supplied
uniform mat4 gBones[MAX_BONES];       // skinning matrices, engine supplied per frame

out vec2 vUv;
out vec3 vNormal;
out vec3 vTangent;
out vec3 vBiTangent;
out vec3 vWorldPos;

// Blends up to four bone matrices. Static meshes have zero weights and keep the identity.
mat4 skinMatrix() {
    if (dot(aBoneWeight, vec4(1.0)) <= 0.0) {
        return mat4(1.0);
    }
    return gBones[aBoneID.x] * aBoneWeight.x + gBones[aBoneID.y] * aBoneWeight.y
         + gBones[aBoneID.z] * aBoneWeight.z + gBones[aBoneID.w] * aBoneWeight.w;
}

void main() {
    mat4 skin = skinMatrix();
    vec4 worldPosition = aInstanceMatrix * (skin * vec4(aPos, 1.0));
    mat3 basis = mat3(aInstanceMatrix) * mat3(skin);

    // Cofactor matrix: the correct normal transform for non-uniform scale, cheaper than
    // transpose(inverse()). The fragment stage normalizes, so its length does not matter.
    mat3 normalMatrix = mat3(cross(basis[1], basis[2]), cross(basis[2], basis[0]), cross(basis[0], basis[1]));
    normalMatrix *= sign(determinant(basis));  // mirrored (negative scale): keep normals outwards
    vNormal = normalMatrix * aNormal;
    vTangent = basis * aTangent;
    vBiTangent = basis * aBiTangent;
    vWorldPos = worldPosition.xyz;
    vUv = aTexCoords;
    gl_Position = projection * view * worldPosition;
}


#type fragment
#version 460 core

// Fragment stage: glTF metallic-roughness PBR or classic Blinn-Phong (picked per material),
// one key light plus an analytic "studio" environment so metals and clear coats have
// something to reflect without needing an environment map.
in vec2 vUv;
in vec3 vNormal;
in vec3 vTangent;
in vec3 vBiTangent;
in vec3 vWorldPos;
out vec4 FragColor;

// Material textures (Phoenix uniform names). Samplers cannot have GLSL defaults; the matching
// "has*" flag stays false until the engine binds one.
uniform sampler2D texture_diffuse1;
uniform sampler2D texture_metalness1;  // glTF packs metalness in the blue channel
uniform sampler2D texture_roughness1;  // glTF packs roughness in the green channel
uniform sampler2D texture_normal1;
uniform sampler2D texture_emissive1;
uniform sampler2D texture_specular1;
uniform sampler2D texture_height1;

// Presence flags, engine supplied per mesh.
uniform bool hasDiffuseTexture = false;
uniform bool hasPbrTextures = false;
uniform bool hasNormalMap = false;
uniform bool hasEmissiveTexture = false;
uniform bool hasSpecularMap = false;
uniform bool hasHeightMap = false;
uniform bool hasPbrWorkflow = false;

// Material constants, engine supplied per mesh.
uniform vec3 Mat_Kd = vec3(0.8);
uniform vec3 Mat_Ks = vec3(0.0);
uniform float Mat_KsStrenght = 0.0;
uniform float metallicFactor = 0.0;
uniform float roughnessFactor = 0.5;
uniform vec3 emissiveFactor = vec3(0.0);
uniform float transmissionFactor = 0.0;
uniform float materialOpacity = 1.0;

// Editable lighting controls.
uniform vec3 uCameraPos = vec3(0.0, 0.0, 4.0);
uniform vec3 lightPosition = vec3(3.0, 4.0, 5.0);
uniform bool directionalLight = true;  // treat lightPosition as a direction (works at any scale)
uniform vec3 lightColor = vec3(1.0, 0.96, 0.9);
uniform float lightIntensity = 3.4;
uniform float ambientStrength = 1.0;
uniform vec3 skyColor = vec3(0.55, 0.65, 0.85);
uniform vec3 groundColor = vec3(0.18, 0.16, 0.14);
uniform float exposure = 1.0;

const float kPi = 3.14159265359;

vec3 toLinear(vec3 srgb) {
    return pow(srgb, vec3(2.2));
}

// GGX normal distribution: how many microfacets are aligned with the half vector.
float distributionGGX(float nDotH, float roughness) {
    float a2 = roughness * roughness * roughness * roughness;
    float denom = nDotH * nDotH * (a2 - 1.0) + 1.0;
    return a2 / (kPi * denom * denom);
}

// Height-correlated Smith visibility approximation (includes the 1 / (4 NdotL NdotV) term).
float visibilitySmith(float nDotV, float nDotL, float roughness) {
    float a = roughness * roughness;
    float ggxV = nDotL * (nDotV * (1.0 - a) + a);
    float ggxL = nDotV * (nDotL * (1.0 - a) + a);
    return 0.5 / max(ggxV + ggxL, 1e-5);
}

vec3 fresnelSchlick(float cosTheta, vec3 f0) {
    float f = 1.0 - clamp(cosTheta, 0.0, 1.0);
    float f2 = f * f;
    return f0 + (1.0 - f0) * f2 * f2 * f;
}

// Procedural environment: sky/ground gradient, an overhead soft box and a horizontal light
// strip. Roughness blurs it, mimicking a prefiltered reflection probe.
vec3 environment(vec3 dir, float roughness) {
    float blur = 0.08 + roughness;
    vec3 color = mix(groundColor, skyColor, smoothstep(-blur, blur, dir.y));
    float softBox = smoothstep(0.85 - roughness * 0.6, 0.98, dir.y);
    float strip = smoothstep(blur * 0.8, 0.0, abs(dir.y - 0.22)) * smoothstep(-0.2, 0.6, dir.x + dir.z);
    return color + lightColor * (softBox * 1.2 + strip * 1.5 * (1.0 - roughness));
}

// Analytic split-sum BRDF for image based lighting (Karis, "PBR on mobile").
vec3 environmentBrdf(vec3 f0, float roughness, float nDotV) {
    const vec4 c0 = vec4(-1.0, -0.0275, -0.572, 0.022);
    const vec4 c1 = vec4(1.0, 0.0425, 1.04, -0.04);
    vec4 r = roughness * c0 + c1;
    float a004 = min(r.x * r.x, exp2(-9.28 * nDotV)) * r.x + r.y;
    vec2 ab = vec2(-1.04, 1.04) * a004 + r.zw;
    return f0 * ab.x + ab.y;
}

// Filmic curve (ACES fit) that keeps highlights from clipping harshly.
vec3 acesToneMap(vec3 x) {
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

// Normal mapping through the interpolated tangent basis, re-orthogonalized per pixel.
vec3 shadingNormal(vec3 geometricNormal) {
    if (hasNormalMap) {
        vec3 tangent = vTangent - geometricNormal * dot(vTangent, geometricNormal);
        if (dot(tangent, tangent) < 1e-10) {
            return geometricNormal;
        }
        tangent = normalize(tangent);
        float handedness = dot(cross(geometricNormal, tangent), vBiTangent) < 0.0 ? -1.0 : 1.0;
        mat3 tbn = mat3(tangent, cross(geometricNormal, tangent) * handedness, geometricNormal);
        return normalize(tbn * (texture(texture_normal1, vUv).rgb * 2.0 - 1.0));
    }
    if (hasHeightMap) {
        float height = texture(texture_height1, vUv).r;
        return normalize(geometricNormal + vec3(dFdx(height), dFdy(height), 0.0) * 0.5);
    }
    return geometricNormal;
}

void main() {
    vec3 viewDir = normalize(uCameraPos - vWorldPos);
    vec3 geometricNormal = normalize(vNormal);
    if (dot(geometricNormal, viewDir) < -0.2) {
        geometricNormal = -geometricNormal;  // two-sided surfaces such as glass or thin trim
    }
    vec3 normal = shadingNormal(geometricNormal);
    vec3 lightDir = normalize(directionalLight ? lightPosition : lightPosition - vWorldPos);
    vec3 halfway = normalize(viewDir + lightDir);
    float nDotL = max(dot(normal, lightDir), 0.0);
    float nDotV = max(dot(normal, viewDir), 1e-4);

    vec3 color;
    if (hasPbrWorkflow) {
        vec3 albedo = hasDiffuseTexture ? toLinear(texture(texture_diffuse1, vUv).rgb) : Mat_Kd;
        float metallic = hasPbrTextures ? texture(texture_metalness1, vUv).b : metallicFactor;
        float roughness = hasPbrTextures ? texture(texture_roughness1, vUv).g : roughnessFactor;
        roughness = clamp(roughness, 0.045, 1.0);
        vec3 f0 = mix(vec3(0.04), albedo, metallic);
        vec3 diffuseColor = albedo * (1.0 - metallic);

        // Key light.
        float nDotH = max(dot(normal, halfway), 0.0);
        vec3 fresnel = fresnelSchlick(dot(halfway, viewDir), f0);
        vec3 specular = distributionGGX(nDotH, roughness) * visibilitySmith(nDotV, nDotL, roughness) * fresnel;
        color = ((1.0 - fresnel) * diffuseColor / kPi + specular) * lightColor * lightIntensity * nDotL;

        // Environment light: diffuse irradiance plus glossy reflection.
        vec3 irradiance = environment(normal, 1.0) * 0.6;
        vec3 reflection = environment(reflect(-viewDir, normal), roughness);
        color += (diffuseColor * irradiance + reflection * environmentBrdf(f0, roughness, nDotV)) * ambientStrength;
        color = pow(acesToneMap(color * exposure), vec3(1.0 / 2.2));
    } else {
        // Classic Ka/Kd/Ks materials (OBJ, FBX, DAE) keep Phoenix's Blinn-Phong look. Ka is not
        // added: exporters often write 1.0, which would wash the model out to white.
        vec3 albedo = hasDiffuseTexture ? texture(texture_diffuse1, vUv).rgb : Mat_Kd;
        vec3 specularColor = hasSpecularMap ? texture(texture_specular1, vUv).rgb * Mat_Ks : Mat_Ks;
        float specular = (Mat_KsStrenght > 0.0 && nDotL > 0.0)
            ? pow(max(dot(normal, halfway), 0.0), max(Mat_KsStrenght, 1.0))
            : 0.0;
        vec3 fill = albedo * mix(groundColor, skyColor, normal.y * 0.5 + 0.5) * 0.55;
        color = fill * ambientStrength + (albedo * nDotL + specularColor * specular) * lightColor;
        color *= exposure;
    }

    // Emission is authored in display space, so it is added after tone mapping to keep its hue.
    color += hasEmissiveTexture ? texture(texture_emissive1, vUv).rgb * emissiveFactor : emissiveFactor;

    // Glass gets more opaque (reflective) at grazing angles.
    float alpha = min(materialOpacity, 1.0 - transmissionFactor);
    if (alpha < 0.999) {
        alpha = mix(alpha, 1.0, fresnelSchlick(nDotV, vec3(0.04)).r);
    }
    FragColor = vec4(color, alpha);
}
