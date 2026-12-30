#type vertex
#version 460 core

// Fresnel rim lighting. Uses the same skinned vertex layout as model_mega_material.glsl.
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 5) in uvec4 aBoneID;
layout (location = 6) in vec4 aBoneWeight;

const int MAX_BONES = 100;

uniform mat4 MVP = mat4(1.0);
uniform mat4 model = mat4(1.0);
uniform mat4 gBones[MAX_BONES];

out vec2 vUv;
out vec3 vNormal;
out vec3 vWorldPos;

// Blends up to four bone matrices; static meshes (no weights) keep the identity.
mat4 skinMatrix() {
    if (dot(aBoneWeight, vec4(1.0)) <= 0.0) {
        return mat4(1.0);
    }
    return gBones[aBoneID.x] * aBoneWeight.x + gBones[aBoneID.y] * aBoneWeight.y
         + gBones[aBoneID.z] * aBoneWeight.z + gBones[aBoneID.w] * aBoneWeight.w;
}

void main() {
    mat4 skin = skinMatrix();
    vec4 position = skin * vec4(aPos, 1.0);
    mat3 basis = mat3(model) * mat3(skin);
    // Cofactor matrix: keeps normals correct with non-uniform scale
    vNormal = mat3(cross(basis[1], basis[2]), cross(basis[2], basis[0]), cross(basis[0], basis[1])) * aNormal
        * sign(determinant(basis));  // keeps normals outwards on mirrored (negative) scales
    vWorldPos = vec3(model * position);
    vUv = aTexCoords;
    gl_Position = MVP * position;
}


#type fragment
#version 460 core

// Soft key light plus a bright halo along silhouettes, where the normal is almost
// perpendicular to the view direction (Fresnel behaviour).
in vec2 vUv;
in vec3 vNormal;
in vec3 vWorldPos;
out vec4 FragColor;

uniform sampler2D texture_diffuse1;
uniform bool hasDiffuseTexture = false;
uniform vec3 Mat_Kd = vec3(0.25, 0.27, 0.32);

uniform vec3 uCameraPos = vec3(0.0, 0.0, 4.0);
uniform vec3 lightPosition = vec3(3.0, 4.0, 5.0);
uniform bool directionalLight = true;  // treat lightPosition as a direction
uniform vec3 lightColor = vec3(1.0, 0.96, 0.9);
uniform float ambientStrength = 1.0;
uniform vec3 rimColor = vec3(0.3, 0.75, 1.0);
uniform float rimPower = 2.5;      // higher = thinner halo
uniform float rimStrength = 1.2;

void main() {
    vec3 albedo = hasDiffuseTexture ? texture(texture_diffuse1, vUv).rgb : Mat_Kd;
    vec3 normal = normalize(vNormal);
    vec3 lightDir = normalize(directionalLight ? lightPosition : lightPosition - vWorldPos);
    vec3 viewDir = normalize(uCameraPos - vWorldPos);

    float diffuse = max(dot(normal, lightDir), 0.0);
    vec3 color = albedo * (diffuse * lightColor + 0.12 * ambientStrength);

    float rim = pow(1.0 - clamp(dot(normal, viewDir), 0.0, 1.0), max(rimPower, 0.001));
    color += rimColor * rim * rimStrength;
    FragColor = vec4(color, 1.0);
}
