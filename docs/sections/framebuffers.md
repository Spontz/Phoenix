# Framebuffer sections

[Documentation index](../README.md) · [Scripting](../scripting.md)

A framebuffer object (FBO) is an off-screen image. The usual chain is:

1. `fboBind` (low layer): everything that follows is drawn into FBO `N`.
2. The scene sections.
3. `fboUnbind`: back to the screen.
4. A section that reads FBO `N`: `drawFbo`, `drawFbo2`, `drawQuad` with `uniform sampler2D name fboN`, or an [effect](effects.md).

The 25 FBOs, `0` to `24`, are defined in [graphics.spo](../configuration.md#graphicsspo), with their size, format and number of color attachments.

## Viewing the FBOs

In debug mode (`debug 1`), key `3` shows one FBO ("Fbo detail") and key `4` all of them ("Fbo grid"). The arrows go through the color attachments and the **depth buffer**, which every FBO has (in a `DEPTH` FBO it is also attachment `0`).

The depth view stretches the range of depths written in each FBO, from dark (near) to light (far), on a logarithmic distance scale; blue means nothing was written. Hover over an image to read the lowest and highest values. "Raw values" shows them as stored instead, from black (`0`) to white (`1`): with a perspective camera they are usually all close to `1`.

## fboBind

Starts drawing into an FBO.

| Parameter | Meaning |
|---|---|
| `fFbo` | FBO number, `0` to `24` |
| `fClearScreenBuffer` | Clear the color buffers of the FBO |
| `fClearDepthBuffer` | Clear the depth buffer of the FBO |

Example. The `drawImage` section fills the FBO; draw your own scene instead:

<!-- example: fboChain -->
```spo
:::fboBind
id 400
start 0
end 8
enabled 1
layer 1

fFbo 0
fClearScreenBuffer 1
fClearDepthBuffer 1
```

<!-- example: fboChain -->
```spo
:::drawImage
id 401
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

## fboUnbind

Goes back to drawing on the screen.

| Parameter | Meaning |
|---|---|
| `fClearScreenBuffer` | Clear the screen color buffer |
| `fClearDepthBuffer` | Clear the screen depth buffer |

Example:

<!-- example: fboChain -->
```spo
:::fboUnbind
id 402
start 0
end 8
enabled 1
layer 3

fClearScreenBuffer 1
fClearDepthBuffer 1
```

## drawFbo

Draws one attachment of an FBO over the whole screen.

| Parameter | Meaning |
|---|---|
| `fFbo` | FBO number |
| `fAttachment` | Color attachment, from `0` |
| `fClearScreenBuffer` | Clear the color buffer first |
| `fClearDepthBuffer` | Clear the depth buffer first |

Example, completing the chain above:

<!-- example: fboChain -->
```spo
:::drawFbo
id 403
start 0
end 8
enabled 1
layer 4

fFbo 0
fAttachment 0
fClearScreenBuffer 0
fClearDepthBuffer 0
```

## drawFbo2

Like [drawImage](images-and-quads.md#drawimage), but the texture is an FBO attachment: use your own shader and, optionally, place the quad in 3D. The bundled shader is `/resources/shaders/sections/drawFbo2/drawFbo2.glsl`; the [post-processing shaders](../shaders.md#post-processing) that only read `iChannel0` work too, such as `post_electroscopia` for a reveal transition.

| Parameter | Meaning |
|---|---|
| `fFbo` | FBO number |
| `fAttachment` | Color attachment |
| `fClearScreenBuffer` | Clear the color buffer first |
| `fClearDepthBuffer` | Clear the depth buffer first |
| `fFullscreen` | `1` covers the screen, `0` uses the [position variables](images-and-quads.md) |
| `fFitToContent` | Keep the FBO aspect ratio |
| `fFilter` | `1` bilinear filtering, `0` no filtering (pixelated). It applies to this section only, whatever `fbo_N_useFilter` says |

One `[shader]` block and an `[expression:run]` block. Extra constants: `fboWidth`, `fboHeight`. The FBO is sent as `screenTexture`.

Example: use it instead of `drawFbo` in the chain above.

<!-- example: drawFbo2 -->
```spo
:::drawFbo2
id 404
start 0
end 8
enabled 1
layer 4

fFbo 0
fAttachment 0
fClearScreenBuffer 1
fClearDepthBuffer 1
fFullscreen 0
fFitToContent 1
fFilter 1

[shader]
path /resources/shaders/sections/drawFbo2/drawFbo2.glsl

[expression:run]
ry:=25*sin(t);
sx:=0.6; sy:=0.6;
```
