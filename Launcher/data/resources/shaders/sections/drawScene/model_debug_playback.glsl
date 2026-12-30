#type vertex
#version 460 core

// DEBUG: checks the engine-supplied playback and viewport uniforms (t, tend, beatPhase, size).
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 5) in uvec4 aBoneID;
layout (location = 6) in vec4 aBoneWeight;

const int MAX_BONES = 100;
uniform mat4 MVP = mat4(1.0);
uniform mat4 model = mat4(1.0);
uniform mat4 gBones[MAX_BONES];
uniform float beatPhase = 0.0;   // musical beat phase [0, 1), 0 on each beat
uniform float beatPulse = 0.08;  // vertex "breathing" on every beat, in model units

out vec3 vNormal;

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
    float pulse = exp(-6.0 * beatPhase) * beatPulse;  // sharp at the beat, fading until the next one
    mat3 basis = mat3(model) * mat3(skin);
    // Cofactor matrix: correct normals with non-uniform scale; the sign handles mirrored ones
    vNormal = mat3(cross(basis[1], basis[2]), cross(basis[2], basis[0]), cross(basis[0], basis[1])) * aNormal
        * sign(determinant(basis));
    gl_Position = MVP * (skin * vec4(aPos + aNormal * pulse, 1.0));
}


#type fragment
#version 460 core

// Bottom bar: progress of t / tend. Second bar: beat phase. Right edge: seconds counter
// (one square per second, modulo 10). Press Play to see them move.
in vec3 vNormal;
out vec4 FragColor;

uniform float t = 0.0;
uniform float tend = 60.0;
uniform float beatPhase = 0.0;
uniform float vpWidth = 1.0;
uniform float vpHeight = 1.0;
uniform float aspectRatio = 1.0;

void main() {
    vec2 pixel = gl_FragCoord.xy;
    vec2 uv = pixel / vec2(max(vpWidth, 1.0), max(vpHeight, 1.0));

    // Object color changes hue with time and flashes on the beat.
    vec3 hue = 0.5 + 0.5 * cos(6.28318 * (t * 0.1 + vec3(0.0, 0.33, 0.67)));
    float light = 0.35 + 0.65 * max(dot(normalize(vNormal), normalize(vec3(0.4, 0.7, 0.6))), 0.0);
    vec3 color = hue * light + vec3(exp(-8.0 * beatPhase) * 0.4);

    // Screen-space HUD drawn over the model to verify the viewport uniforms.
    if (uv.y < 0.04) color = uv.x < t / max(tend, 1.0) ? vec3(0.1, 0.9, 0.4) : vec3(0.12);
    else if (uv.y < 0.08) color = uv.x < beatPhase ? vec3(1.0, 0.6, 0.1) : vec3(0.2);
    if (uv.x > 1.0 - 0.03 / max(aspectRatio, 0.1)) {
        int slot = int(uv.y * 10.0);
        color = slot <= int(mod(t, 10.0)) ? vec3(0.2, 0.6, 1.0) : vec3(0.1);
        if (fract(uv.y * 10.0) > 0.85) color = vec3(0.0);
    }
    FragColor = vec4(color, 1.0);
}
