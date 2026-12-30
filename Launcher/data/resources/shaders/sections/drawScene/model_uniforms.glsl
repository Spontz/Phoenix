#type vertex
#version 460 core

// Template showing how user uniforms reach the Uniforms panel.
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

uniform float intensity = 1.0;                       // brightness multiplier
uniform vec4 tint = vec4(0.35, 0.75, 1.0, 1.0);      // edited with a color picker
uniform float gradientAmount = 0.5;                  // 0 = flat color, 1 = full UV gradient

void main() {
    float gradient = mix(1.0, vUv.y, clamp(gradientAmount, 0.0, 1.0));
    FragColor = vec4(tint.rgb * intensity * gradient, tint.a);
}
