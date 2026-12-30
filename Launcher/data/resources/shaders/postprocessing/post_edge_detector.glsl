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
// Edge detector with several convolution kernels and color modes.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;

uniform float stepSize = 1.0;       // sample distance, in thousandths of the image
uniform float colorMode = 1.0;      // 1 = white edges, 2 = colored edges, 3 = true color edges
uniform float DetectionMode = 5.0;  // 1 Kayyali NESW, 2 Kayyali SENW, 3 Prewitt, 4 Roberts cross, 5 Sobel, 6 Scharr

const mat3 kayyaliNESW = mat3(-6.0, 0.0, 6.0, 0.0, 0.0, 0.0, 6.0, 0.0, -6.0);
const mat3 kayyaliSENW = mat3(6.0, 0.0, -6.0, 0.0, 0.0, 0.0, -6.0, 0.0, 6.0);
const mat3 prewittX = mat3(-1.0, 0.0, 1.0, -1.0, 0.0, 1.0, -1.0, 0.0, 1.0);
const mat3 prewittY = mat3(1.0, 1.0, 1.0, 0.0, 0.0, 0.0, -1.0, -1.0, -1.0);
const mat3 robertsX = mat3(1.0, 0.0, 0.0, 0.0, -1.0, 0.0, 0.0, 0.0, 0.0);
const mat3 robertsY = mat3(0.0, 1.0, 0.0, -1.0, 0.0, 0.0, 0.0, 0.0, 0.0);
const mat3 sobelX = mat3(1.0, 0.0, -1.0, 2.0, 0.0, -2.0, 1.0, 0.0, -1.0);
const mat3 sobelY = mat3(-1.0, -2.0, -1.0, 0.0, 0.0, 0.0, 1.0, 2.0, 1.0);
const mat3 scharrX = mat3(3.0, 10.0, 3.0, 0.0, 0.0, 0.0, -3.0, -10.0, -3.0);
const mat3 scharrY = mat3(3.0, 0.0, -3.0, 10.0, 0.0, -10.0, 3.0, 0.0, -3.0);

// Gradient magnitude of a 3x3 neighbourhood
float response(mat3 kernelX, mat3 kernelY, mat3 values) {
    vec2 sum = vec2(0.0);
    for (int i = 0; i < 3; ++i) {
        sum.x += dot(kernelX[i], values[i]);
        sum.y += dot(kernelY[i], values[i]);
    }
    return length(sum);
}

void main() {
    float offset = stepSize / 1000.0;
    mat3 red, green, blue, intensity;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            vec3 color = texture(iChannel0, uv + vec2(j - 1, 1 - i) * offset).rgb;
            red[i][j] = color.r;
            green[i][j] = color.g;
            blue[i][j] = color.b;
            intensity[i][j] = length(color);
        }
    }

    mat3 kernelX, kernelY;
    int mode = int(DetectionMode + 0.5);
    if (mode == 1) { kernelX = kayyaliNESW; kernelY = kayyaliNESW; }
    else if (mode == 2) { kernelX = kayyaliSENW; kernelY = kayyaliSENW; }
    else if (mode == 3) { kernelX = prewittX; kernelY = prewittY; }
    else if (mode == 4) { kernelX = robertsX; kernelY = robertsY; }
    else if (mode == 6) { kernelX = scharrX; kernelY = scharrY; }
    else { kernelX = sobelX; kernelY = sobelY; }

    int colors = int(colorMode + 0.5);
    vec3 edges;
    if (colors == 2)
        edges = vec3(response(kernelX, kernelY, red), response(kernelX, kernelY, green), response(kernelX, kernelY, blue));
    else
        edges = vec3(response(kernelX, kernelY, intensity));
    if (colors == 3)
        edges *= texture(iChannel0, uv).rgb;

    FragColor = vec4(edges, 1.0);
}
