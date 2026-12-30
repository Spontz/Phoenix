#type vertex
#version 460 core

// Geometry check: if this renders but another shader does not, the problem is in shading.
layout (location = 0) in vec3 aPos;
layout (location = 5) in uvec4 aBoneID;
layout (location = 6) in vec4 aBoneWeight;

const int MAX_BONES = 100;
uniform mat4 MVP = mat4(1.0);
uniform mat4 gBones[MAX_BONES];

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

void main() {
    FragColor = vec4(1.0);
}
