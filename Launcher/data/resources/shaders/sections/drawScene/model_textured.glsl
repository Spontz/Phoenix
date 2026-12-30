#type vertex
#version 460 core

// Shows texture_diffuse1 without lighting.
layout (location = 0) in vec3 aPos;
layout (location = 2) in vec2 aUv;
layout (location = 5) in uvec4 aBoneID;
layout (location = 6) in vec4 aBoneWeight;

const int MAX_BONES = 100;
uniform mat4 MVP = mat4(1.0);
uniform mat4 gBones[MAX_BONES];

out vec2 vUv;

void main() {
    mat4 skin = mat4(1.0);
    if (dot(aBoneWeight, vec4(1.0)) > 0.0) {
        skin = gBones[aBoneID.x] * aBoneWeight.x + gBones[aBoneID.y] * aBoneWeight.y
             + gBones[aBoneID.z] * aBoneWeight.z + gBones[aBoneID.w] * aBoneWeight.w;
    }
    vUv = aUv;
    gl_Position = MVP * (skin * vec4(aPos, 1.0));
}


#type fragment
#version 460 core

in vec2 vUv;
out vec4 FragColor;

// Samplers cannot have GLSL defaults: imported materials bind it automatically; for
// primitives load an image from the Uniforms panel (a UV checker is shown until then).
uniform sampler2D texture_diffuse1;
uniform bool hasDiffuseTexture = false;

void main() {
    vec2 cell = floor(vUv * 8.0);
    vec4 checker = vec4(mix(vec3(0.25), vec3(0.75), mod(cell.x + cell.y, 2.0)), 1.0);
    FragColor = hasDiffuseTexture ? texture(texture_diffuse1, vUv) : checker;
}
