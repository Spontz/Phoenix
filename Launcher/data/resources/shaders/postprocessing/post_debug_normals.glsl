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
// DEBUG: normals rebuilt from depth, as used by screen space effects like SSAO.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel1;
uniform mat4 iProjection = mat4(1.0);
uniform mat4 iInverseView = mat4(1.0);
uniform vec3 iResolution = vec3(1.0);
uniform bool worldSpace = false;  // false: relative to the camera (blue faces the viewer)

vec3 viewPosition(ivec2 pixel) {
    pixel = clamp(pixel, ivec2(0), ivec2(iResolution.xy) - 1);
    float depth = texelFetch(iChannel1, pixel, 0).r;
    float distance = iProjection[3][2] / (depth * 2.0 - 1.0 + iProjection[2][2]);
    vec2 ndc = (vec2(pixel) + 0.5) / iResolution.xy * 2.0 - 1.0;
    return vec3(ndc * distance / vec2(iProjection[0][0], iProjection[1][1]), -distance);
}

void main() {
    ivec2 p = ivec2(uv * iResolution.xy);
    if (texelFetch(iChannel1, p, 0).r >= 1.0) {
        FragColor = vec4(0.06, 0.06, 0.08, 1.0);
        return;
    }
    vec3 center = viewPosition(p);
    vec3 left = center - viewPosition(p - ivec2(1, 0));
    vec3 right = viewPosition(p + ivec2(1, 0)) - center;
    vec3 down = center - viewPosition(p - ivec2(0, 1));
    vec3 up = viewPosition(p + ivec2(0, 1)) - center;
    vec3 normal = normalize(cross(abs(left.z) < abs(right.z) ? left : right, abs(down.z) < abs(up.z) ? down : up));
    if (worldSpace) normal = mat3(iInverseView) * normal;
    FragColor = vec4(normal * 0.5 + 0.5, 1.0);
}
