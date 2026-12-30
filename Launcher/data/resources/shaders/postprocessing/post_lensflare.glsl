#type vertex
#version 460 core
// Engine quad. drawImage, drawVideo and drawFbo2 place it with these matrices; drawQuad leaves
// them as identity, so the shader covers the screen.
layout(location = 0) in vec3 aPos;
layout(location = 2) in vec2 aTexCoords;
uniform mat4 model = mat4(1.0);
uniform mat4 view = mat4(1.0);
uniform mat4 projection = mat4(1.0);
out vec2 uv;
void main() {
    uv = aTexCoords;
    gl_Position = projection * view * model * vec4(aPos.xy, 0.0, 1.0);
}
#type fragment
#version 460 core
// Procedural sun with rays, glare and lens flares. It does not read an image: draw it over the
// scene with additive blending (blend ONE ONE).
in vec2 uv;
out vec4 FragColor;
uniform float aspectRatio = 1.7777;  // engine supplied

uniform vec2 sunPosition = vec2(0.3, 0.3);  // from the center of the screen
uniform float sunSize = 0.1;
uniform vec3 sunColor = vec3(0.5);
uniform vec3 glareColor = vec3(0.4, 0.25, 0.2);
uniform float numRays = 10.0;
uniform float raysDefinition = 10.0;
uniform float raysRotation = 0.0;
uniform float raysIntensity = 0.3;
uniform float flareCount = 12.0;
uniform float gain = 0.5;

float rnd(float w) {
    return fract(sin(w) * 1000.0);
}

// Rings and flares along the line that joins the sun and the screen center
vec3 lensFlare(vec2 p, float size, float dist, float index) {
    float l = length(p + 4.0 * sunPosition * dist) + size / 2.0;

    // Each element emphasizes one color component
    int component = int(mod(673.0 * index, 3.0));
    float factor = 1.3;
    vec3 color = sunColor / factor;
    color[component] = sunColor[component] * factor;

    float bigFlares = max(0.01 - pow(length(p + sunPosition * dist), size), 0.0) * 50.0;
    float smallFlares = max(0.01 / length(p - sunPosition * dist / 4.0), 0.0) / 20.0;
    float circles = max(0.01 - pow(l, 0.05) + sin(l * 30.0), 0.0) * 3.0;

    return color * (bigFlares + smallFlares + circles) * sin(color);
}

vec3 lensGlare(vec2 p) {
    vec2 q = p * length(p);
    return max(1.0 / (1.0 + 32.0 * pow(length(q + 0.8 * sunPosition), 2.0)), 0.0) * glareColor;
}

vec3 rays(vec2 p) {
    float angle = atan(p.x - sunPosition.x, p.y - sunPosition.y);
    float pattern = sin((angle + 1.0) * numRays);
    // A second layer of rays gives movement when raysRotation is animated
    float movement = raysDefinition * abs(sin(angle * 3.0 + cos(10.0 * (angle - raysRotation)))) / 8.0
                   * abs(sin(angle - raysRotation));
    return vec3(pattern) * movement * raysIntensity;
}

vec3 sun(vec2 p) {
    return vec3(sunSize * 0.1 / length(p - sunPosition));
}

void main() {
    vec2 p = uv - 0.5;
    p.x *= aspectRatio;

    vec3 color = sun(p) + lensGlare(p) + rays(p);
    for (float i = 0.0; i < flareCount; i++)
        color += lensFlare(p, pow(rnd(i * 2000.0) * 1.8, 2.0) + 1.41, rnd(i * 20.0) * 3.0 - 0.3, i);

    // Sharper falloff away from the sun
    color *= exp(1.0 - length(p - sunPosition)) * gain;
    FragColor = vec4(color, 1.0);
}
