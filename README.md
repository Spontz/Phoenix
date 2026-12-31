# Phoenix :: Spontz demo Engine
Welcome to the infamous Phoenix :: Spontz demoengine. Be aware that each line of this code has been written with tons of suffering and [untamed indomitus nighly] pain. Please take into consideration that this could (would) extent to you if you decide to take a look.

<p align="center">
  <img src="img/screenshots/pbr_car.jpg" alt="Roadster with PBR materials and bloom">
</p>

## Screenshots

All of them are frames rendered by Phoenix. New here? Read [How Phoenix works](docs/how-it-works.md).

<table>
  <tr>
    <td width="50%"><img src="img/screenshots/city_aerial.jpg" alt="Night city seen from above"><br><sub>glTF scene seen through its own camera, with bloom</sub></td>
    <td width="50%"><img src="img/screenshots/city_flight.jpg" alt="Flight between neon towers"><br><sub>Emissive PBR materials and animated model camera</sub></td>
  </tr>
  <tr>
    <td><img src="img/screenshots/metaballs.jpg" alt="Liquid metal metaballs"><br><sub>Ray marched metaballs in a <code>drawQuad</code> shader</sub></td>
    <td><img src="img/screenshots/mandelbulb.jpg" alt="Colored Mandelbulb fractal"><br><sub>Ray marched Mandelbulb fractal</sub></td>
  </tr>
  <tr>
    <td><img src="img/screenshots/particles.jpg" alt="Car made of colored particles"><br><sub><code>drawParticleMorphing</code>: 220,000 particles turning a city into a car</sub></td>
    <td><img src="img/screenshots/depth_of_field.jpg" alt="Car cockpit with depth of field"><br><sub>Depth of field post-processing</sub></td>
  </tr>
  <tr>
    <td><img src="img/screenshots/comic.jpg" alt="Car with a comic look"><br><sub>Comic post-processing from color and depth</sub></td>
    <td><img src="img/screenshots/hologram.jpg" alt="Car as a hologram"><br><sub>Hologram post-processing</sub></td>
  </tr>
</table>

### Inside the engine

The debug menus show what your demo is doing while it runs.

<table>
  <tr>
    <td width="50%"><img src="img/screenshots/engine_fbos.jpg" alt="Grid of FBOs"><br><sub>All the framebuffers at once</sub></td>
    <td width="50%"><img src="img/screenshots/engine_depth.jpg" alt="Depth buffer viewer"><br><sub>One framebuffer in detail, here its depth buffer</sub></td>
  </tr>
  <tr>
    <td><img src="img/screenshots/engine_sections.jpg" alt="Stack of running sections"><br><sub>Running sections, in execution order</sub></td>
    <td><img src="img/screenshots/engine_sound.jpg" alt="Audio spectrum analyzer"><br><sub>Audio spectrum and beat detection</sub></td>
  </tr>
  <tr>
    <td><img src="img/screenshots/engine_stats.jpg" alt="Frame time graph and settings"><br><sub>Frame time graph and engine settings</sub></td>
    <td><img src="img/screenshots/engine_menu.jpg" alt="Debug menu"><br><sub>Every panel has a menu entry and a key</sub></td>
  </tr>
</table>

## About
This demo engine is an old piece of software that has undergone several heavy updates since its original C version. We have released about twenty demos with it. Main efforts come from:

* Kolian: The main developer of the original 'Inferno/Dragon' Spontz demoengine.
* Spöntz members: isaac2, Khrome, merlucin, madgoblin, shotgan, xphere.

This engine would not exist without inspiration obtained from the following sources. Thanks!

* Yan Chernikov / aka 'The Cherno': https://github.com/TheCherno
* Etay Meiri / OGL Dev site: https://ogldev.org/
* jmorton06 / Lumos engine: https://github.com/jmorton06/Lumos

Phoenix currently uses the following libraries and frameworks:

