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
// Comic book look: ink lines found in the depth buffer (silhouettes and creases, not texture
// detail), posterized colors and halftone dots in the shadows.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform sampler2D iChannel1;
uniform mat4 iProjection = mat4(1.0);
uniform vec3 iResolution = vec3(1.0);

uniform float lineWidth = 1.5;        // in pixels
uniform float depthSensitivity = 1.0;
uniform float creaseSensitivity = 1.0;
uniform int colorLevels = 4;
uniform float halftoneSize = 6.0;     // 0 disables the dots
uniform vec3 inkColor = vec3(0.03, 0.02, 0.05);
uniform vec3 paperTint = vec3(1.0, 0.97, 0.9);

// Inverse view distance: varies linearly on screen across flat surfaces, so its second
// difference is zero on planes and only jumps at real discontinuities.
float inverseDistance(ivec2 pixel) {
    pixel = clamp(pixel, ivec2(0), ivec2(iResolution.xy) - 1);
    float depth = texelFetch(iChannel1, pixel, 0).r;
    return depth >= 1.0 ? 0.0 : (depth * 2.0 - 1.0 + iProjection[2][2]) / iProjection[3][2];
}

vec3 viewPosition(ivec2 pixel) {
    float inverse = inverseDistance(pixel);
    float distance = inverse > 0.0 ? 1.0 / inverse : 1e6;
    vec2 ndc = (vec2(pixel) + 0.5) / iResolution.xy * 2.0 - 1.0;
    return vec3(ndc * distance / vec2(iProjection[0][0], iProjection[1][1]), -distance);
}

void main() {
    ivec2 p = ivec2(uv * iResolution.xy);
    int s = max(int(lineWidth), 1);
    ivec2 dx = ivec2(s, 0), dy = ivec2(0, s);
    float c = inverseDistance(p);
    float l = inverseDistance(p - dx), r = inverseDistance(p + dx);
    float d = inverseDistance(p - dy), u = inverseDistance(p + dy);

    // Silhouettes: second difference relative to the nearest depth of the neighborhood.
    float scale = max(max(max(l, r), max(d, u)), max(c, 1e-9));
    float silhouette = (abs(l + r - 2.0 * c) + abs(d + u - 2.0 * c)) / scale;
    float edge = smoothstep(0.004, 0.012, silhouette * depthSensitivity);

    // Creases: compare normals of the two half-neighborhoods.
    if (c > 0.0) {
        vec3 center = viewPosition(p);
        vec3 n1 = normalize(cross(viewPosition(p + dx) - center, viewPosition(p + dy) - center));
        vec3 n2 = normalize(cross(viewPosition(p - dx) - center, viewPosition(p - dy) - center));
        edge = max(edge, smoothstep(0.25, 0.6, (1.0 - dot(n1, n2)) * creaseSensitivity));
    }

    // Posterize brightness while keeping the hue.
    vec4 source = texelFetch(iChannel0, p, 0);
    float luminance = dot(source.rgb, vec3(0.2126, 0.7152, 0.0722));
    float levels = float(max(colorLevels, 2));
    float quantized = (floor(luminance * levels) + 0.5) / levels;
    vec3 color = clamp(source.rgb * quantized / max(luminance, 0.02), 0.0, 1.0) * paperTint;

    // Halftone: dots grow in the darker mid tones (rotated 45 degrees like print screens).
    if (halftoneSize >= 2.0 && c > 0.0 && luminance > 0.04) {
        vec2 rotated = mat2(0.7071, -0.7071, 0.7071, 0.7071) * (uv * iResolution.xy) / halftoneSize;
        float radius = sqrt(max(0.35 - luminance, 0.0)) * 0.75;
        float dot_ = 1.0 - smoothstep(radius - 0.1, radius + 0.1, length(fract(rotated) - 0.5));
        color = mix(color, inkColor, dot_ * step(0.001, radius) * 0.7);
    }
    FragColor = vec4(mix(color, inkColor, edge), source.a);
}
