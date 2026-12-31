# How Phoenix works

[Documentation index](README.md)

This page explains the ideas behind the engine. You do not need to know graphics programming to follow it.

## What is Phoenix?

Phoenix plays **demos**: music videos that are not recorded, but drawn live by your graphics card while you watch them.

A game engine decides for you how a scene is drawn. Phoenix does not. You tell it **what to do, when, and in which order**, using small text files. Each of those files is a **section**.

## A few words first

| Word | Meaning |
|---|---|
| **Frame** | One still picture. The engine draws many per second (usually 60 or more) and you see movement |
| **Shader** | A small program that runs on the graphics card and decides where things go and what color they are |
| **Texture** | An image kept in the graphics card, so that shaders can read it |
| **Screen** | The window you see |
| **FBO** (framebuffer object) | A hidden screen: you can draw into it and use the result later as a texture |
| **Depth buffer** | Next to the colors, it keeps how far each pixel is, so near objects hide far ones |

## Sections: the building blocks

A demo is a folder. Every `.spo` file in it is one section: one thing to do during a period of time.

```
data/
  config/       settings: window, FBOs, start and end of the demo
  resources/    shaders and textures that ship with the engine
  pool/         your own models, images, music and shaders
  intro.spo     one section per file
  car.spo
```

This section draws a 3D model:

```spo
:::drawScene            <- what to do
id 12                   <- a name for this section
start 0                 <- first second it runs
end 20                  <- last second it runs
enabled 1               <- 0 switches it off
layer 3                 <- position in the drawing order

...                     <- settings of this kind of section: model file, shader, animation
```

There are sections for most jobs:

| To... | Use |
|---|---|
| Draw 3D models | [drawScene and drawSceneMatrix*](sections/models.md) |
| Draw images, videos, backgrounds, or run a shader on the whole screen | [drawImage, drawVideo, drawSkybox, drawQuad](sections/images-and-quads.md) |
| Draw into a hidden screen and use it later | [fboBind, fboUnbind, drawFbo, drawFbo2](sections/framebuffers.md) |
| Add effects such as bloom, blur or trails | [efx sections](sections/effects.md) |
| Create particles | [drawParticles* and drawEmitter*](sections/particles.md) |
| Draw smoke, clouds or volumes | [drawVolume, compute3D](sections/volumes.md) |
| Move the camera and the lights | [cameraFPS, cameraTarget, light](sections/cameras-and-lights.md) |
| Play music, share values between sections | [sound, setExpression](sections/other.md) |

## The timeline

Each section has its own `start` and `end`, so the demo is a set of tracks, like in a video editor. Several sections run at the same time:

```
seconds      0         10        20        30        40
             |---------|---------|---------|---------|
sound        [=========================================]
drawQuad     [===================]                        background
drawScene         [==============]                        a model
drawScene                        [===================]    another model
efxFader                       [===]                      fade between both
```

## What happens in one frame

Before the demo starts, the engine **loads** the models, images and shaders of the sections once, and shows a loading screen while it does.

Then it repeats this for every frame:

1. **Advance the clock** of the demo.
2. **Pick the sections** that are enabled and whose `start` to `end` range includes the current time.
3. **Sort them by `layer`**, from the lowest to the highest. Sections with the same layer run in the order they were loaded, so give each step its own layer.
4. **Prepare the new ones**: a section that has just started is reset (this also happens after a seek or a loop).
5. **Clear the screen** to black.
6. **Run the sections one by one**, in order.
7. Draw the debug panels on top (in debug mode) and **show the picture**.

Step 6 is the important one. The engine has no drawing pipeline of its own: **your sections, in the order of their layers, are the pipeline**.

## Building a pipeline

Think of painting: what you paint last covers what was there. We are going to build this picture in five steps.

<p align="center"><img src="../img/screenshots/comic.jpg" alt="A car with a comic book look on an orange background" width="80%"></p>

| Layer | Section | What it does |
|---|---|---|
| 1 | `fboBind` | "From now on, draw into hidden screen number 0" |
| 2 | `drawQuad` | Paints the background |
| 3 | `drawScene` | Draws the car on top |
| 4 | `fboUnbind` | "Draw on the real screen again" |
| 5 | `drawQuad` | Reads the hidden screen and repaints it as a comic |

### Layer 1: draw into a hidden screen

To apply an effect to the whole picture, we first need the picture somewhere we can read it from. That is an FBO.

<!-- example: pipeline -->
```spo
:::fboBind
id 10
start 0
end 20
enabled 1
layer 1

fFbo 0
fClearScreenBuffer 1
fClearDepthBuffer 1
```

The last two lines erase the hidden screen at the start of every frame. An FBO keeps its content until you erase it.

### Layer 2: the background

A `drawQuad` section runs a shader over the whole screen. This one paints a gradient:

<!-- file: pool/shaders/background.glsl -->
```glsl
#type vertex
#version 460 core

layout(location = 0) in vec3 aPos;
layout(location = 2) in vec2 aTexCoords;

out vec2 uv;

void main()
{
	uv = aTexCoords;
	gl_Position = vec4(aPos.xy, 0.0, 1.0);
}

#type fragment
#version 460 core

in vec2 uv;
out vec4 FragColor;

uniform vec3 tint;

void main()
{
	FragColor = vec4(mix(vec3(1.0, 0.9, 0.5), tint, uv.y), 1.0);
}
```

<!-- example: pipeline -->
```spo
:::drawQuad
id 11
start 0
end 20
enabled 1
layer 2

fClearScreenBuffer 0
fClearDepthBuffer 0

[shader]
path /pool/shaders/background.glsl
uniform vec3 tint v1:=1; v2:=0.55; v3:=0.25;
```

