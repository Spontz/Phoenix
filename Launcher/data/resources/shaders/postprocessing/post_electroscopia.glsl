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
// Horizontal reveal of an image, used as a transition: animate minXDraw / maxXDraw.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;

uniform float minXDraw = 0.0;    // left edge of the visible part, 0 to 1
uniform float maxXDraw = 1.0;    // right edge of the visible part, 0 to 1
uniform float tolerance = 0.05;  // width of the fading front in gradient mode
uniform float drawMode = 1.0;    // 0 = soft gradient front, 1 = stretched edges (electrophoresis)

// Only the range is drawn, fading towards the right edge
vec4 drawGradient() {
    if (uv.x <= minXDraw || uv.x >= maxXDraw)
        discard;
    float gradient = 1.0;
    if (uv.x > maxXDraw - tolerance)
        gradient = (maxXDraw - uv.x) / tolerance;
    return gradient * texture(iChannel0, uv);
}

// Outside the range, the border columns are stretched
vec4 drawStretched() {
    return texture(iChannel0, vec2(clamp(uv.x, minXDraw, maxXDraw), uv.y));
}

void main() {
    if (drawMode < 0.5)
        FragColor = drawGradient();
    else
        FragColor = drawStretched();
}
