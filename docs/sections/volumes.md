# Volume sections

[Documentation index](../README.md) · [Scripting](../scripting.md)

Volumes are ray marched by the fragment shader inside a cube from -0.5 to 0.5 that your expression places in the scene.

`drawVolume` and `drawVolumeImage` send `model`, `view`, `projection` and `invModel`. To see through the volume use `blend ONE ONE_MINUS_SRC_ALPHA`: the bundled shaders output premultiplied alpha. Their expression variables are `tx`, `ty`, `tz`, `rx`, `ry`, `rz` (degrees), `sx`, `sy`, `sz`, and they need an `[expression:run]` block.

Runtime 3D textures are created from the `volume3d_*` settings of [graphics.spo](../configuration.md#graphicsspo) and are numbered from `0`.

## drawVolume

Draws a procedural volume, or a runtime 3D texture filled by [compute3D](#compute3d). Bundled shaders in `/resources/shaders/sections/drawVolume/`: `drawVolume-simple.glsl`, `drawVolume-spheres.glsl`, `drawVolume-perlin.glsl` (procedural) and `drawVolume-runtimeVolume.glsl` (samples `uniform sampler3D volume`).

| Parameter | Meaning |
|---|---|
| `fClearDepthBuffer` | Clear the depth buffer first |
| `fDisableDepthTest` | Draw without depth test |
| `fDisableDepthMask` | Do not write depth |
| `fWireframe` | Draw as wireframe |
| `fVolumeIndex` | Optional. Runtime 3D texture to bind as `volume` |

One `[shader]` block and an `[expression:run]` block.

Example of a procedural volume:

<!-- example: drawVolume -->
```spo
:::drawVolume
id 700
start 0
end 8
enabled 1
layer 1
blend ONE ONE_MINUS_SRC_ALPHA

fClearDepthBuffer 0
fDisableDepthTest 0
fDisableDepthMask 0
fWireframe 0

[shader]
path /resources/shaders/sections/drawVolume/drawVolume-spheres.glsl
uniform float time v1:=t;
uniform float u_density v1:=10;
uniform vec3 u_colorTint v1:=0.4; v2:=0.8; v3:=1;

[expression:run]
ry:=t*20;
```

## compute3D

Runs a compute shader that writes into a runtime 3D texture. The shader declares it as `layout(r16f, binding = 0) uniform image3D volume;`, with the format matching `volume3d_format`. Bundled shaders in `/resources/shaders/sections/compute3D/`: `metaballs.glsl`, `mandelbub.glsl`, `mengerSponge.glsl` and `compute3D.glsl`.

| Parameter | Meaning |
|---|---|
| `fVolumeIndex` | Runtime 3D texture to write |
| `fEveryFrame` | `1` runs every frame, `0` only when the demo [enters the section](../scripting.md#section-state) |

One `[shader]` block with a `#type compute` shader. The number of work groups is computed from the texture size and the shader's local size. There is no expression block.

Draw the result with `drawVolume` on a **higher layer**. Example:

<!-- example: compute3D -->
```spo
:::compute3D
id 701
start 0
end 8
enabled 1
layer 1

fVolumeIndex 0
fEveryFrame 1

[shader]
path /resources/shaders/sections/compute3D/metaballs.glsl
uniform float TIME v1:=t*2;
```

<!-- example: compute3D -->
```spo
:::drawVolume
id 702
start 0
end 8
enabled 1
layer 2
blend ONE ONE_MINUS_SRC_ALPHA

fClearDepthBuffer 0
fDisableDepthTest 0
fDisableDepthMask 0
fWireframe 0
fVolumeIndex 0

[shader]
path /resources/shaders/sections/drawVolume/drawVolume-runtimeVolume.glsl
uniform float density v1:=20;

[expression:run]
rx:=20; ry:=t*30;
```

## drawVolumeImage

Loads every image of a folder, in file name order, as the slices of a 3D texture (for example a CT scan). All images must have the same size. Bundled shaders in `/resources/shaders/sections/drawVolumeImage/`: `drawVolumeImage.glsl` and `drawVolumeImage-colorfun.glsl`.

| Parameter | Meaning |
|---|---|
| `fClearDepthBuffer` | Clear the depth buffer first |
| `fDisableDepthTest` | Draw without depth test |
| `fDisableDepthMask` | Do not write depth |
| `fWireframe` | Draw as wireframe |
| `fFilter` | Bilinear filtering |
| `sFolder` | Folder with the slices |
| `sExtension` | Image extension, without the dot |

One `[shader]` block and an `[expression:run]` block. Extra constants: `texWidth`, `texHeight`. The texture is sent as `uniform sampler3D uVolumeTex`.

The bundled shader also uses `u_colorTint` and `u_densityScale`: voxels where `value * u_densityScale` is below 2 are transparent, with values from 0 to 1. 16-bit scans often use only a small part of that range, so they need a large scale (the example uses 200, suited to a 16-bit CT scan; 8-bit images need about 5). If nothing shows, raise it.

Example:

<!-- example: drawVolumeImage -->
```spo
:::drawVolumeImage
id 703
start 0
end 8
enabled 1
layer 1
blend ONE ONE_MINUS_SRC_ALPHA

fClearDepthBuffer 0
fDisableDepthTest 0
fDisableDepthMask 0
fWireframe 0
fFilter 1
sFolder /pool/volumes/head
sExtension png

[shader]
path /resources/shaders/sections/drawVolumeImage/drawVolumeImage.glsl
uniform float u_densityScale v1:=200;
uniform vec3 u_colorTint v1:=1; v2:=0.9; v3:=0.8;

[expression:run]
rx:=90; rz:=t*20;
```
