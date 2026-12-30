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
// Simple color grading: saturation, contrast and a color tint.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform vec3 tint = vec3(1.0, 0.86, 0.72);
uniform float saturation = 0.85;
uniform float contrast = 1.08;

void main() {
    vec4 source = texture(iChannel0, uv);
    float luminance = dot(source.rgb, vec3(0.2126, 0.7152, 0.0722));
    vec3 color = mix(vec3(luminance), source.rgb, saturation);
    color = (color - 0.5) * contrast + 0.5;  // contrast pivots around mid gray
    FragColor = vec4(clamp(color * tint, 0.0, 1.0), source.a);
}
