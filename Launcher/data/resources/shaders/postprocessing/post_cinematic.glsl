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
// Film look: lens chromatic aberration, teal/orange grade, contrast curve, vignette, animated
// grain and cinemascope bars.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform vec3 iResolution = vec3(1.0);
uniform float iTime = 0.0;

uniform float aberration = 0.004;    // color fringing at the borders
uniform float grading = 0.6;         // teal shadows, orange highlights
uniform float contrast = 0.35;       // S-curve amount
uniform float vignette = 0.45;
uniform float grain = 0.05;
uniform float aspectBars = 2.39;     // widescreen ratio, 0 disables the black bars

void main() {
    // Red and blue are sampled slightly apart, growing towards the corners.
    vec2 centered = uv - 0.5;
    vec2 shift = centered * dot(centered, centered) * aberration * 8.0;
    vec3 color = vec3(textureLod(iChannel0, uv - shift, 0.0).r,
                      textureLod(iChannel0, uv, 0.0).g,
                      textureLod(iChannel0, uv + shift, 0.0).b);

    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    vec3 graded = color * mix(vec3(0.82, 1.02, 1.12), vec3(1.12, 1.0, 0.86), smoothstep(0.2, 0.8, luminance));
    color = mix(color, graded, grading);
    color = mix(color, color * color * (3.0 - 2.0 * color), contrast);
    color *= 1.0 - vignette * smoothstep(0.2, 0.75, length(centered));

    float noise = fract(sin(dot(uv * iResolution.xy + fract(iTime * 7.3) * 431.0, vec2(12.9898, 78.233))) * 43758.5453);
    color += (noise - 0.5) * grain;

    if (aspectBars > 0.0) {
        float visible = (iResolution.x / iResolution.y) / aspectBars;
        if (abs(centered.y) > visible * 0.5) color = vec3(0.0);
    }
    FragColor = vec4(clamp(color, 0.0, 1.0), textureLod(iChannel0, uv, 0.0).a);
}