* OpenGL: GPU rendering backend used by Engine and Launcher. https://www.opengl.org/
* GLFW: window creation, OpenGL context, and input handling. https://github.com/glfw/glfw
* GLAD: OpenGL function loader used to access runtime driver APIs. https://glad.dav1d.de
* GLM: math types and operations (vectors, matrices, transforms, quaternions). https://github.com/g-truc/glm
* Dear ImGui: in-engine debug and tooling UI. https://github.com/ocornut/imgui
* Assimp: import of 3D assets and scene data. https://github.com/assimp/assimp
* stb (stb_image): image loading for textures and cubemaps. https://github.com/nothings/stb
* FFmpeg: video decoding and encoding pipeline (playback + streaming support). https://github.com/FFmpeg/FFmpeg
* miniaudio: audio playback/runtime audio backend. https://miniaud.io
* kissfft: FFT analysis utilities used by audio/reactive workflows. https://github.com/mborgerding/kissfft
* exprtk: runtime math expression parsing/evaluation used by section scripting. https://github.com/ArashPartow/exprtk
* uWebSockets: HTTP/WebSocket server of the editor API. https://github.com/uNetworking/uWebSockets
* LibDataChannel: WebRTC transport stack used by framebuffer streaming. https://github.com/paullouisageneau/libdatachannel

## Instructions (Windows)

Use one of these bootstrap scripts depending on your situation:

* `00_bootstrap_install.bat` (first-time setup / clean setup)
  * Deletes the local `vcpkg` folder.
  * Clones `microsoft/vcpkg` again.
  * Bootstraps vcpkg and installs all required third-party libraries.
  * Recreates the `phoenix_vs2026` CMake build folder and generates the Visual Studio 2026 solution.

* `00_bootstrap_update.bat` (existing setup / dependency refresh)
  * Reuses the existing `vcpkg` folder.
  * Runs `vcpkg update` and reinstalls required third-party libraries.
  * Recreates the `phoenix_vs2026` CMake build folder and regenerates the Visual Studio 2026 solution.

After running either script, open the generated solution in `phoenix_vs2026` and build with Visual Studio.

## Editor

