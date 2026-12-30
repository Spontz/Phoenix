#type vertex
#version 460 core

// Cel shading. Uses the same skinned vertex layout as model_mega_material.glsl.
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

// Quantizes light into flat bands, adds a hard highlight and an ink silhouette.
in vec2 vUv;
in vec3 vNormal;
in vec3 vWorldPos;
out vec4 FragColor;

uniform sampler2D texture_diffuse1;
uniform bool hasDiffuseTexture = false;
uniform vec3 Mat_Kd = vec3(0.9, 0.5, 0.3);

uniform vec3 uCameraPos = vec3(0.0, 0.0, 4.0);
uniform vec3 lightPosition = vec3(3.0, 4.0, 5.0);
uniform bool directionalLight = true;  // treat lightPosition as a direction
uniform vec3 lightColor = vec3(1.0, 0.96, 0.9);
uniform float ambientStrength = 1.0;
uniform int toonBands = 3;                          // number of flat lighting steps
uniform vec3 shadowTint = vec3(0.45, 0.38, 0.58);   // color multiplier of the darkest band
uniform float highlightSize = 0.03;                 // hard specular dot (0 disables it)
uniform float outlineWidth = 0.25;                  // silhouette ink width (0 disables it)

void main() {
    vec3 albedo = hasDiffuseTexture ? texture(texture_diffuse1, vUv).rgb : Mat_Kd;
    vec3 normal = normalize(vNormal);
    vec3 viewDir = normalize(uCameraPos - vWorldPos);
    vec3 lightDir = normalize(directionalLight ? lightPosition : lightPosition - vWorldPos);

    // Half-Lambert wraps light around the form so the bands describe the shape well.
    float wrapped = dot(normal, lightDir) * 0.5 + 0.5;
    float bands = max(float(toonBands), 2.0);
    float level = min(floor(wrapped * bands), bands - 1.0) / (bands - 1.0);
    vec3 color = albedo * mix(shadowTint, lightColor, level);

    // Thresholded highlight with an antialiased edge.
    vec3 halfway = normalize(viewDir + lightDir);
    float spec = dot(normal, halfway);
    float limit = 1.0 - highlightSize;
    float aa = max(fwidth(spec), 1e-4);
    color += vec3(0.6) * smoothstep(limit - aa, limit + aa, spec) * step(0.001, highlightSize);

    // Ink where the surface turns away from the camera.
    float facing = max(dot(normal, viewDir), 0.0);
    float edgeAa = max(fwidth(facing), 1e-4);
    float ink = 1.0 - smoothstep(outlineWidth - edgeAa, outlineWidth + edgeAa, facing);
    color = mix(color, vec3(0.04, 0.02, 0.06), ink * step(0.001, outlineWidth));
    FragColor = vec4(color, 1.0);
}
