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
// 3x3 Gaussian filter. Larger steps spread the samples for a wider, rougher blur.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;

uniform float steps = 1.0;  // distance between samples, in pixels

void main() {
    vec2 step = steps / vec2(textureSize(iChannel0, 0));
    vec4 sum = vec4(0.0);
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float weight = float((2 - abs(x)) * (2 - abs(y))) / 16.0;
            sum += texture(iChannel0, uv + vec2(x, y) * step) * weight;
        }
    }
    FragColor = sum;
}
