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
// Digital glitch: displaced blocks, split color channels and noise bursts. Press Play.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform float iTime = 0.0;

uniform float amount = 0.5;       // overall strength, 0 disables the effect
uniform float blockSize = 12.0;   // number of horizontal block rows
uniform float speed = 6.0;        // new glitch pattern per second

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

void main() {
    float tick = floor(iTime * speed);
    // Bursts: some moments are calm, others heavily corrupted.
    float burst = step(0.55, hash(vec2(tick, 1.7))) * amount;

    vec2 block = floor(vec2(uv.x * 6.0, uv.y * blockSize));
    float shift = (hash(block + tick) - 0.5) * 0.25 * burst * step(0.7, hash(block.yx + tick * 3.0));
    float line = (hash(vec2(floor(uv.y * 180.0), tick)) - 0.5) * 0.012 * burst;
    vec2 p = vec2(fract(uv.x + shift + line), uv.y);

    float split = 0.004 * amount + 0.02 * burst * hash(vec2(tick, 4.2));
    vec3 color = vec3(textureLod(iChannel0, p + vec2(split, 0.0), 0.0).r,
                      textureLod(iChannel0, p, 0.0).g,
                      textureLod(iChannel0, p - vec2(split, 0.0), 0.0).b);
    // Random corrupted blocks show inverted color.
    if (hash(block * 1.3 + tick * 7.0) > 1.0 - 0.05 * burst) {
        color = color.gbr * 0.4 + (1.0 - color) * 0.6;
    }
    FragColor = vec4(color, textureLod(iChannel0, p, 0.0).a);
}
