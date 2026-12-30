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
// Cross-hatching drawn over a grey image, with a Sobel outline.
// Based on https://www.shadertoy.com/view/MdX3Dr and https://www.shadertoy.com/view/Mdf3zr
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform vec3 iResolution = vec3(1.0);

uniform float density = 10.0;  // pixels between hatch lines
uniform float width = 1.0;     // line width in pixels

// A hatch layer is added below each brightness threshold
const vec4 thresholds = vec4(0.8, 0.6, 0.3, 0.15);
const vec4 lineGrey = vec4(0.8, 0.6, 0.3, 0.0);

float luminance(vec2 pixel) {
    return dot(texture(iChannel0, pixel / iResolution.xy).rgb, vec3(0.2126, 0.7152, 0.0722));
}

void main() {
    vec2 pixel = uv * iResolution.xy;
    float brightness = luminance(pixel);

    vec3 color = vec3(1.0);
    if (brightness < thresholds.x && mod(pixel.x + pixel.y, density) <= width)
        color = vec3(lineGrey.x);
    if (brightness < thresholds.y && mod(pixel.x - pixel.y, density) <= width)
        color = vec3(lineGrey.y);
    if (brightness < thresholds.z && mod(pixel.x + pixel.y - density * 0.5, density) <= width)
        color = vec3(lineGrey.z);
    if (brightness < thresholds.w && mod(pixel.x - pixel.y - density * 0.5, density) <= width)
        color = vec3(lineGrey.w);

    // Sobel outline
    float gx = -luminance(pixel + vec2(-1, -1)) - 2.0 * luminance(pixel + vec2(-1, 0)) - luminance(pixel + vec2(-1, 1))
             + luminance(pixel + vec2(1, -1)) + 2.0 * luminance(pixel + vec2(1, 0)) + luminance(pixel + vec2(1, 1));
    float gy = -luminance(pixel + vec2(-1, -1)) - 2.0 * luminance(pixel + vec2(0, -1)) - luminance(pixel + vec2(1, -1))
             + luminance(pixel + vec2(-1, 1)) + 2.0 * luminance(pixel + vec2(0, 1)) + luminance(pixel + vec2(1, 1));
    // The square of the gradient hides noise
    color *= max(1.0 - (gx * gx + gy * gy), 0.0);

    FragColor = vec4(color, 1.0);
}
