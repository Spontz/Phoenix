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
// Science fiction hologram: the object becomes glowing light over a dark grid. Depth gives the
// silhouette rim and separates the object from the background.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform sampler2D iChannel1;
uniform vec3 iResolution = vec3(1.0);
uniform float iTime = 0.0;

uniform vec3 hologramColor = vec3(0.2, 0.85, 1.0);
uniform float scanlineSpacing = 4.0;  // pixels
uniform float flicker = 0.08;
uniform float glitchAmount = 0.6;
uniform float rimWidth = 2.0;         // silhouette thickness in pixels

float hash(float n) {
    return fract(sin(n) * 43758.5453);
}

float coverage(vec2 position) {
    return textureLod(iChannel1, position, 0.0).r < 1.0 ? 1.0 : 0.0;
}

void main() {
    // Occasional horizontal tearing of a few bands.
    float band = floor(uv.y * 40.0);
    float tick = floor(iTime * 12.0);
    float tear = step(0.96, hash(band + tick * 17.0)) * (hash(band * 3.1 + tick) - 0.5) * 0.08 * glitchAmount;
    vec2 p = uv + vec2(tear, 0.0);

    float inside = coverage(p);
    vec2 pixel = rimWidth / iResolution.xy;
    float neighbors = coverage(p + vec2(pixel.x, 0)) + coverage(p - vec2(pixel.x, 0))
                    + coverage(p + vec2(0, pixel.y)) + coverage(p - vec2(0, pixel.y));
    float rim = inside * (4.0 - neighbors) * 0.5 + (1.0 - inside) * neighbors * 0.25;

    vec3 source = textureLod(iChannel0, p, 0.0).rgb;
    float luminance = dot(source, vec3(0.2126, 0.7152, 0.0722));
    float scan = 0.65 + 0.35 * step(0.5, fract((uv.y * iResolution.y - iTime * 24.0) / max(scanlineSpacing, 2.0)));
    float sweep = exp(-fract(uv.y * 0.8 + iTime * 0.45) * 12.0);
    float jitter = 1.0 - flicker * hash(floor(iTime * 30.0));

    vec2 grid = abs(fract(uv * iResolution.xy / 40.0) - 0.5);
    vec3 color = vec3(0.005, 0.015, 0.03) + hologramColor * step(0.475, max(grid.x, grid.y)) * 0.07;
    color += inside * hologramColor * (0.15 + luminance * 0.9 + sweep * 0.5) * scan * jitter;
    color += hologramColor * rim * 1.2 * jitter;
    FragColor = vec4(color, 1.0);
}
