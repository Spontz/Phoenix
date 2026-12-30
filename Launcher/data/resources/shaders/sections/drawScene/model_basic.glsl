#type vertex
#version 460 core

// Smallest possible material shader: transform the vertex (with skinning, so animated models
// work) and paint it with one color.
layout (location = 0) in vec3 aPos;
layout (location = 5) in uvec4 aBoneID;
layout (location = 6) in vec4 aBoneWeight;

const int MAX_BONES = 100;
uniform mat4 MVP = mat4(1.0);    // projection * view * model, engine supplied
uniform mat4 gBones[MAX_BONES];  // skinning matrices, engine supplied

void main() {
    mat4 skin = mat4(1.0);
    if (dot(aBoneWeight, vec4(1.0)) > 0.0) {
        skin = gBones[aBoneID.x] * aBoneWeight.x + gBones[aBoneID.y] * aBoneWeight.y
             + gBones[aBoneID.z] * aBoneWeight.z + gBones[aBoneID.w] * aBoneWeight.w;
    }
    gl_Position = MVP * (skin * vec4(aPos, 1.0));
}


#type fragment
#version 460 core

out vec4 FragColor;

uniform vec3 color = vec3(0.95, 0.55, 0.2);  // editable in the Uniforms panel

void main() {
    FragColor = vec4(color, 1.0);
}
