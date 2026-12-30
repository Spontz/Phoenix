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
// Retro pixel art: low resolution, limited color levels and ordered (Bayer) dithering.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform sampler2D iChannel2;
uniform vec3 iResolution = vec3(1.0);

uniform float pixelSize = 5.0;
uniform int colorLevels = 8;       // levels per channel
uniform float dithering = 0.35;

const float bayer[16] = float[16](0.0, 8.0, 2.0, 10.0, 12.0, 4.0, 14.0, 6.0,
                                  3.0, 11.0, 1.0, 9.0, 15.0, 7.0, 13.0, 5.0);

void main() {
    float size = max(floor(pixelSize), 1.0);
    ivec2 block = ivec2(uv * iResolution.xy / size);
    vec2 center = (vec2(block) + 0.5) * size / iResolution.xy;
    // The mip pyramid gives the average color of each block without extra samples.
    vec3 color = textureLod(iChannel2, center, log2(size)).rgb;

    float threshold = (bayer[(block.y & 3) * 4 + (block.x & 3)] + 0.5) / 16.0 - 0.5;
    float levels = float(max(colorLevels, 2)) - 1.0;
    color = floor(color * levels + 0.5 + threshold * dithering) / levels;
    FragColor = vec4(clamp(color, 0.0, 1.0), textureLod(iChannel0, center, 0.0).a);
}
