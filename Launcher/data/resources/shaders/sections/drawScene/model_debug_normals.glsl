#type vertex
#version 460 core

// DEBUG: visualizes the surface basis used for lighting (world space), with skinning applied.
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

out vec2 vUv;
out vec3 vNormal;
out vec3 vTangent;
out vec3 vBiTangent;

// Blends up to four bone matrices; static meshes keep the identity.
mat4 skinMatrix() {
    if (dot(aBoneWeight, vec4(1.0)) <= 0.0) {
        return mat4(1.0);
    }
    return gBones[aBoneID.x] * aBoneWeight.x + gBones[aBoneID.y] * aBoneWeight.y
         + gBones[aBoneID.z] * aBoneWeight.z + gBones[aBoneID.w] * aBoneWeight.w;
}

void main() {
    mat4 skin = skinMatrix();
    mat3 basis = mat3(model) * mat3(skin);
    // Same normal transform as the mega material (cofactor matrix)
    vNormal = mat3(cross(basis[1], basis[2]), cross(basis[2], basis[0]), cross(basis[0], basis[1])) * aNormal
        * sign(determinant(basis));  // keeps normals outwards on mirrored (negative) scales
    vTangent = basis * aTangent;
    vBiTangent = basis * aBiTangent;
    vUv = aTexCoords;
    gl_Position = MVP * (skin * vec4(aPos, 1.0));
}


#type fragment
#version 460 core

// Colors encode directions: X = red, Y = green, Z = blue (0.5 gray means 0).
in vec2 vUv;
in vec3 vNormal;
in vec3 vTangent;
in vec3 vBiTangent;
out vec4 FragColor;

uniform int mode = 0;  // 0 vertex normal, 1 normal-mapped, 2 tangent, 3 bitangent, 4 front/back faces
uniform sampler2D texture_normal1;
uniform bool hasNormalMap = false;

void main() {
    vec3 normal = normalize(vNormal);
    vec3 direction = normal;
    if (mode == 1 && hasNormalMap) {
        vec3 tangent = normalize(vTangent - normal * dot(vTangent, normal));
        float handedness = dot(cross(normal, tangent), vBiTangent) < 0.0 ? -1.0 : 1.0;
        mat3 tbn = mat3(tangent, cross(normal, tangent) * handedness, normal);
        direction = normalize(tbn * (texture(texture_normal1, vUv).rgb * 2.0 - 1.0));
    } else if (mode == 2) {
        direction = normalize(vTangent);
    } else if (mode == 3) {
        direction = normalize(vBiTangent);
    } else if (mode == 4) {
        FragColor = gl_FrontFacing ? vec4(0.1, 0.8, 0.3, 1.0) : vec4(0.9, 0.15, 0.2, 1.0);
        return;
    }
    FragColor = vec4(direction * 0.5 + 0.5, 1.0);
}
