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

out vec3 vNormal;
out vec3 vWorldPos;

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
    vWorldPos = vec3(model * skinnedPosition);

    gl_Position = MVP * skinnedPosition;
}


#type fragment
#version 460 core

out vec4 FragColor;

in vec3 vNormal;
in vec3 vWorldPos;

// This shader deliberately samples no textures: it is meant for animated models that either
// have no texture files (or none the user wants to use), so shading comes entirely from the
// per-mesh material colors Phoenix uploads (see Mesh::setMaterialShaderVars / FR-016).
uniform vec3 Mat_Ka = vec3(0.05);            // ambient color
uniform vec3 Mat_Kd = vec3(0.8, 0.8, 0.8);   // diffuse color
uniform vec3 Mat_Ks = vec3(0.3);             // specular color
uniform float Mat_KsStrenght = 32.0;         // specular strength/shininess
uniform vec3 uCameraPos = vec3(0.0, 0.0, 4.0);
uniform vec3 lightDirection = vec3(0.4, 0.8, 0.4);

void main() {
    vec3 normal = normalize(vNormal);
    vec3 lightDir = normalize(lightDirection);

    // Simple ambient + Lambertian diffuse + Blinn-Phong specular combination, driven purely by
    // the imported model's own material colors (no texture lookups at all).
    float diffuseTerm = max(dot(normal, lightDir), 0.0);

    vec3 viewDir = normalize(uCameraPos - vWorldPos);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float specularTerm = Mat_KsStrenght > 0.0
        ? pow(max(dot(normal, halfwayDir), 0.0), max(Mat_KsStrenght, 1.0))
        : 0.0;

    // Ka scales the material color: exporters often write 1.0, which alone would render white.
    // Formats without an ambient color (glTF) use the diffuse one, so unlit sides are not black
    vec3 ambient = Mat_Ka == vec3(0.0) ? Mat_Kd : Mat_Ka;
    vec3 color = ambient * Mat_Kd * 0.2 + Mat_Kd * diffuseTerm + Mat_Ks * specularTerm;
    FragColor = vec4(color, 1.0);
}
