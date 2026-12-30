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
// Atmospheric perspective: distance and height fog with a warm glow towards the sun.
// World positions are rebuilt from depth, so the fog stays anchored while the camera moves.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform sampler2D iChannel1;
uniform float iTime = 0.0;
uniform mat4 iInverseProjection = mat4(1.0);
uniform mat4 iInverseView = mat4(1.0);
uniform vec2 iSceneDepthRange = vec2(0.1, 10.0);
uniform float iSceneRadius = 1.0;
uniform vec3 iResolution = vec3(1.0);

uniform vec3 fogColor = vec3(0.42, 0.5, 0.66);
uniform vec3 sunColor = vec3(1.0, 0.62, 0.36);
uniform vec3 sunDirection = vec3(0.5, 0.25, -0.8);
uniform float fogDensity = 1.6;
uniform float fogStart = 0.1;        // 0 = nearest point of the scene, 1 = farthest
uniform float heightFalloff = 1.2;   // > 0 makes fog thinner higher up
uniform float backgroundFog = 0.65;  // fog applied to the empty sky
uniform float mistDrift = 0.15;      // animated low mist (needs Play)

// Smooth value noise for drifting mist patches.
float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    vec4 h = fract(sin(vec4(dot(i, vec2(127.1, 311.7)), dot(i + vec2(1, 0), vec2(127.1, 311.7)),
                            dot(i + vec2(0, 1), vec2(127.1, 311.7)), dot(i + 1.0, vec2(127.1, 311.7)))) * 43758.5453);
    return mix(mix(h.x, h.y, f.x), mix(h.z, h.w, f.x), f.y);
}

void main() {
    vec4 source = texture(iChannel0, uv);
    float depth = texelFetch(iChannel1, ivec2(uv * iResolution.xy), 0).r;

    vec4 view = iInverseProjection * vec4(uv * 2.0 - 1.0, min(depth, 0.99999) * 2.0 - 1.0, 1.0);
    view /= view.w;
    vec3 world = (iInverseView * view).xyz;
    vec3 camera = iInverseView[3].xyz;
    vec3 ray = normalize(world - camera);

    float sun = pow(max(dot(ray, normalize(sunDirection)), 0.0), 10.0);
    vec3 color = mix(fogColor, sunColor, sun);

    float amount;
    if (depth >= 1.0) {
        amount = backgroundFog * (1.0 - 0.5 * smoothstep(0.0, 0.6, ray.y));
    } else {
        float range = max(iSceneDepthRange.y - iSceneDepthRange.x, 1e-5);
        float travel = max((-view.z - iSceneDepthRange.x) / range - fogStart, 0.0);
        float height = (world.y - camera.y) / iSceneRadius;
        float mist = 1.0 + mistDrift * 2.0 * (noise(world.xz / iSceneRadius * 6.0 + iTime * 0.2) - 0.5);
        amount = 1.0 - exp(-fogDensity * travel * mist * exp(-heightFalloff * max(height, 0.0)));
    }
    FragColor = vec4(mix(source.rgb, color, clamp(amount, 0.0, 1.0)), source.a);
}
