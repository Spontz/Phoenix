# Images and quads

[Documentation index](../README.md) · [Scripting](../scripting.md)

These sections draw a rectangle (quad) with a shader. Quad shaders read the position from location 0 and the texture coordinates from location 2 (see [Vertex layout](../../README.md#vertex-layout)).

`drawImage`, `drawVideo` and [drawFbo2](framebuffers.md#drawfbo2) can draw **fullscreen** or place the quad in the 3D scene:

| Variable | Default | Meaning |
|---|---|---|
| `tx`, `ty`, `tz` | `0` | Position |
| `rx`, `ry`, `rz` | `0` | Rotation in degrees |
| `sx`, `sy`, `sz` | `1` | Size: `sx` sets the height (`2*sx` world units) and `sx/sy` the width to height ratio |

The position variables only apply when `fFullscreen` is `0`. With `fFitToContent 1` the content keeps its aspect ratio; with `0` it is stretched.

These sections send `model`, `view`, `projection` and `screenTexture` (the image, video frame or FBO) to the shader.

The quad sections (these three, `drawQuad` and `drawFbo`) neither test nor write depth, also when placed in the 3D scene. Only the `layer` decides what is on top: a placed quad is never hidden by a model on a lower layer, and depth based effects treat it as background.

## drawImage

Draws an image. The bundled shader is `/resources/shaders/sections/drawImage/drawImage.glsl`.

| Parameter | Meaning |
|---|---|
| `fClearScreenBuffer` | Clear the color buffer first |
| `fClearDepthBuffer` | Clear the depth buffer first |
| `fFullscreen` | `1` covers the screen, `0` uses the position variables |
| `fFitToContent` | Keep the image aspect ratio |
| `fFilter` | Bilinear filtering |
| `sImage` | Image file |

One `[shader]` block and an `[expression:run]` block. Extra constants: `texWidth`, `texHeight`.

Example:

<!-- example: drawImage -->
```spo
:::drawImage
id 300
start 0
end 8
enabled 1
layer 1
blend SRC_ALPHA ONE_MINUS_SRC_ALPHA

fClearScreenBuffer 0
fClearDepthBuffer 1
fFullscreen 0
fFitToContent 1
fFilter 1
sImage /resources/textures/tv.jpg

[shader]
path /resources/shaders/sections/drawImage/drawImage.glsl

[expression:run]
tx:=0; ty:=0.2*sin(t*2); tz:=0;
rz:=10*sin(t);
sx:=0.7; sy:=0.7;
```

## drawVideo

Plays a video, looping when the section is longer than the file. The frame follows the section time, so pausing and seeking work. The bundled shader is `/resources/shaders/sections/drawVideo.glsl`.

| Parameter | Meaning |
|---|---|
| `fClearScreenBuffer` | Clear the color buffer first |
| `fClearDepthBuffer` | Clear the depth buffer first |
| `fFullscreen` | `1` covers the screen, `0` uses the position variables |
| `fFitToContent` | Keep the video aspect ratio |
| `sVideo` | Video file |

One `[shader]` block and an `[expression:run]` block. Extra constants: `vidWidth`, `vidHeight`.

Example:

<!-- example: drawVideo -->
```spo
:::drawVideo
id 301
start 0
end 8
enabled 1
layer 1

fClearScreenBuffer 1
fClearDepthBuffer 1
fFullscreen 1
fFitToContent 1
sVideo /pool/videos/intro.mp4

[shader]
path /resources/shaders/sections/drawVideo.glsl

[expression:run]
tx:=0;
```

## drawQuad

Runs a shader on a fullscreen quad: procedural graphics, or post-processing of an FBO.

| Parameter | Meaning |
|---|---|
| `fClearScreenBuffer` | Clear the color buffer first |
| `fClearDepthBuffer` | Clear the depth buffer first |

One `[shader]` block. There is no expression block: animate with `uniform` lines or the engine uniforms.

Example, with a procedural shader:

<!-- file: pool/shaders/plasma.glsl -->
```glsl
#type vertex
#version 450 core

layout(location = 0) in vec3 aPos;
layout(location = 2) in vec2 aTexCoords;

out vec2 uv;

void main()
{
	uv = aTexCoords;
	gl_Position = vec4(aPos.xy, 0.0, 1.0);
}

#type fragment
#version 450 core

in vec2 uv;
out vec4 FragColor;

uniform float t;		// Filled by the engine
uniform float speed;

void main()
{
	float v = sin(uv.x * 10.0 + t * speed) + sin(uv.y * 8.0 - t);
	FragColor = vec4(0.5 + 0.5 * sin(vec3(v, v + 2.0, v + 4.0)), 1.0);
}
```

<!-- example: drawQuad -->
```spo
:::drawQuad
id 302
start 0
end 8
enabled 1
layer 1

fClearScreenBuffer 0
fClearDepthBuffer 0

[shader]
path /pool/shaders/plasma.glsl
uniform float speed v1:=1+beat;
```

To post-process a scene drawn into an FBO, see [framebuffers](framebuffers.md) and the [post-processing shaders](../shaders.md#post-processing).

## drawSkybox

Draws a cubemap around the camera with the engine's skybox shader. The camera position is ignored, so it looks infinitely far away. It does not write to the depth buffer, so depth based effects treat it as background.

| Parameter | Meaning |
|---|---|
| `fClearDepthBuffer` | Clear the depth buffer first |
| `fWireframe` | Draw as wireframe |
| `sRight`, `sLeft`, `sTop`, `sBottom`, `sFront`, `sBack` | The six faces, **in this order** |

An `[expression:run]` block is required, with `rx`, `ry`, `rz` (rotation in degrees) and `sx`, `sy`, `sz` (cube size).

Example:

<!-- example: drawSkybox -->
```spo
:::drawSkybox
id 303
start 0
end 8
enabled 1
layer 1

fClearDepthBuffer 1
fWireframe 0
sRight /pool/skybox/lake/right.jpg
sLeft /pool/skybox/lake/left.jpg
sTop /pool/skybox/lake/top.jpg
sBottom /pool/skybox/lake/bottom.jpg
sFront /pool/skybox/lake/front.jpg
sBack /pool/skybox/lake/back.jpg

[expression:run]
ry:=t*5;
sx:=10; sy:=10; sz:=10;
```