The editor that works with this engine is [Cacablu](https://github.com/Spontz/Cacablu), which runs in the browser. It holds the whole demo in a project file, sends it to Phoenix and shows the engine live while you work.

<p align="center">
  <img src="img/screenshots/cacablu_overview.jpg" alt="Cacablu with the Pool, the live preview of a comic-style car, the bar editor and the timeline"><br>
  <sub>Pool of assets, live preview, bar editor and timeline with markers</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="img/screenshots/cacablu_shader.jpg" alt="Shader editor over a timeline, with metaballs in the preview"><br><sub>Editing a shader: the engine reloads it while running</sub></td>
    <td width="50%"><img src="img/screenshots/cacablu_inspector.jpg" alt="Inspector with a 3D view of the car model"><br><sub>Inspector with a 3D view of the models of the Pool</sub></td>
  </tr>
  <tr>
    <td colspan="2"><img src="img/screenshots/cacablu_recording.jpg" alt="Recording panel with the progress of a video of the city"><br><sub><a href="docs/recording.md">Recording</a> the demo to a video, with its sound (MP4 or uncompressed AVI), into <code>data\output\</code></sub></td>
  </tr>
</table>

To connect it, `Launcher\data\config\control.spo` must contain `slave 1`, so that Phoenix listens on `127.0.0.1:29100`.

> **Note:** opening a project in Cacablu makes the data folder Phoenix runs on match the project: the `pool` folder is replaced, `control.spo` and `graphics.spo` are rewritten and **the `.spo` section files that are not in the project are deleted**. Keep a copy of hand-written scripts.

When launching the Debug build outside Visual Studio, always use the same working directory configured by CMake and pass the matching data folder explicitly:

```powershell
Start-Process `
  -FilePath ".\phoenix_vs2026\Launcher\Debug\Phoenix.exe" `
  -WorkingDirectory ".\Launcher" `
  -ArgumentList "-datafolder `".\Launcher\data`""
```

## Documentation

The [docs](docs/README.md) folder explains how to write a demo:

* [How Phoenix works](docs/how-it-works.md): start here. Sections, the timeline and how you build the rendering pipeline, explained from scratch.
* [Scripting](docs/scripting.md): `.spo` format, expressions, shader uniforms and splines.
* [Configuration](docs/configuration.md): `control.spo`, `graphics.spo` and `loader.spo`.
* [Section reference](docs/README.md#section-reference): what each section does, its parameters and variables, and examples.
* [Bundled shaders](docs/shaders.md): post-processing and model shaders that ship with the engine.
* [Recording](docs/recording.md): video recording of the demo from Cacablu.

## Shader reference

### Vertex layout

Models and built-in primitives (fullscreen quad, cubes, skybox, grid) share the layout of the Phoenix Shader Editor. It is defined in [VertexLayout.h](Engine/src/core/renderer/VertexLayout.h). A shader only declares the attributes it reads.

| Location | Attribute | Type |
|---|---|---|
| 0 | `aPos` | `vec3` |
| 1 | `aNormal` | `vec3` |
| 2 | `aTexCoords` | `vec2` |
| 3 | `aTangent` | `vec3` |
| 4 | `aBiTangent` | `vec3` |
| 5 | `aBoneID` | `uvec4` |
| 6 | `aBoneWeight` | `vec4` |
| 7 to 10 | `aInstanceMatrix` (instanced draws only) | `mat4` |

Quad shaders (`drawQuad`, `drawImage`, `drawVideo`, `drawFbo2`, the `efx*` sections and similar) read the texture coordinates from location 2:

```glsl
layout (location = 0) in vec3 aPos;
layout (location = 2) in vec2 aTexCoords;
```

Particle shaders read the simulation buffer, which has its own locations, shared by all the particle sections:

| Location | Attribute | Location | Attribute |
|---|---|---|---|
| 0 | Position the particle is drawn from | 7 | Rotation |
| 1 | Color | 8 | Age |
| 2 | Velocity | 9 | Life |
| 3 | Initial position (when 0 holds the simulated one) | 10 | Start time |
| 4 | Initial color (when 1 holds the simulated one) | 11 | Type |
| 5 | Initial velocity | 12 | ID |
| 6 | Randomness | | |

In `drawParticles`, `drawParticlesImage`, `drawParticlesScene`, `drawParticlesFbo` and `drawParticleMorphing`, locations 0 and 1 hold the initial position and color.

Shaders written for the previous layout must be updated: quad texture coordinates moved from location 1 to 2, and most particle attributes changed location.

### Uniforms supplied by the engine

Declare them in the shader and they are filled every frame. A `uniform` line in the SPO `[shader]` block with the same name takes precedence.

| Uniform | Type | Value |
|---|---|---|
| `t`, `iTime` | `float` | Seconds since the section start |
| `tend` | `float` | Section duration |
| `beat` | `float` | Audio beat detection (1 on a beat, then fades) |
| `beatPhase` | `float` | Musical beat phase `[0, 1)`, from the demo time and `demo_bpm` (`control.spo`, default 120) |
| `vpWidth`, `vpHeight`, `aspectRatio` | `float` | Current viewport |
| `iResolution` | `vec3` | Viewport width, height and 1 |
| `uCameraPos` | `vec3` | Active camera position, including the model camera |

`beatPhase` is also available in SPO expressions.

### Model draws (`drawScene` and `drawSceneMatrix*`)

Material values are set per mesh, so they override SPO `uniform` lines with the same name.

| Uniform | Type | Value |
|---|---|---|
| `Mat_Ka`, `Mat_Kd`, `Mat_Ks`, `Mat_KsStrenght` | `vec3`, `float` | Material colors. See [materials](docs/sections/models.md#materials) for the defaults |
| `metallicFactor`, `roughnessFactor`, `transmissionFactor`, `materialOpacity`, `emissiveFactor` | `float`, `vec3` | glTF PBR values |
| `hasDiffuseTexture`, `hasNormalMap`, `hasEmissiveTexture`, `hasSpecularMap`, `hasHeightMap`, `hasPbrTextures`, `hasPbrWorkflow` | `bool` | Maps available for the mesh |
| `texture_<type>N` | `sampler2D` | Material maps, `N` starting at 1. Maps the material lacks read as black, unless the SPO assigns a texture to that name |
| `gBones` | `mat4[]` | Skinning matrices. If the shader declares it, skinned meshes get no node transform in `model` |

Skinning shaders must treat vertices with zero bone weights as not skinned.

### Post-processing

Draw the scene into an FBO (`fboBind` ... `fboUnbind`) and filter it with a `drawQuad` section. The [bundled shaders](docs/shaders.md#post-processing) are ready to use:

```
[shader]
path /resources/shaders/postprocessing/post_depth_of_field.glsl
uniform sampler2D iChannel0 fbo0
uniform sampler2D iChannel1 fbo0 ATTACHMENT:DEPTH
uniform sampler2D iChannel2 fbo0 MIPMAP
```

`ATTACHMENT:DEPTH` samples the FBO depth and `MIPMAP` a mipmapped copy of its color; sampler names are free. The engine also fills `iProjection`, `iInverseProjection`, `iView`, `iInverseView`, `iCameraRange`, `iSceneDepthRange` and `iSceneRadius` from the camera and models drawn earlier in the frame.


<p align="center">
  <img width="400" height="400" src="img/spontzLogo.jpg">
</p>
