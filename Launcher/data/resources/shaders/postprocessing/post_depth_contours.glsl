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
// Sonar scan: dims the scene, draws lines of equal distance to the camera (like a topographic
// map) and sweeps a glowing pulse from the nearest to the farthest point. Distances are
// normalized with the scene bounds, so it works at any scale. Press Play to see the pulse move.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform sampler2D iChannel1;
uniform float iTime = 0.0;
uniform mat4 iProjection = mat4(1.0);
uniform vec2 iSceneDepthRange = vec2(0.1, 10.0);
uniform vec3 iResolution = vec3(1.0);

uniform vec3 contourColor = vec3(0.1, 0.95, 1.0);
uniform int contourCount = 16;          // lines between the nearest and farthest point
uniform float contourWidth = 1.2;       // line width in pixels
uniform float contourStrength = 1.0;    // 0 shows the original image
uniform float contourSpeed = 0.35;      // pulses per second
uniform float darkening = 0.75;         // how much the scene is dimmed behind the lines

// Distance along the view axis, recovered from the non-linear window depth.
float viewDistance(float depth) {
    return iProjection[3][2] / (depth * 2.0 - 1.0 + iProjection[2][2]);
}

void main() {
    vec4 source = texture(iChannel0, uv);
    float depth = texelFetch(iChannel1, ivec2(uv * iResolution.xy), 0).r;
    if (depth >= 1.0) {  // background stays untouched
        FragColor = source;
        return;
    }
    float range = max(iSceneDepthRange.y - iSceneDepthRange.x, 1e-5);
    float position = clamp((viewDistance(depth) - iSceneDepthRange.x) / range, 0.0, 1.0);

    // Antialiased isolines with a constant width in pixels. Where depth jumps (silhouettes) the
    // phase changes too fast to mean anything, so lines fade out there.
    float phase = position * float(max(contourCount, 1));
    float change = max(fwidth(phase), 1e-5);
    float pixelsToLine = abs(fract(phase - 0.5) - 0.5) / change;
    float line = (1.0 - smoothstep(contourWidth - 0.5, contourWidth + 0.5, pixelsToLine))
               * (1.0 - smoothstep(0.25, 0.6, change));

    // Sweeping pulse with a fading trail.
    float behind = fract(iTime * contourSpeed) * 1.15 - position;
    float pulse = behind >= 0.0 ? exp(-behind * 16.0) : 0.0;

    float luminance = dot(source.rgb, vec3(0.2126, 0.7152, 0.0722));
    vec3 base = mix(source.rgb, contourColor * luminance * 0.35, darkening);
    vec3 effect = base + contourColor * (line * (0.55 + pulse) + pulse * 0.6);
    FragColor = vec4(mix(source.rgb, effect, clamp(contourStrength, 0.0, 1.0)), source.a);
}
