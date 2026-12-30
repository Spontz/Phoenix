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
// Screen Space Ambient Occlusion (SSAO) from the depth buffer only, so it works with any
// model, animation or material. For each pixel the view-space position and normal are rebuilt
// from depth; nearby pixels that rise above the tangent plane occlude ambient light.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform sampler2D iChannel1;
uniform vec3 iResolution = vec3(1.0);
uniform mat4 iProjection = mat4(1.0);
uniform float iSceneRadius = 1.0;

uniform float aoRadius = 0.12;    // sampling radius as a fraction of the scene radius
uniform float aoIntensity = 1.5;
uniform float aoBias = 0.1;       // ignores nearly flat neighbors to avoid self-occlusion
uniform int aoSamples = 20;       // quality / cost (8 - 48)
uniform bool aoOnly = false;      // show the occlusion buffer for debugging

float viewDistance(float depth) {
    return iProjection[3][2] / (depth * 2.0 - 1.0 + iProjection[2][2]);
}

// View-space position of a pixel (the camera looks down -Z).
vec3 viewPosition(ivec2 pixel) {
    pixel = clamp(pixel, ivec2(0), ivec2(iResolution.xy) - 1);
    float distance = viewDistance(texelFetch(iChannel1, pixel, 0).r);
    vec2 ndc = (vec2(pixel) + 0.5) / iResolution.xy * 2.0 - 1.0;
    return vec3(ndc * distance / vec2(iProjection[0][0], iProjection[1][1]), -distance);
}

// Normal from neighbors; on each axis the closer neighbor avoids smearing across edges.
vec3 viewNormal(ivec2 pixel, vec3 center) {
    vec3 left = center - viewPosition(pixel - ivec2(1, 0));
    vec3 right = viewPosition(pixel + ivec2(1, 0)) - center;
    vec3 down = center - viewPosition(pixel - ivec2(0, 1));
    vec3 up = viewPosition(pixel + ivec2(0, 1)) - center;
    vec3 dx = abs(left.z) < abs(right.z) ? left : right;
    vec3 dy = abs(down.z) < abs(up.z) ? down : up;
    return normalize(cross(dx, dy));
}

void main() {
    ivec2 pixel = ivec2(uv * iResolution.xy);
    vec4 source = texelFetch(iChannel0, pixel, 0);
    if (texelFetch(iChannel1, pixel, 0).r >= 1.0) {  // nothing to occlude on the background
        FragColor = aoOnly ? vec4(1.0) : source;
        return;
    }
    vec3 position = viewPosition(pixel);
    vec3 normal = viewNormal(pixel, position);
    float distance = -position.z;

    // World radius, limited so close-up shots do not sample across the whole screen.
    float radius = min(aoRadius * iSceneRadius, distance * aoRadius);
    float screenRadius = min(radius * iProjection[1][1] * 0.5 * iResolution.y / distance, iResolution.y * 0.1);

    // Four interleaved spiral patterns in each 2x2 block; the derivative blur below averages
    // them, giving four times the effective sample count without visible noise.
    int pattern = (pixel.x & 1) + 2 * (pixel.y & 1);
    float rotation = float(pattern) * 2.3999632 * 0.25;
    float jitter = (float((pattern * 3) & 3) + 0.5) * 0.25;
    int samples = clamp(aoSamples, 8, 48);
    float occlusion = 0.0;
    for (int i = 0; i < samples; ++i) {
        float fraction = (float(i) + jitter) / float(samples);
        float angle = float(i) * 2.3999632 + rotation;  // golden angle
        vec2 offset = vec2(cos(angle), sin(angle)) * fraction * max(screenRadius, 2.0);
        vec3 toSample = viewPosition(pixel + ivec2(round(offset))) - position;
        float distanceSquared = dot(toSample, toSample);
        float facing = dot(normal, toSample) * inversesqrt(distanceSquared + 1e-12);
        float falloff = max(1.0 - distanceSquared / (radius * radius), 0.0);  // range check
        occlusion += max(facing - aoBias, 0.0) * falloff;
    }
    float ao = clamp(1.0 - occlusion / float(samples) * 2.5 * aoIntensity, 0.0, 1.0);

    // Free 2x2 bilateral blur using fine screen derivatives, only where depth is continuous.
    if (abs(dFdxFine(distance)) < 0.02 * distance) ao -= dFdxFine(ao) * (float(pixel.x & 1) - 0.5);
    if (abs(dFdyFine(distance)) < 0.02 * distance) ao -= dFdyFine(ao) * (float(pixel.y & 1) - 0.5);

    FragColor = aoOnly ? vec4(vec3(ao), 1.0) : vec4(source.rgb * ao, source.a);
}
