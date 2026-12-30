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
// Bloom: bright areas bleed light. Uses the GPU mip pyramid (iChannel2), which makes very wide
// glows cost only a handful of texture reads.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform sampler2D iChannel2;
uniform vec3 iResolution = vec3(1.0);

uniform float threshold = 0.65;   // brightness where glow starts
uniform float intensity = 1.2;
uniform float spread = 1.0;       // glow width multiplier
uniform float vignette = 0.25;

// Keeps only the part of the color above the threshold (soft knee).
vec3 bright(vec2 position, float lod, float limit) {
    vec3 color = textureLod(iChannel2, position, lod).rgb;
    float peak = max(color.r, max(color.g, color.b));
    return color * clamp((peak - limit) / max(1.0 - limit, 0.05), 0.0, 1.0);
}

void main() {
    vec4 source = texture(iChannel0, uv);
    vec3 glow = vec3(0.0);
    float total = 0.0;
    for (int level = 1; level <= 6; ++level) {
        float lod = float(level);
        vec2 offset = exp2(lod) / iResolution.xy * 0.75 * spread;
        float limit = threshold * (1.0 - 0.08 * lod);  // small lights survive downscaling
        // Four diagonal taps smooth the blocky look of the mip level.
        vec3 ring = bright(uv + vec2(offset.x, offset.y), lod, limit)
                  + bright(uv + vec2(-offset.x, offset.y), lod, limit)
                  + bright(uv + vec2(offset.x, -offset.y), lod, limit)
                  + bright(uv + vec2(-offset.x, -offset.y), lod, limit);
        float weight = 1.0 / (1.0 + 0.3 * lod);
        glow += ring * 0.25 * weight;
        total += weight;
    }
    glow = glow / total * intensity * 2.0;

    // Screen blend keeps highlights from clipping harshly.
    vec3 color = 1.0 - (1.0 - source.rgb) * (1.0 - clamp(glow, 0.0, 1.0));
    vec2 centered = uv - 0.5;
    color *= 1.0 - vignette * dot(centered, centered) * 2.0;
    FragColor = vec4(color, source.a);
}
