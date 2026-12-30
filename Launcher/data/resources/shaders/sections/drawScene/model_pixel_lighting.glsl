#type vertex
#version 460 core

// Per-pixel Blinn-Phong: a minimal, readable lighting example (works with animated models).
layout (location = 0) in vec3 aPos;
layout (location = 5) in uvec4 aBoneID;
layout (location = 6) in vec4 aBoneWeight;

const int MAX_BONES = 100;
uniform mat4 MVP = mat4(1.0);
uniform mat4 model = mat4(1.0);
uniform mat4 gBones[MAX_BONES];

out vec3 vPosition;  // world space

void main() {
    mat4 skin = mat4(1.0);
    if (dot(aBoneWeight, vec4(1.0)) > 0.0) {
        skin = gBones[aBoneID.x] * aBoneWeight.x + gBones[aBoneID.y] * aBoneWeight.y
             + gBones[aBoneID.z] * aBoneWeight.z + gBones[aBoneID.w] * aBoneWeight.w;
    }
    vec4 position = skin * vec4(aPos, 1.0);
    vPosition = vec3(model * position);
    gl_Position = MVP * position;
}


#type fragment
#version 460 core

in vec3 vPosition;
out vec4 FragColor;

uniform vec3 lightPosition = vec3(3.0, 4.0, 5.0);
uniform bool directionalLight = true;  // treat lightPosition as a direction
uniform vec3 lightColor = vec3(1.0, 0.96, 0.9);
uniform vec3 objectColor = vec3(0.2, 0.55, 0.85);
uniform vec3 ambientColor = vec3(0.35, 0.4, 0.55);
uniform vec3 uCameraPos = vec3(0.0, 0.0, 4.0);
uniform float ambientStrength = 0.6;
uniform float diffuseStrength = 0.9;
uniform float specularStrength = 0.6;
uniform float shininess = 48.0;

void main() {
    // Face normal from screen-space derivatives, oriented towards the camera.
    vec3 normal = normalize(cross(dFdx(vPosition), dFdy(vPosition)));
    vec3 viewDirection = normalize(uCameraPos - vPosition);
    if (dot(normal, viewDirection) < 0.0) {
        normal = -normal;
    }
    vec3 lightDirection = normalize(directionalLight ? lightPosition : lightPosition - vPosition);
    vec3 halfwayDirection = normalize(lightDirection + viewDirection);

    float diffuse = max(dot(normal, lightDirection), 0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(normal, halfwayDirection), 0.0), max(shininess, 1.0)) : 0.0;
    vec3 lighting = ambientColor * ambientStrength + lightColor * diffuse * diffuseStrength;

    FragColor = vec4(objectColor * lighting + lightColor * specular * specularStrength, 1.0);
}
