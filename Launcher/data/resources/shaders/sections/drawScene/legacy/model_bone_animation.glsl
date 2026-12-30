#type vertex
#version 460 core

// Phoenix-style vertex layout for imported (Assimp) skinned meshes.
// Attribute names/order match Phoenix's Mesh::setupMesh vertex buffer layout.
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in vec3 aTangent;
layout (location = 4) in vec3 aBiTangent;
layout (location = 5) in uvec4 aBoneID;
layout (location = 6) in vec4 aBoneWeight;

const int MAX_BONES = 100;

uniform mat4 MVP = mat4(1.0);    // engine supplied
uniform mat4 model = mat4(1.0);  // engine supplied
// Phoenix uploads bone transforms to a uniform named "gBones" (see Model::Draw).
uniform mat4 gBones[MAX_BONES];

out vec2 vUv;
out vec3 vNormal;

// Blends up to four bone matrices; meshes without weights (e.g. primitives) stay unskinned.
mat4 skinMatrix() {
    if (dot(aBoneWeight, vec4(1.0)) <= 0.0) {
        return mat4(1.0);
    }
    return gBones[aBoneID.x] * aBoneWeight.x + gBones[aBoneID.y] * aBoneWeight.y
         + gBones[aBoneID.z] * aBoneWeight.z + gBones[aBoneID.w] * aBoneWeight.w;
}

void main() {
    mat4 skinTransform = skinMatrix();
    vec4 skinnedPosition = skinTransform * vec4(aPos, 1.0);
    mat3 basis = mat3(model) * mat3(skinTransform);
    // Cofactor matrix: correct normals with non-uniform scale; the sign handles mirrored ones
    vNormal = mat3(cross(basis[1], basis[2]), cross(basis[2], basis[0]), cross(basis[0], basis[1])) * aNormal
        * sign(determinant(basis));
    vUv = aTexCoords;

    gl_Position = MVP * skinnedPosition;
}


#type fragment
#version 460 core

out vec4 FragColor;

in vec2 vUv;
in vec3 vNormal;

// Phoenix's Material::loadTextures names the first diffuse texture slot "texture_diffuse1".
uniform sampler2D texture_diffuse1;
uniform bool hasDiffuseTexture = false;
uniform vec3 Mat_Kd = vec3(0.8);
uniform vec3 lightDirection = vec3(0.4, 0.8, 0.4);

// Simple Lambert lighting with a floor so the unlit side stays readable.
void main() {
    vec3 normal = normalize(vNormal);
    float diffuse = max(dot(normal, normalize(lightDirection)), 0.2);
    vec4 albedo = hasDiffuseTexture ? texture(texture_diffuse1, vUv) : vec4(Mat_Kd, 1.0);
    FragColor = vec4(albedo.rgb * diffuse, albedo.a);
}
