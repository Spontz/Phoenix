#type vertex
#version 460 core

// DEBUG: shows one material texture slot at a time on the model.
layout (location = 0) in vec3 aPos;
layout (location = 2) in vec2 aTexCoords;
layout (location = 5) in uvec4 aBoneID;
layout (location = 6) in vec4 aBoneWeight;

const int MAX_BONES = 100;
uniform mat4 MVP = mat4(1.0);
uniform mat4 gBones[MAX_BONES];

out vec2 vUv;

// Blends up to four bone matrices; static meshes keep the identity.
mat4 skinMatrix() {
    if (dot(aBoneWeight, vec4(1.0)) <= 0.0) {
        return mat4(1.0);
    }
    return gBones[aBoneID.x] * aBoneWeight.x + gBones[aBoneID.y] * aBoneWeight.y
         + gBones[aBoneID.z] * aBoneWeight.z + gBones[aBoneID.w] * aBoneWeight.w;
}

void main() {
    vUv = aTexCoords;
    gl_Position = MVP * (skinMatrix() * vec4(aPos, 1.0));
}


#type fragment
#version 460 core

// A magenta checkerboard means the material has no texture in the selected channel; the
// material's constant value is shown instead where one exists.
in vec2 vUv;
out vec4 FragColor;

uniform int channel = 0;  // 0 diffuse, 1 normal, 2 metallic, 3 roughness, 4 emissive, 5 specular, 6 height

uniform sampler2D texture_diffuse1;
uniform sampler2D texture_normal1;
uniform sampler2D texture_metalness1;
uniform sampler2D texture_roughness1;
uniform sampler2D texture_emissive1;
uniform sampler2D texture_specular1;
uniform sampler2D texture_height1;
uniform bool hasDiffuseTexture = false;
uniform bool hasNormalMap = false;
uniform bool hasPbrTextures = false;
uniform bool hasEmissiveTexture = false;
uniform bool hasSpecularMap = false;
uniform bool hasHeightMap = false;
uniform vec3 Mat_Kd = vec3(0.8);
uniform float metallicFactor = 0.0;
uniform float roughnessFactor = 0.5;
uniform vec3 emissiveFactor = vec3(0.0);

vec3 missing(vec3 constant) {
    float checker = mod(floor(gl_FragCoord.x / 8.0) + floor(gl_FragCoord.y / 8.0), 2.0);
    return mix(constant, vec3(1.0, 0.0, 1.0), checker * 0.5);
}

void main() {
    vec3 color;
    if (channel == 1) {
        color = hasNormalMap ? texture(texture_normal1, vUv).rgb : missing(vec3(0.5, 0.5, 1.0));
    } else if (channel == 2) {
        color = hasPbrTextures ? vec3(texture(texture_metalness1, vUv).b) : missing(vec3(metallicFactor));
    } else if (channel == 3) {
        color = hasPbrTextures ? vec3(texture(texture_roughness1, vUv).g) : missing(vec3(roughnessFactor));
    } else if (channel == 4) {
        color = hasEmissiveTexture ? texture(texture_emissive1, vUv).rgb : missing(emissiveFactor);
    } else if (channel == 5) {
        color = hasSpecularMap ? texture(texture_specular1, vUv).rgb : missing(vec3(0.0));
    } else if (channel == 6) {
        color = hasHeightMap ? vec3(texture(texture_height1, vUv).r) : missing(vec3(0.5));
    } else {
        color = hasDiffuseTexture ? texture(texture_diffuse1, vUv).rgb
                                  : missing(pow(Mat_Kd, vec3(1.0 / 2.2)));
    }
    FragColor = vec4(color, 1.0);
}
