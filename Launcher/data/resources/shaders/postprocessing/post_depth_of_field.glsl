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
// Cinematic depth of field with bokeh. Auto focus keeps whatever is at the screen center sharp.
// Single pass "gather as scatter": a golden-angle spiral accepts samples whose blur disc
// reaches the current pixel.
in vec2 uv;
out vec4 FragColor;
uniform sampler2D iChannel0;
uniform sampler2D iChannel1;
uniform sampler2D iChannel2;  // mip pyramid, keeps large blurs smooth
uniform vec3 iResolution = vec3(1.0);
uniform mat4 iProjection = mat4(1.0);
uniform vec2 iSceneDepthRange = vec2(0.1, 10.0);

uniform bool autoFocus = true;
uniform float focusDistance = 0.35;   // used when autoFocus is off: 0 near .. 1 far side
uniform float aperture = 1.0;         // blur strength
uniform float maxBlurPixels = 12.0;
uniform int blurSamples = 22;         // quality / cost

float viewDistance(float depth) {
    return iProjection[3][2] / (depth * 2.0 - 1.0 + iProjection[2][2]);
}

float sceneDistance(vec2 position) {
    ivec2 size = ivec2(iResolution.xy);
    float depth = texelFetch(iChannel1, clamp(ivec2(position * iResolution.xy), ivec2(0), size - 1), 0).r;
    return depth >= 1.0 ? iSceneDepthRange.y * 2.0 : viewDistance(depth);
}

// Nearest of a few samples around the center; when the center is sky, a wider ring is tried.
float focusPoint() {
    if (!autoFocus) {
        return mix(iSceneDepthRange.x, iSceneDepthRange.y, clamp(focusDistance, 0.0, 1.0));
    }
    const vec2 offsets[13] = vec2[](vec2(0), vec2(0.04, 0), vec2(-0.04, 0), vec2(0, 0.04), vec2(0, -0.04),
                                    vec2(0.2, -0.1), vec2(-0.2, -0.1), vec2(0, -0.2), vec2(0.15, -0.25),
                                    vec2(-0.15, -0.25), vec2(0.3, 0), vec2(-0.3, 0), vec2(0, 0.2));
    float nearest = 1e20;
    for (int i = 0; i < 13; ++i) {
        if (i == 5 && nearest < 1e20) break;  // the center found something
        float depth = textureLod(iChannel1, vec2(0.5) + offsets[i], 0.0).r;
        if (depth < 1.0) nearest = min(nearest, viewDistance(depth));
    }
    return nearest < 1e20 ? nearest : mix(iSceneDepthRange.x, iSceneDepthRange.y, 0.5);
}

// Blur radius in pixels: grows with the relative distance to the focal plane, with a sharp
// zone around it so large scenes do not turn into a uniform blur.
float circleOfConfusion(float distance, float focus) {
    float defocus = abs(distance - focus) / max(max(distance, focus), 1e-6);
    return clamp((defocus - 0.15) * aperture * 1.3, 0.0, 1.0) * maxBlurPixels;
}

void main() {
    float focus = focusPoint();
    float centerDistance = sceneDistance(uv);
    float centerBlur = circleOfConfusion(centerDistance, focus);

    vec3 color = textureLod(iChannel0, uv, 0.0).rgb;
    float total = 1.0;
    int samples = clamp(blurSamples, 8, 96);
    float rotation = 6.2831853 * fract(52.9829189 * fract(dot(uv * iResolution.xy, vec2(0.06711056, 0.00583715))));
    float lod = max(log2(maxBlurPixels / sqrt(float(samples))) - 0.5, 0.0);
    for (int i = 0; i < samples; ++i) {
        float radius = sqrt((float(i) + 0.5) / float(samples)) * maxBlurPixels;
        float angle = float(i) * 2.3999632 + rotation;
        vec2 position = uv + vec2(cos(angle), sin(angle)) * radius / iResolution.xy;

        float distance = sceneDistance(position);
        float blur = circleOfConfusion(distance, focus);
        if (distance > centerDistance) blur = min(blur, centerBlur * 2.0);  // no bleeding over sharp objects
        float reach = smoothstep(radius - 1.0, radius + 1.0, blur);
        vec3 tap = textureLod(iChannel2, position, min(lod, log2(1.0 + blur * 0.25))).rgb;
        color += mix(color / total, tap, reach);
        total += 1.0;
    }
    FragColor = vec4(color / total, textureLod(iChannel0, uv, 0.0).a);
}
