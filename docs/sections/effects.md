# Post-processing effects

[Documentation index](../README.md) · [Scripting](../scripting.md)

Except for `efxFader`, the effects read an FBO, so first draw the scene into it with [fboBind and fboUnbind](framebuffers.md). Give the effect a higher `layer` than `fboUnbind`.

The examples use FBO 0 (one color attachment) and FBO 3 (two color attachments) from the bundled [graphics.spo](../configuration.md#graphicsspo).

`efxAccum` and `efxBlur` read FBO 0, filled by these sections (draw your own scene instead of the image):

<!-- example: efxSource -->
```spo
:::fboBind
id 500
start 0
end 8
enabled 1
layer 1

fFbo 0
fClearScreenBuffer 1
fClearDepthBuffer 1
```

<!-- example: efxSource -->
```spo
:::drawImage
id 501
start 0
end 8
enabled 1
layer 2

fClearScreenBuffer 0
fClearDepthBuffer 0
fFullscreen 1
fFitToContent 0
fFilter 1
sImage /resources/textures/tv.jpg

[shader]
path /resources/shaders/sections/drawImage/drawImage.glsl

[expression:run]
tx:=0;
```

<!-- example: efxSource -->
```spo
:::fboUnbind
id 502
start 0
end 8
enabled 1
layer 3

fClearScreenBuffer 1
fClearDepthBuffer 1
```

## efxAccum

Mixes each frame with the previous ones, leaving trails. The accumulation restarts when the demo enters the section and when time goes back. Pausing keeps the trails; if the accumulation restarts while paused, only the current frame is shown. Bundled shader: `/resources/shaders/sections/efxAccum.glsl`.

| Parameter | Meaning |
|---|---|
| `fClearScreenBuffer` | Clear the color buffer first |
| `fClearDepthBuffer` | Clear the depth buffer first |
| `fFbo` | FBO with the current frame (attachment 0) |

One `[shader]` block and an `[expression:run]` block with:

| Variable | Default | Meaning |
|---|---|---|
| `SourceInfluence` | `0.1` | How much the new frame adds (0 to 1) |
| `AccumInfluence` | `0.05` | How fast the old image fades (0 to 1) |

Both are relative to 60 frames per second. The shader receives `sourceImage`, `accumImage`, `sourceInfluence` and `accumInfluence`.

Example:

<!-- example: efxAccum -->
```spo
:::efxAccum
id 503
start 0
end 8
enabled 1
layer 4

fClearScreenBuffer 1
fClearDepthBuffer 1
fFbo 0

[shader]
path /resources/shaders/sections/efxAccum.glsl

[expression:run]
SourceInfluence:=0.2;
AccumInfluence:=0.2;
```

## efxBlur

Gaussian blur of attachment 0, in alternating horizontal and vertical passes. Bundled shader: `/resources/shaders/sections/efxBlur.glsl`.

| Parameter | Meaning |
|---|---|
| `fClearScreenBuffer` | Clear the color buffer first |
| `fClearDepthBuffer` | Clear the depth buffer first |
| `fFbo` | FBO to blur |

One `[shader]` block and an `[expression:run]` block with `BlurAmount` (default `10`): the number of passes. More passes blur more and cost more. The shader receives `image` and `horizontal`.

Example:

<!-- example: efxBlur -->
```spo
:::efxBlur
id 504
start 0
end 8
enabled 1
layer 4

fClearScreenBuffer 1
fClearDepthBuffer 1
fFbo 0

[shader]
path /resources/shaders/sections/efxBlur.glsl

[expression:run]
BlurAmount:=2 + 18*abs(sin(t));
```

## efxBloom

Blurs the bright parts and adds them on top of the scene. The FBO needs **two** color attachments:

- Attachment 0: the scene.
- Attachment 1: only the bright areas, written by your shader to `layout(location = 1)`.

| Parameter | Meaning |
|---|---|
| `fClearScreenBuffer` | Clear the color buffer first |
| `fClearDepthBuffer` | Clear the depth buffer first |
| `fFbo` | FBO with two attachments |

**Two** `[shader]` blocks, in this order: the blur shader (`efxBloom_blur.glsl`) and the combine shader (`efxBloom_bloom.glsl`), both in `/resources/shaders/sections/`. The combine shader has `bloom` (bloom strength) and `exposure` uniforms.

An `[expression:run]` block with `BlurAmount` (default `10`), the number of blur passes.

Example, with a quad shader that writes both attachments:

<!-- file: pool/shaders/bright_rings.glsl -->
```glsl
#type vertex
#version 450 core

layout(location = 0) in vec3 aPos;
layout(location = 2) in vec2 aTexCoords;

out vec2 uv;

void main()
{
	uv = aTexCoords * 2.0 - 1.0;
	gl_Position = vec4(aPos.xy, 0.0, 1.0);
}

#type fragment
#version 450 core

in vec2 uv;
layout(location = 0) out vec4 FragColor;
layout(location = 1) out vec4 BrightColor;

uniform float t;

void main()
{
	float ring = smoothstep(0.05, 0.0, abs(length(uv) - 0.5 - 0.2 * sin(t)));
	FragColor = vec4(vec3(0.05, 0.05, 0.2) + ring * vec3(1.0, 0.6, 0.2), 1.0);
	BrightColor = vec4(ring * vec3(1.0, 0.6, 0.2), 1.0);
}
```

<!-- example: efxBloom -->
```spo
:::fboBind
id 505
start 0
end 8
enabled 1
layer 1

fFbo 3
fClearScreenBuffer 1
fClearDepthBuffer 1
```

<!-- example: efxBloom -->
```spo
:::drawQuad
id 506
start 0
end 8
enabled 1
layer 2

fClearScreenBuffer 0
fClearDepthBuffer 0

[shader]
path /pool/shaders/bright_rings.glsl
```

<!-- example: efxBloom -->
```spo
:::fboUnbind
id 507
start 0
end 8
enabled 1
layer 3

fClearScreenBuffer 1
fClearDepthBuffer 1
```

<!-- example: efxBloom -->
```spo
:::efxBloom
id 508
start 0
end 8
enabled 1
layer 4

fClearScreenBuffer 1
fClearDepthBuffer 1
fFbo 3

[shader]
path /resources/shaders/sections/efxBloom_blur.glsl

[shader]
path /resources/shaders/sections/efxBloom_bloom.glsl
uniform float bloom v1:=1.0;
uniform float exposure v1:=1.0;

[expression:run]
BlurAmount:=16;
```

## efxFader

Draws a fullscreen color with your shader, usually to fade in or out. It does not read an FBO: it blends over what is on screen. Bundled shader: `/resources/shaders/sections/efxFader.glsl`, which mixes `ColorOrigin` and `ColorDestiny` by `blend`.

No parameters. One `[shader]` block. The section needs `blend` in the script so the alpha has an effect.

Example, fading to black:

<!-- example: efxFader -->
```spo
:::efxFader
id 509
start 0
end 8
enabled 1
layer 10
blend SRC_ALPHA ONE_MINUS_SRC_ALPHA

[shader]
path /resources/shaders/sections/efxFader.glsl
uniform float blend v1:=t/tend;
uniform vec4 ColorOrigin v1:=0; v2:=0; v3:=0; v4:=0;
uniform vec4 ColorDestiny v1:=0; v2:=0; v3:=0; v4:=1;
```

## efxMotionBlur

Blurs each pixel along its motion. The FBO needs the color in attachment 0 and the velocity, in texture coordinates per frame, in attachment 1. The screen is always cleared. Bundled shader: `/resources/shaders/sections/efxMotionBlur.glsl`.

| Parameter | Meaning |
|---|---|
| `fFbo` | FBO with two attachments |
| `fTargetFps` | Reference frame rate. The velocity is multiplied by `current fps / target fps`, so the blur looks the same at any speed |

One `[shader]` block. The shader receives `scene`, `velocity` and `uVelocityScale`.

The scene shader writes the velocity, using the previous-frame matrices that the model sections provide:

<!-- file: pool/shaders/model_velocity.glsl -->
```glsl
#type vertex
#version 450 core

layout(location = 0) in vec3 aPos;

out vec4 vCurrent;
out vec4 vPrevious;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 prev_model;
uniform mat4 prev_view;
uniform mat4 prev_projection;

void main()
{
	vCurrent = projection * view * model * vec4(aPos, 1.0);
	vPrevious = prev_projection * prev_view * prev_model * vec4(aPos, 1.0);
	gl_Position = vCurrent;
}

#type fragment
#version 450 core

in vec4 vCurrent;
in vec4 vPrevious;

layout(location = 0) out vec4 FragColor;
layout(location = 1) out vec4 Velocity;

void main()
{
	vec2 velocity = (vCurrent.xy / vCurrent.w - vPrevious.xy / vPrevious.w) * 0.5;
	FragColor = vec4(0.9, 0.7, 0.3, 1.0);
	Velocity = vec4(velocity, 0.0, 1.0);
}
```

<!-- example: efxMotionBlur -->
```spo
:::fboBind
id 510
start 0
end 8
enabled 1
layer 1

fFbo 3
fClearScreenBuffer 1
fClearDepthBuffer 1
```

<!-- example: efxMotionBlur -->
```spo
:::drawScene
id 511
start 0
end 8
enabled 1
layer 2

fClearDepthBuffer 0
fDisableDepthTest 0
fDisableDepthMask 0
fWireframe 0
fEnableAnimation 0
fAnimationNumber 0
sModel /pool/models/fox.glb

[shader]
path /pool/shaders/model_velocity.glsl

[expression:run]
tx:=sin(t*4); ty:=-0.6; ry:=90;
sx:=0.012; sy:=0.012; sz:=0.012;
```

<!-- example: efxMotionBlur -->
```spo
:::fboUnbind
id 512
start 0
end 8
enabled 1
layer 3

fClearScreenBuffer 1
fClearDepthBuffer 1
```

<!-- example: efxMotionBlur -->
```spo
:::efxMotionBlur
id 513
start 0
end 8
enabled 1
layer 4

fFbo 3
fTargetFps 60

[shader]
path /resources/shaders/sections/efxMotionBlur.glsl
```
