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
// Fast one-pass Gaussian blur (13 taps with 7 texture reads) along a direction.
// For a full two-pass blur use the efxBlur section.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;

uniform vec2 direction = vec2(1.0, 0.0);  // blur direction and spread, in pixels

void main() {
    vec2 step = direction / vec2(textureSize(iChannel0, 0));
    vec2 off1 = 1.411764705882353 * step;
    vec2 off2 = 3.2941176470588234 * step;
    vec2 off3 = 5.176470588235294 * step;

    vec4 color = texture(iChannel0, uv) * 0.1964825501511404;
    color += (texture(iChannel0, uv + off1) + texture(iChannel0, uv - off1)) * 0.2969069646728344;
    color += (texture(iChannel0, uv + off2) + texture(iChannel0, uv - off2)) * 0.09447039785044732;
    color += (texture(iChannel0, uv + off3) + texture(iChannel0, uv - off3)) * 0.010381362401148057;
    FragColor = color;
}
