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
// Sobel edge detector on the color luminance.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform vec3 iResolution = vec3(1.0);
uniform float edgeStrength = 2.0;
uniform vec3 edgeColor = vec3(0.6, 1.0, 0.9);
uniform float sourceAmount = 0.0;  // 0 = edges only, 1 = edges over the original image

// Luminance of the pixel at `position`, clamped to the image (no filtering needed).
float luminance(ivec2 position, ivec2 limit) {
    vec3 color = texelFetch(iChannel0, clamp(position, ivec2(0), limit), 0).rgb;
    return dot(color, vec3(0.2126, 0.7152, 0.0722));
}

void main() {
    ivec2 p = ivec2(uv * iResolution.xy);
    ivec2 limit = textureSize(iChannel0, 0) - 1;

    // The eight neighbors are read once and shared by both gradient directions.
    float tl = luminance(p + ivec2(-1, 1), limit), tc = luminance(p + ivec2(0, 1), limit), tr = luminance(p + ivec2(1, 1), limit);
    float ml = luminance(p + ivec2(-1, 0), limit), mr = luminance(p + ivec2(1, 0), limit);
    float bl = luminance(p + ivec2(-1, -1), limit), bc = luminance(p + ivec2(0, -1), limit), br = luminance(p + ivec2(1, -1), limit);
    float gx = (tr + 2.0 * mr + br) - (tl + 2.0 * ml + bl);
    float gy = (tl + 2.0 * tc + tr) - (bl + 2.0 * bc + br);

    float edge = clamp(length(vec2(gx, gy)) * edgeStrength, 0.0, 1.0);
    vec4 source = texelFetch(iChannel0, p, 0);
    FragColor = vec4(mix(source.rgb * sourceAmount, edgeColor, edge), source.a);
}
