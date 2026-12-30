# Particle sections

[Documentation index](../README.md) · [Scripting](../scripting.md)

Every particle is a point that a geometry shader turns into a small textured square. These sections do not write to the depth buffer, and additive blending (`blend SRC_ALPHA ONE`) usually looks best.

Each section has a bundled shader in `/resources/shaders/sections/<section name>/`. Copy it to customize it. The attribute locations are listed in the [Vertex layout](../../README.md#vertex-layout).

There are two families:

- **Static systems** (`drawParticles*`, `drawParticleMorphing`): the particles are created once and the shader animates them.
- **Emitters** (`drawEmitter*`): a transform feedback shader updates the particles on the GPU every frame. They need **two** shader blocks: first update, then billboard (drawing).

Common positioning variables:

| Variable | Default | Meaning |
|---|---|---|
| `tx`, `ty`, `tz` | `0` | Translation of the system |
| `rx`, `ry`, `rz` | `0` | Rotation in degrees |
| `sx`, `sy`, `sz` | `1` | Scale |

The static shaders receive `m4ViewModel` and `m4Projection`. The emitter billboard shaders receive `model`, `view` and `projection`.

The bundled billboard shaders use two uniforms that you set in the shader block: `uniform float fParticleSize` and `uniform sampler2D partTexture <image>`.

All particle sections need an `[expression:run]` block.

## Emitter state

The particles of `drawEmitterScene` and `drawEmitterSpline` exist only on the GPU and are simulated frame by frame, so they cannot be rebuilt for an arbitrary time:

- They start empty when the demo enters the section, and after a jump in time: a loop, or a seek of more than one second or backwards while playing.
- They only move while the demo is playing. Pausing freezes them and resuming continues from there.
- While paused, a seek of more than one second also empties them.

`drawEmitterSceneEx` has no such state: its particles depend only on `particleSystemTime`.

## drawParticles

Creates a fixed number of particles. The expression runs once per particle at load time, to set its starting data.

| Parameter | Meaning |
|---|---|
| `fParticles` | Number of particles |

One `[shader]` block. Expression variables:

| Variable | Meaning |
|---|---|
| `nP`, `nPart` | Index of the particle and total number. During loading, `nP` is one behind for every particle after the first |
| `px`, `py`, `pz` | Initial position |
| `cr`, `cg`, `cb`, `ca` | Initial color |
| `pLife` | Life value, passed to the shader |
| `tx` ... `sz` | Position of the whole system, evaluated every frame |

Example:

<!-- example: drawParticles -->
```spo
:::drawParticles
id 600
start 0
end 8
enabled 1
layer 1
blend SRC_ALPHA ONE

fParticles 5000

[shader]
path /resources/shaders/sections/drawParticles/drawParticles.glsl
uniform float fParticleSize v1:=0.02;
uniform sampler2D partTexture /resources/textures/dust.png

[expression:run]
px:=sin(nP*0.37)*nP/nPart; py:=cos(nP*0.53)*nP/nPart; pz:=sin(nP*0.11)*0.5;
cr:=nP/nPart; cg:=0.6; cb:=1;
ry:=t*30;
```

## drawParticlesImage

Creates one emitter particle per pixel of an image, on a grid from -1 to 1 and with the pixel color, plus optional extra particles per pixel. Use small images. The bundled shader draws only the pixel particles (also in `drawParticlesFbo`): extra particles need your own shader.

| Parameter | Meaning |
|---|---|
| `fFitToContent` | Keep the image aspect ratio |
| `fParticlesPerEmitter` | Extra particles per pixel, `0` for none |
| `fParticleLifetime` | Life value of the extra particles |
| `sImage` | Image file |

One `[shader]` block. Expression variables: `tx` ... `sz`, `nE` (emitter index), `imageWidth`, `imageHeight`, `particlesNumber`.

Example:

<!-- example: drawParticlesImage -->
```spo
:::drawParticlesImage
id 601
start 0
end 8
enabled 1
layer 1
blend SRC_ALPHA ONE

fFitToContent 1
fParticlesPerEmitter 0
fParticleLifetime 1
sImage /resources/textures/tv.jpg

[shader]
path /resources/shaders/sections/drawParticlesImage/drawParticlesImage.glsl
uniform float fParticleSize v1:=1/150;
uniform sampler2D partTexture /resources/textures/dust.png

[expression:run]
ry:=20*sin(t);
```

## drawParticlesScene

Creates one emitter on every unique vertex of a model, plus extra particles per emitter.

| Parameter | Meaning |
|---|---|
| `fParticlesPerEmitter` | Extra particles per vertex |
| `fParticleLifetime` | Life value of the extra particles |
| `sModel` | Model file |

One `[shader]` block. Expression variables: `tx` ... `sz` and `nE`. The shader also receives `iNumParticlesPerEmitter`. The bundled shader has `fTime` and `fRandomnessFactor` uniforms.

Example:

<!-- example: drawParticlesScene -->
```spo
:::drawParticlesScene
id 602
start 0
end 8
enabled 1
layer 1
blend SRC_ALPHA ONE

fParticlesPerEmitter 2
fParticleLifetime 2
sModel /pool/models/fox.glb

[shader]
path /resources/shaders/sections/drawParticlesScene/drawParticlesScene.glsl
uniform float fTime v1:=t;
uniform float fRandomnessFactor v1:=0.1;
uniform float fParticleSize v1:=0.02;
uniform sampler2D partTexture /resources/textures/dust.png

[expression:run]
ty:=-0.6; ry:=60+t*20;
sx:=0.015; sy:=0.015; sz:=0.015;
```

## drawParticlesFbo

Like [drawParticlesImage](#drawparticlesimage), but the positions come from an FBO: there is one emitter per FBO pixel and its color is read from the FBO every frame. Use a small FBO, such as FBO 22 (128x128) in the bundled configuration.

| Parameter | Meaning |
|---|---|
| `fFbo` | FBO number |
| `fAttachment` | Color attachment |
| `fFitToContent` | Keep the FBO aspect ratio |
| `fParticlesPerEmitter` | Extra particles per pixel |
| `fParticleLifetime` | Life value of the extra particles |

One `[shader]` block. Expression variables: `tx` ... `sz`, `nE`, `fboWidth`, `fboHeight`, `particlesNumber`. The shader receives the FBO as `screenTexture`, and the color attribute holds the pixel coordinates.

Example. The first three sections draw an image into FBO 22:

<!-- example: drawParticlesFbo -->
```spo
:::fboBind
id 603
start 0
end 8
enabled 1
layer 1

fFbo 22
fClearScreenBuffer 1
fClearDepthBuffer 1
```

<!-- example: drawParticlesFbo -->
```spo
:::drawImage
id 604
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

<!-- example: drawParticlesFbo -->
```spo
:::fboUnbind
id 605
start 0
end 8
enabled 1
layer 3

fClearScreenBuffer 1
fClearDepthBuffer 1
```

<!-- example: drawParticlesFbo -->
```spo
:::drawParticlesFbo
id 606
start 0
end 8
enabled 1
layer 4
blend SRC_ALPHA ONE

fFbo 22
fAttachment 0
fFitToContent 0
fParticlesPerEmitter 0
fParticleLifetime 1

[shader]
path /resources/shaders/sections/drawParticlesFbo/drawParticlesFbo.glsl
uniform float fParticleSize v1:=0.02;
uniform sampler2D partTexture /resources/textures/dust.png

[expression:run]
ry:=20*sin(t);
```

## drawParticleMorphing

Moves particles from the surface of one model to the surface of another. The particles use the model vertices first and, if more are needed, random points on the triangles.

| Parameter | Meaning |
|---|---|
| `fParticles` | Number of particles |
| `fDuration` | Morph time in seconds, from the section start |
| `sSource` | Source model |
| `sDestination` | Destination model |

One `[shader]` block. Expression variables: `tx` ... `sz`, applied to both models. The shader receives `fProgress` (0 to 1), `fDuration` and `iNumParticles`; the destination position is in the randomness attribute. The bundled shader has an `fEasing` uniform (`0` linear, higher values ease in and out).

Example:

<!-- example: drawParticleMorphing -->
```spo
:::drawParticleMorphing
id 607
start 0
end 8
enabled 1
layer 1
blend SRC_ALPHA ONE

fParticles 8000
fDuration 6
sSource /pool/models/fox.glb
sDestination /pool/models/man.glb

[shader]
path /resources/shaders/sections/drawParticleMorphing/drawParticleMorphing.glsl
uniform float fEasing v1:=1;
uniform float fParticleSize v1:=0.02;
uniform sampler2D partTexture /resources/textures/dust.png

[expression:run]
ty:=-0.6; ry:=60;
sx:=0.015; sy:=0.015; sz:=0.015;
```

## drawEmitterScene

Puts an emitter on every unique vertex of a model. Each emitter creates a particle every `fEmissionTime` seconds, moving along the vertex normal.

| Parameter | Meaning |
|---|---|
| `fEmissionTime` | Seconds between particles, greater than 0 |
| `fParticleLifetime` | Seconds each particle lives |
| `sModel` | Model file |

Two `[shader]` blocks (update, billboard). Expression variables:

| Variable | Default | Meaning |
|---|---|---|
| `partSpeed` | `1` | Speed of the simulation |
| `partRandomness` | `0` | Random change of direction |
| `forceX`, `forceY`, `forceZ` | `0` | Acceleration of the particles |
| `colorR`, `colorG`, `colorB` | `1` | Color of new particles |
| `velX`, `velY`, `velZ` | `0` | Accepted but not used |
| `nE`, `TnE` | | Emitter index and number of emitters |
| `tx` ... `sz` | | Position of the system |

Memory grows with `emitters * lifetime / emission time`. The particles only move while the demo is playing.

Example:

<!-- example: drawEmitterScene -->
```spo
:::drawEmitterScene
id 608
start 0
end 8
enabled 1
layer 1
blend SRC_ALPHA ONE

fEmissionTime 0.2
fParticleLifetime 1
sModel /pool/models/fox.glb

[shader]
path /resources/shaders/sections/drawEmitterScene/update.glsl

[shader]
path /resources/shaders/sections/drawEmitterScene/billboard.glsl
uniform float fParticleSize v1:=0.03;
uniform sampler2D partTexture /resources/textures/dust.png

[expression:run]
ty:=-0.6; ry:=60;
sx:=0.015; sy:=0.015; sz:=0.015;
partRandomness:=0.5;
forceY:=1;
colorR:=1; colorG:=0.5; colorB:=0.2;
```

## drawEmitterSceneEx

Like `drawEmitterScene`, with a fixed number of particles per emitter. The update shader computes their state from a time that you control.

| Parameter | Meaning |
|---|---|
| `fParticlesPerEmitter` | Particles created for each vertex |
| `fParticleLifetime` | Seconds each particle lives |
| `sModel` | Model file |

Two `[shader]` blocks (update, billboard). Expression variables:

| Variable | Default | Meaning |
|---|---|---|
| `particleSystemTime` | `0` | Time of the simulation, usually `t` |
| `partRandomness` | `0.5` | Random factor |
| `forceX`, `forceY`, `forceZ` | `0, 1, 0` | Force |
| `colorR`, `colorG`, `colorB` | `1` | Color |
| `nE`, `TnE` | | Emitter index and number of emitters |
| `tx` ... `sz` | | Position of the system |

Example:

<!-- example: drawEmitterSceneEx -->
```spo
:::drawEmitterSceneEx
id 609
start 0
end 8
enabled 1
layer 1
blend SRC_ALPHA ONE

fParticlesPerEmitter 4
fParticleLifetime 2
sModel /pool/models/fox.glb

[shader]
path /resources/shaders/sections/drawEmitterSceneEx/update.glsl

[shader]
path /resources/shaders/sections/drawEmitterSceneEx/billboard.glsl
uniform float fParticleSize v1:=0.03;
uniform sampler2D partTexture /resources/textures/dust.png

[expression:run]
particleSystemTime:=t;
ty:=-0.6; ry:=60;
sx:=0.015; sy:=0.015; sz:=0.015;
colorR:=0.3; colorG:=1; colorB:=0.5;
```

## drawEmitterSpline

One emitter that travels along a [spline](../scripting.md#spline-files) with 3 columns (x, y, z), leaving a trail of particles.

| Parameter | Meaning |
|---|---|
| `fSplineTime` | Seconds to run the whole spline. `0` uses the section duration |
| `fSplineLoop` | `1` repeats the spline |
| `fEmissionTime` | Seconds between particles, greater than 0 |
| `fParticleLifetime` | Seconds each particle lives |
| `spline` | Spline file |

Two `[shader]` blocks (update, billboard). Expression variables: `partSpeed`, `partRandomness`, `forceX`, `forceY`, `forceZ`, `colorR`, `colorG`, `colorB`, `velX`, `velY`, `velZ` (not used) and `tx` ... `sz`, as in [drawEmitterScene](#drawemitterscene).

Example, with the [path spline](../scripting.md#spline-files):

<!-- example: drawEmitterSpline -->
```spo
:::drawEmitterSpline
id 610
start 0
end 8
enabled 1
layer 1
blend SRC_ALPHA ONE

fSplineTime 4
fSplineLoop 1
fEmissionTime 0.01
fParticleLifetime 1.5
spline /pool/splines/path.spline

[shader]
path /resources/shaders/sections/drawEmitterSpline/update.glsl

[shader]
path /resources/shaders/sections/drawEmitterSpline/billboard.glsl
uniform float fParticleSize v1:=0.04;
uniform sampler2D partTexture /resources/textures/dust.png

[expression:run]
partRandomness:=0.3;
colorR:=1; colorG:=1; colorB:=0.3;
```
