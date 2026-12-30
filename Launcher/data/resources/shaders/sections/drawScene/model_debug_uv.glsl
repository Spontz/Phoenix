#type vertex
#version 460 core

// DEBUG: texture coordinate inspection (works with primitives and skinned models).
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

// Checkerboard in UV space: stretched squares reveal distorted mappings. Red increases with U,
// green with V; the yellow grid marks every whole UV tile.
in vec2 vUv;
out vec4 FragColor;

uniform float checkerCount = 8.0;  // squares per UV unit
uniform bool showTileGrid = true;

void main() {
    vec2 cell = floor(vUv * max(checkerCount, 1.0));
    float checker = mod(cell.x + cell.y, 2.0);
    vec3 color = mix(vec3(0.25), vec3(0.85), checker) * vec3(fract(vUv.x) * 0.6 + 0.4, fract(vUv.y) * 0.6 + 0.4, 0.55);
    if (showTileGrid) {
        vec2 distanceToTile = abs(fract(vUv - 0.5) - 0.5) / max(fwidth(vUv), vec2(1e-6));
        color = mix(vec3(1.0, 0.85, 0.0), color, clamp(min(distanceToTile.x, distanceToTile.y) - 1.0, 0.0, 1.0));
    }
    FragColor = vec4(color, 1.0);
}
