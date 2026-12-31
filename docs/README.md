# Phoenix documentation

A Phoenix demo is a data folder with a set of `.spo` scripts. Each script describes one **section**: something that runs between a start and an end time, such as drawing a model, applying an effect or playing music.

## Guides

| Guide | Contents |
|---|---|
| [How Phoenix works](how-it-works.md) | **Start here.** Sections, the timeline, how a frame is drawn and how to build a rendering pipeline |
| [Scripting](scripting.md) | `.spo` format, common section fields, blending, expressions, shader uniforms and spline files |
| [Configuration](configuration.md) | `control.spo`, `graphics.spo` and `loader.spo` |
| [Bundled shaders](shaders.md) | Post-processing and model shaders that ship with the engine |
| [Recording](recording.md) | Recording the demo to a video file from Cacablu |
| [Live preview](preview-streaming.md) | WebRTC streaming of the window to the Cacablu Preview panel |

Ready to use section templates, with every parameter commented, are in [Launcher/CodeTemplates](../Launcher/CodeTemplates).

## Section reference

| Section | What it does |
|---|---|
| **Cameras and lights** | [Common notes](sections/cameras-and-lights.md) |
| [cameraFPS](sections/cameras-and-lights.md#camerafps) | Camera oriented with yaw, pitch and roll |
| [cameraTarget](sections/cameras-and-lights.md#cameratarget) | Camera that looks at a target point |
| [light](sections/cameras-and-lights.md#light) | Animates one of the engine lights and computes its shadow matrix |
| **Models** | [Common notes](sections/models.md) |
| [drawScene](sections/models.md#drawscene) | Draws a 3D model |
| [drawSceneMatrix](sections/models.md#drawscenematrix) | Draws one copy of a model on every vertex of another model |
| [drawSceneMatrixFolder](sections/models.md#drawscenematrixfolder) | Draws copies of every model in a folder |
| [drawSceneMatrixInstanced](sections/models.md#drawscenematrixinstanced) | Instanced version of `drawSceneMatrix` (experimental) |
| [drawSceneMatrixInstancedFolder](sections/models.md#drawscenematrixinstancedfolder) | Instanced version of `drawSceneMatrixFolder` (experimental) |
| **Images and quads** | [Common notes](sections/images-and-quads.md) |
| [drawImage](sections/images-and-quads.md#drawimage) | Draws an image, fullscreen or placed in 3D |
| [drawVideo](sections/images-and-quads.md#drawvideo) | Plays a video, fullscreen or placed in 3D |
| [drawQuad](sections/images-and-quads.md#drawquad) | Runs a shader on a fullscreen quad |
| [drawSkybox](sections/images-and-quads.md#drawskybox) | Draws a cubemap background |
| **Framebuffers** | [Common notes](sections/framebuffers.md) |
| [fboBind](sections/framebuffers.md#fbobind) | Starts drawing into a framebuffer object (FBO) |
| [fboUnbind](sections/framebuffers.md#fbounbind) | Goes back to drawing on screen |
| [drawFbo](sections/framebuffers.md#drawfbo) | Copies an FBO attachment to the screen |
| [drawFbo2](sections/framebuffers.md#drawfbo2) | Draws an FBO attachment with a custom shader and position |
| **Post-processing effects** | [Common notes](sections/effects.md) |
| [efxAccum](sections/effects.md#efxaccum) | Accumulation (trails) |
| [efxBloom](sections/effects.md#efxbloom) | Bloom |
| [efxBlur](sections/effects.md#efxblur) | Gaussian blur |
| [efxFader](sections/effects.md#efxfader) | Color fade over the screen |
| [efxMotionBlur](sections/effects.md#efxmotionblur) | Motion blur from a velocity buffer |
| **Particles** | [Common notes](sections/particles.md) |
| [drawParticles](sections/particles.md#drawparticles) | Particles placed by a formula |
| [drawParticlesImage](sections/particles.md#drawparticlesimage) | One particle per image pixel |
| [drawParticlesScene](sections/particles.md#drawparticlesscene) | Particles on the vertices of a model |
| [drawParticlesFbo](sections/particles.md#drawparticlesfbo) | One particle per FBO pixel |
| [drawParticleMorphing](sections/particles.md#drawparticlemorphing) | Particles that morph from one model to another |
| [drawEmitterScene](sections/particles.md#drawemitterscene) | Particle emitters on the vertices of a model |
| [drawEmitterSceneEx](sections/particles.md#drawemittersceneex) | Fixed number of particles per emitter, driven by a shader time |
| [drawEmitterSpline](sections/particles.md#drawemitterspline) | A particle emitter that follows a spline |
| **Volumes** | [Common notes](sections/volumes.md) |
| [drawVolume](sections/volumes.md#drawvolume) | Ray marched volume inside a cube |
| [drawVolumeImage](sections/volumes.md#drawvolumeimage) | Volume built from a folder of image slices |
| [compute3D](sections/volumes.md#compute3d) | Fills a runtime 3D texture with a compute shader |
| **Other** | [Common notes](sections/other.md) |
| [sound](sections/other.md#sound) | Plays an audio file |
| [setExpression](sections/other.md#setexpression) | Writes shared variables from formulas |
| [loading](sections/other.md#loading) | Loading screen |
| [test](sections/other.md#test) | Empty section for development |

## Running the examples

The examples are complete scripts. To try one, save each block to its own `.spo` file in the root of your data folder (configuration files go in `config/`) and change the asset paths to files you have. The paths are relative to the data folder. Paths that start with `/resources/` are shaders and textures that ship with the engine, in [Launcher/data/resources](../Launcher/data/resources). The `/pool/` paths are your own assets.
