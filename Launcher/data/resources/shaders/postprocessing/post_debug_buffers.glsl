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
// DEBUG: overview of every post-processing input in four quadrants:
// top-left scene color, top-right linear depth, bottom-left mip pyramid (iChannel2),
// bottom-right built-ins test pattern (iTime sweep, pixel checkerboard, clip range bars).
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform sampler2D iChannel1;
uniform sampler2D iChannel2;
uniform vec3 iResolution = vec3(1.0);
uniform float iTime = 0.0;
uniform mat4 iProjection = mat4(1.0);
uniform vec2 iCameraRange = vec2(0.1, 100.0);
uniform vec2 iSceneDepthRange = vec2(0.1, 10.0);
uniform float mipLevel = 4.0;  // level shown in the bottom-left quadrant

void main() {
    vec2 tile = fract(uv * 2.0);
    bool right = uv.x > 0.5;
    bool top = uv.y > 0.5;
    vec3 color;
    if (top && !right) {
        color = textureLod(iChannel0, tile, 0.0).rgb;
    } else if (top) {
        float depth = textureLod(iChannel1, tile, 0.0).r;
        float distance = iProjection[3][2] / (depth * 2.0 - 1.0 + iProjection[2][2]);
        float linear = (distance - iSceneDepthRange.x) / max(iSceneDepthRange.y - iSceneDepthRange.x, 1e-5);
        color = depth >= 1.0 ? vec3(0.0, 0.0, 0.25) : vec3(1.0 - clamp(linear, 0.0, 1.0));
    } else if (!right) {
        color = textureLod(iChannel2, tile, mipLevel).rgb;
    } else {
        // A crisp 1 px checkerboard proves iResolution maps to real pixels.
        float checker = mod(floor(uv.x * iResolution.x) + floor(uv.y * iResolution.y), 2.0);
        color = tile.x < 0.2 ? vec3(checker) : vec3(0.05);
        // Moving bar: one sweep per second of iTime.
        if (tile.y > 0.75 && tile.x > 0.25) color = vec3(step(abs(tile.x - 0.25 - fract(iTime) * 0.75), 0.01));
        // Near plane, scene near/far and far plane on a logarithmic scale.
        if (tile.y > 0.35 && tile.y < 0.55 && tile.x > 0.25) {
            float value = (tile.x - 0.25) / 0.75;
            float logNear = log(max(iCameraRange.x, 1e-5));
            float logFar = log(max(iCameraRange.y, iCameraRange.x * 2.0));
            vec2 scene = (log(max(iSceneDepthRange, vec2(1e-5))) - logNear) / (logFar - logNear);
            color = value >= scene.x && value <= scene.y ? vec3(0.2, 0.9, 0.3) : vec3(0.25);
        }
    }
    // Separators between quadrants.
    vec2 gap = abs(uv - 0.5) * iResolution.xy;
    if (min(gap.x, gap.y) < 1.0) color = vec3(1.0, 0.8, 0.0);
    FragColor = vec4(color, 1.0);
}