<p align="center"><img src="../img/screenshots/step1_background.jpg" alt="Orange gradient" width="60%"></p>

### Layer 3: the model

`drawScene` draws a 3D model with a shader. `model_mega_material` ships with the engine and shows the materials of the model. Put your own model in `pool/models/`.

<!-- example: pipeline -->
```spo
:::drawScene
id 12
start 0
end 20
enabled 1
layer 3

fClearDepthBuffer 0
fDisableDepthTest 0
fDisableDepthMask 0
fWireframe 0
fEnableAnimation 1
fAnimationNumber 0
sModel /pool/models/car.glb

[shader]
path /resources/shaders/sections/drawScene/model_mega_material.glsl

[expression:run]
AnimationTime:=t;
CameraNumber:=1;
```

The `[expression:run]` block is calculated while the section runs. Here `t` is the number of seconds since the section started, so the animation plays. `CameraNumber` picks a camera saved inside the model file; use `-1` to use the camera of the engine.

<p align="center"><img src="../img/screenshots/step2_model.jpg" alt="The car over the gradient" width="60%"></p>

While drawing the model, the graphics card also fills the depth buffer. This is what it looks like, with near pixels brighter:

<p align="center"><img src="../img/screenshots/step3_depth.jpg" alt="Depth of the car in grey tones" width="60%"></p>

### Layer 4: back to the screen

<!-- example: pipeline -->
```spo
:::fboUnbind
id 13
start 0
end 20
enabled 1
layer 4

fClearScreenBuffer 1
fClearDepthBuffer 1
```

The screen is still black: everything went to the hidden screen.

### Layer 5: the effect

A second `drawQuad` reads the hidden screen, both its colors (`fbo0`) and its depth (`ATTACHMENT:DEPTH`), and paints the result. This comic shader ships with the engine; it uses the depth to know where to draw the ink lines.

<!-- example: pipeline -->
```spo
:::drawQuad
id 14
start 0
end 20
enabled 1
layer 5

fClearScreenBuffer 0
fClearDepthBuffer 0

[shader]
path /resources/shaders/postprocessing/post_comic.glsl
uniform sampler2D iChannel0 fbo0
uniform sampler2D iChannel1 fbo0 ATTACHMENT:DEPTH
```

That is the whole pipeline. Changing the look is changing one line: try `post_hologram.glsl` instead. There are [many more effects](shaders.md#post-processing).

<p align="center">
  <img src="../img/screenshots/hologram.jpg" alt="The car as a hologram" width="49%">
  <img src="../img/screenshots/depth_of_field.jpg" alt="Cockpit with depth of field" width="49%">
</p>

### Order matters

- If the background had layer 4 or higher than the model, it would paint over it.
- If `fboUnbind` came before the model, the model would go straight to the screen, without the effect.
- With `blend` (see [blending](scripting.md#blending)) a section is mixed with what is already there, instead of replacing it.

You can chain as many steps as you like: draw into FBO 0, filter it into FBO 1, filter that into FBO 2, and combine them on the screen. There are 25 FBOs, numbered 0 to 24.

## Making things move

- **Expressions** change numbers over time, such as `ry:=t*30;` to turn an object 30 degrees per second.
- **Shader values** can be expressions too: `uniform float glow v1:=sin(t);`.
- **Music**: a `sound` section plays a song, and `beat` rises on each beat, so things can jump with the music.
- **Cameras and lights** are sections as well. Give them a lower layer than the things that use them.

See [Scripting](scripting.md) for all the details.

## Looking inside the engine

With `debug 1` in [control.spo](configuration.md#controlspo), a menu lets you watch the pipeline while it runs. Each panel also has a key.

<p align="center"><img src="../img/screenshots/engine_menu.jpg" alt="Menu with the list of panels and their keys" width="80%"></p>

**Which sections are running** (key `5`; `6` for sound). The list is in the order they run, and each one opens to show its details.

<p align="center"><img src="../img/screenshots/engine_sections.jpg" alt="Demo information and the stack of running sections" width="80%"></p>

**What is in each hidden screen** (key `4` for all the FBOs, `3` for one). This is the best way to find out which step of your pipeline is wrong.

<p align="center"><img src="../img/screenshots/engine_fbos.jpg" alt="Grid with the 25 FBOs, each with a different effect" width="80%"></p>

The arrows go through the color images and the depth buffer:

<p align="center"><img src="../img/screenshots/engine_depth.jpg" alt="FBO detail window showing the depth buffer" width="80%"></p>

**The music** (key `7`): the spectrum, the beat and the low, mid and high levels.

<p align="center"><img src="../img/screenshots/engine_sound.jpg" alt="Spectrum analyzer" width="80%"></p>

**Speed and settings** (key `2` for the time of each frame, `8` for the settings).

<p align="center"><img src="../img/screenshots/engine_stats.jpg" alt="Frame time graph and settings window" width="80%"></p>

**Memory** (key `F6`): what is loaded, and how much memory it takes.

<p align="center"><img src="../img/screenshots/engine_memory.jpg" alt="Internal memory window" width="80%"></p>

| Key | Action |
|---|---|
| `F1` | Play or pause |
| `F2`, `F3` | Rewind, fast forward |
| `F4` | Restart |
| `F8` | Show or hide the menu |
| `9` | Help with all the keys |
| `Backspace` | Error log of the running demo. Errors found while loading are only in `demo_log.txt` |

## Next steps

- [Scripting](scripting.md): the `.spo` format.
- [Configuration](configuration.md): window size, FBOs and demo length.
- [Section reference](README.md#section-reference): every section with an example.
- [Bundled shaders](shaders.md): effects and materials ready to use.
- [Recording](recording.md): turn the demo into a video file.
