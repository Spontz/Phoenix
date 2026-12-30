#type vertex
#version 460 core

// Pencil sketch shading. Vertex stage: skinning plus the normal/position needed for lighting.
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

void main() {
    // Only skinned vertices pay for the bone blend.
    mat4 skinTransform = mat4(1.0);
    float totalWeight = dot(aBoneWeight, vec4(1.0));
    if (totalWeight > 0.0) {
        skinTransform = mat4(0.0);
        for (int i = 0; i < 4; ++i) {
            if (aBoneWeight[i] > 0.0 && aBoneID[i] < uint(MAX_BONES)) {
                skinTransform += gBones[aBoneID[i]] * aBoneWeight[i];
            }
        }
    }
    vec4 position = skinTransform * vec4(aPos, 1.0);
    vWorldPos = vec3(model * position);
    vNormal = transpose(inverse(mat3(model * skinTransform))) * aNormal;
    vUv = aTexCoords;
    gl_Position = MVP * position;
}

#type fragment
#version 460 core

in vec2 vUv;
in vec3 vNormal;
in vec3 vWorldPos;
out vec4 FragColor;

uniform sampler2D texture_diffuse1;
uniform bool hasDiffuseTexture = false;
uniform vec3 Mat_Kd = vec3(1.0);
uniform vec3 lightPosition = vec3(3.0, 4.0, 5.0);
uniform bool directionalLight = true;  // treat lightPosition as a direction (any scene scale)
uniform vec3 lightColor = vec3(1.0);
uniform vec3 uCameraPos = vec3(0.0, 0.0, 4.0);
// Stroke spacing in pixels, independent of model size and UVs.
uniform float hatchScale = 6.0;
uniform float hatchWidth = 0.06;
uniform float hatchStrength = 1.0;
uniform vec3 inkColor = vec3(0.24, 0.20, 0.16);
uniform vec3 paperColor = vec3(1.0, 0.88, 0.74);
uniform float materialTint = 0.0;
uniform float strokeRoughness = 0.65;
uniform float paperGrain = 0.045;
uniform float outlineStrength = 0.8;
uniform float outlineWidth = 0.10;

// Cheap deterministic random value per 2D cell.
float hash(vec2 point) {
    return fract(sin(dot(point, vec2(127.1, 311.7))) * 43758.5453);
}

// Smooth value noise, used to make lines wobble and vary their pressure.
float noise(vec2 point) {
    vec2 cell = floor(point);
    vec2 blend = fract(point);
    blend = blend * blend * (3.0 - 2.0 * blend);
    return mix(mix(hash(cell), hash(cell + vec2(1.0, 0.0)), blend.x),
               mix(hash(cell + vec2(0.0, 1.0)), hash(cell + vec2(1.0)), blend.x), blend.y);
}

// One family of parallel, antialiased, irregular strokes running along `direction`.
float pencilStroke(vec2 point, vec2 direction, float offset) {
    float roughness = clamp(strokeRoughness, 0.0, 1.0);
    float across = dot(point, direction);
    float along = dot(point, vec2(-direction.y, direction.x));
    float wobble = (noise(vec2(along * 0.7, floor(across) * 1.7)) - 0.5) * 0.35 * roughness;
    float coordinate = across + offset + wobble;
    float distanceToLine = abs(fract(coordinate + 0.5) - 0.5);
    float antialias = max(fwidth(coordinate), 0.0001);
    float pressure = noise(vec2(along * 1.3, floor(across) + offset * 7.0));
    float width = clamp(hatchWidth, 0.01, 0.35) * mix(1.0, 0.55 + pressure, roughness);
    float line = 1.0 - smoothstep(width - antialias, width + antialias, distanceToLine);
    float graphite = mix(1.0, 0.45 + 0.55 * hash(gl_FragCoord.xy), roughness);
    return line * graphite * mix(1.0, 0.6 + 0.4 * pressure, roughness);
}

// Layers more stroke directions as the surface gets darker. Each layer is only evaluated when it
// is visible, because every stroke needs several noise lookups.
float crossHatch(vec2 coordinates, float darkness) {
    float uncovered = 1.0;
    float weight = smoothstep(0.02, 0.45, darkness);
    if (weight > 0.0) uncovered *= 1.0 - pencilStroke(coordinates, vec2(0.866, -0.5), 0.0) * weight;
    weight = 0.7 * smoothstep(0.45, 0.90, darkness);
    if (weight > 0.0) uncovered *= 1.0 - pencilStroke(coordinates, vec2(0.82, -0.572), 0.45) * weight;
    weight = 0.5 * smoothstep(0.75, 1.0, darkness);
    if (weight > 0.0) uncovered *= 1.0 - pencilStroke(coordinates, vec2(0.707, 0.707), 0.2) * weight;
    weight = 0.4 * smoothstep(0.85, 1.0, darkness);
    if (weight > 0.0) uncovered *= 1.0 - pencilStroke(coordinates * 1.5, vec2(0.94, -0.342), 0.7) * weight;
    return 1.0 - uncovered;
}

void main() {
    // Lighting decides how dense the hatching must be.
    vec3 normal = normalize(vNormal);
    vec3 lightDirection = normalize(directionalLight ? lightPosition : lightPosition - vWorldPos);
    float diffuse = max(dot(normal, lightDirection), 0.0);
    float darkness = 1.0 - diffuse;

    // Screen-space strokes mimic drawing on a sheet rather than a striped 3D material.
    vec2 coordinates = gl_FragCoord.xy / max(hatchScale, 2.0);
    float ink = crossHatch(coordinates, darkness);
    ink = clamp(ink * max(hatchStrength, 0.0), 0.0, 1.0);

    // Soft graphite contour where the surface is seen edge-on.
    vec3 viewDirection = normalize(uCameraPos - vWorldPos);
    float facing = abs(dot(normal, viewDirection));
    float edgeWidth = clamp(outlineWidth, 0.001, 0.5);
    float edgeAntialias = max(fwidth(facing), 0.001);
    float outline = 1.0 - smoothstep(max(0.0, edgeWidth - edgeAntialias),
                                     edgeWidth + edgeAntialias, facing);
    outline *= clamp(outlineStrength, 0.0, 1.0)
             * mix(1.0, 0.6 + 0.4 * noise(gl_FragCoord.xy * 0.35),
                   clamp(strokeRoughness, 0.0, 1.0));
    ink = 1.0 - (1.0 - ink) * (1.0 - outline);

    // Compose paper (optionally tinted by the material, with grain) and ink.
    vec3 albedo = hasDiffuseTexture ? texture(texture_diffuse1, vUv).rgb : Mat_Kd;
    vec3 paper = paperColor * mix(vec3(1.0), albedo, clamp(materialTint, 0.0, 1.0));
    float grain = hash(gl_FragCoord.xy) - 0.5;
    paper *= 1.0 + grain * clamp(paperGrain, 0.0, 0.25) - 0.06 * darkness;
    paper *= mix(vec3(1.0), lightColor, 0.15);
    FragColor = vec4(mix(paper, inkColor, ink), 1.0);
}
