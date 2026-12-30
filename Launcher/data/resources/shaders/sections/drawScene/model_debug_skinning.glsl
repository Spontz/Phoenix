#type vertex
#version 460 core

// DEBUG: visualizes skinning data. Every bone gets a color; vertices blend the colors of the
// bones that move them. Play an animation to verify the deformation follows the colors.
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 5) in uvec4 aBoneID;
layout (location = 6) in vec4 aBoneWeight;

const int MAX_BONES = 100;
uniform mat4 MVP = mat4(1.0);
uniform mat4 model = mat4(1.0);
uniform mat4 gBones[MAX_BONES];
uniform int selectedBone = -1;  // -1 colors every bone; >= 0 shows that bone's weight heat map

out vec3 vColor;
out vec3 vNormal;

// Distinct, stable color per bone index (golden-ratio hue steps).
vec3 boneColor(uint bone) {
    float hue = fract(float(bone) * 0.618034);
    return clamp(abs(fract(hue + vec3(0.0, 2.0 / 3.0, 1.0 / 3.0)) * 6.0 - 3.0) - 1.0, 0.0, 1.0);
}

void main() {
    float totalWeight = dot(aBoneWeight, vec4(1.0));
    mat4 skin = mat4(1.0);
    vec3 color = vec3(0.45);  // gray: the vertex has no bone weights
    if (totalWeight > 0.0) {
        skin = mat4(0.0);
        vec3 blended = vec3(0.0);
        float selected = 0.0;
        for (int i = 0; i < 4; ++i) {
            skin += gBones[aBoneID[i]] * aBoneWeight[i];
            blended += boneColor(aBoneID[i]) * aBoneWeight[i];
            if (int(aBoneID[i]) == selectedBone) selected += aBoneWeight[i];
        }
        // Blue (0) to red (1) heat map when a single bone is inspected.
        color = selectedBone < 0 ? blended / totalWeight
                                 : mix(vec3(0.05, 0.1, 0.5), vec3(1.0, 0.2, 0.05), selected);
    }
    vColor = color;
    mat3 basis = mat3(model) * mat3(skin);
    // Cofactor matrix: correct normals with non-uniform scale; the sign handles mirrored ones
    vNormal = mat3(cross(basis[1], basis[2]), cross(basis[2], basis[0]), cross(basis[0], basis[1])) * aNormal
        * sign(determinant(basis));
    gl_Position = MVP * (skin * vec4(aPos, 1.0));
}


#type fragment
#version 460 core

in vec3 vColor;
in vec3 vNormal;
out vec4 FragColor;

void main() {
    // Simple headlight so the shape stays readable.
    float light = 0.45 + 0.55 * max(dot(normalize(vNormal), normalize(vec3(0.3, 0.6, 0.7))), 0.0);
    FragColor = vec4(vColor * light, 1.0);
}
