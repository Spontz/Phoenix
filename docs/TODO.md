# TODO

Faults found and still to be fixed (30/12/2026). Faults already fixed are not listed.

How each one was checked:
- **Seen**: reproduced on screen or measured.
- **Code**: read in the code, not reproduced on screen.
- **Unknown cause**: it happened, but the reason is not known.

To test a fix, use `Launcher_WD/data_templates_test` (its README lists what runs at each second). `Launcher_WD` is ignored by git, so this test project only exists on the machine that created it.

| # | Priority | Fault | Status |
|---|---|---|---|
| 1 | High | Volumes are drawn twice | Seen |
| 2 | High | Sections that use the same shader share its values | Seen |
| 3 | High | Fullscreen quads write depth | Code |
| 4 | High | Release hung once | Unknown cause |
| 5 | Medium | The log is lost if the process does not close cleanly | Seen |
| 6 | Medium | `nP` is one behind in `drawParticles` | Seen |
| 7 | Medium | `velX`, `velY`, `velZ` do nothing | Code |
| 8 | Medium | `fFilter` does nothing in `drawFbo2` | Code |
| 9 | Medium | Cameras in spline mode log an error | Seen |
| 10 | Medium | `drawEmitterSceneEx` repeats the same pattern on every emitter | Code |
| 11 | Medium | `03_pack_release.bat` uses an old folder | Code |
| 12 | Low | Extra image and FBO particles are not drawn | Code |
| 13 | Low | Fixed color function in `drawVolumeImage` | Code |
| 14 | Low | Color of the `legacy` PBR shaders | Code |
| 15 | Low | Normals with non-uniform scale in other shaders | Code |
| 16-18 | - | Faults of the same kind in the Shader Editor | Code |
| 19 | High | Sections are not initialized again when the demo goes back to them | Seen |

---

## High

### 1. Volumes are drawn twice

**Where it was seen.** While reviewing the volume shaders. With a test volume of alpha 0.25, the center pixel reads 112; with a single face it would read 64. With `fDisableDepthMask 0`, some faces also look stronger than others.

**Cause.** [drawVolume.cpp](../Engine/src/sections/drawVolume.cpp) and [drawVolumeImage.cpp](../Engine/src/sections/drawVolumeImage.cpp) draw the cube without face culling. The front and the back face cast the same ray and are blended together.

**Proposed fix.**
1. In `createCubeVertices` ([Primitives.cpp](../Engine/src/core/renderer/Primitives.cpp)), give all triangles the same winding. Today the -Z, +X and +Y faces are clockwise and the other three are counterclockwise, so enabling culling without fixing this would leave holes.
2. In `exec` of both sections, enable `GL_CULL_FACE`. With the camera outside the cube, cull the back faces; with the camera inside (`invModel * camera` between -0.5 and 0.5 on the three axes), cull the front faces. Restore the state afterwards.

**Note.** Every volume will look more transparent. `density`, `u_density` and `u_densityScale` will have to be raised in templates and demos.

### 2. Sections that use the same shader share its values

**Where it was seen.** In the test project, the cube of the `NormalMaps` template came out red: it inherited the `lightColor` of the earlier `Lights` section. The same effect left in `drawQuad` the placement set by `drawImage` (already patched in `drawQuad`).

**Cause.** `ShaderManager::addShader` ([ShaderManager.cpp](../Engine/src/core/renderer/ShaderManager.cpp)) reuses the program by path, and uniforms belong to the program.

**Proposed fix.**
- Option A: when the shader is linked, store the default value of every uniform. Add `Shader::resetUniforms()` and call it at the start of the `exec` of each section, before it sends its values. Do not do it inside `use()`, which can be called several times per section.
- Option B: one program per section. Simpler, but loading takes longer.

**Note.** Before option A, check that no section sets a value only at load time. Demos that rely on an inherited value will change their look.

### 3. Fullscreen quads write depth

**Where it was seen.** Deduced while fixing the skybox flicker. Not reproduced on screen.

**Cause.** `drawQuad`, and `drawImage`, `drawVideo` and `drawFbo2` in fullscreen, draw with the depth test enabled and leave a depth of 0.5 in the whole buffer.

**Expected effect.**
- Depth based effects (`post_fog`, `post_depth_of_field`, `post_hologram`...) would treat that background as an object.
- 3D drawn afterwards without clearing the depth would be hidden, because 0.5 is very close to the camera.

**Proposed fix.** Disable depth writes (`glDepthMask(GL_FALSE)`) for fullscreen draws and restore them afterwards, as [drawSkybox.cpp](../Engine/src/sections/drawSkybox.cpp) does. Reproduce it first and check that no demo relies on the current behaviour.

### 4. Release hung once

**Where it was seen.** In the first Release run of the test project, drawing stopped at 24 s (when `drawEmitterScene` starts) and the process did not answer the close request for 60 s. That whole run was at about 27 fps instead of 75. It did not happen again in the next 9 runs, and Windows logged neither a hang nor a driver reset.

**Proposed fix.** If it happens again, do not kill the process: create a dump file from Task Manager and open it in Visual Studio. Fix item 5 first so that the log is useful.

## Medium

### 5. The log is lost if the process does not close cleanly

**Where it was seen.** After forcing the close in item 4, `demo_log.txt` ended in the middle of a line.

**Cause.** `Logger::info` and `Logger::error` ([Logger.h](../Engine/src/core/utils/Logger.h)) write through a buffer that is only flushed on close.

**Proposed fix.** Call `kOutputStream.flush()` in `Logger::error`, and also once per second for information messages. Flushing on every line would be expensive: there are hundreds of thousands.

### 6. `nP` is one behind in `drawParticles`

**Where it was seen.** While writing the particle documentation.

**Cause.** [drawParticles.cpp](../Engine/src/sections/drawParticles.cpp) evaluates the expression and then assigns `m_fCurrentParticle = i`. Particles 0 and 1 get `nP = 0`, particle 2 gets 1, and so on.

**Proposed fix.** Assign `m_fCurrentParticle` before `executeFormula()`. Then remove the note in [particles.md](sections/particles.md). Demos will look very slightly different.

### 7. `velX`, `velY`, `velZ` do nothing

**Where it was seen.** While documenting `drawEmitterScene` and `drawEmitterSpline`.

**Cause.** The variables are registered in [drawEmitterScene.cpp](../Engine/src/sections/drawEmitterScene.cpp) and [drawEmitterSpline.cpp](../Engine/src/sections/drawEmitterSpline.cpp), but their value never reaches a shader.

**Proposed fix.** Send them as `uniform vec3 u_v3Velocity` and add them to the velocity of each particle at birth in the `update.glsl` shaders. With a value of 0 the result does not change. Do not remove the variables: scripts that assign them would stop compiling.

### 8. `fFilter` does nothing in `drawFbo2`

**Where it was seen.** While documenting the section.

**Cause.** [drawFbo2.cpp](../Engine/src/sections/drawFbo2.cpp) reads the parameter into `m_bFilter` and only shows it in the debug panel. Filtering is decided by `fbo_N_useFilter`.

**Proposed fix.** Apply it with a sampler object (`glBindSampler`) while drawing. Do not remove the parameter: existing scripts would break.

### 9. Cameras in spline mode log an error

**Where it was seen.** Testing the camera examples: in mode 1, without an `[expression:run]` block, the log says "Empty expression".

**Cause.** [cameraFPS.cpp](../Engine/src/sections/cameraFPS.cpp) and [cameraTarget.cpp](../Engine/src/sections/cameraTarget.cpp) compile the expression in every mode.

**Proposed fix.** Compile and run it only if the block is not empty. Remove the placeholder block from the example in [cameras-and-lights.md](sections/cameras-and-lights.md).

### 10. `drawEmitterSceneEx` repeats the same pattern on every emitter

**Where it was seen.** Reviewing [update.glsl](../Launcher/data/resources/shaders/sections/drawEmitterSceneEx/update.glsl).

**Cause.** The randomness depends only on the particle number within its emitter, so every vertex of the model produces the same pattern.

**Proposed fix.** Add `gl_PrimitiveIDIn` to the seed, as the `update.glsl` of `drawEmitterScene` does.

### 11. `03_pack_release.bat` uses an old folder

**Where it was seen.** In the repository notes (`AGENTS.md`) and in [03_pack_release.bat](../03_pack_release.bat).

**Cause.** It points to `phoenix_vs2022`, and the project is now generated in `phoenix_vs2026`.

**Proposed fix.** Change both paths.

## Low

### 12. Extra image and FBO particles are not drawn

**Where it was seen.** Reviewing the `drawParticlesImage.glsl` and `drawParticlesFbo.glsl` shaders: with `fParticlesPerEmitter` above 0 nothing new appears.

**Cause.** The geometry shader only draws particles of the emitter type.

**Proposed fix.** Animate and draw the extra ones, as `drawParticlesScene.glsl` does. For now it is noted in the templates and the documentation.

### 13. Fixed color function in `drawVolumeImage`

**Where it was seen.** Reviewing [drawVolumeImage.glsl](../Launcher/data/resources/shaders/sections/drawVolumeImage/drawVolumeImage.glsl) and its `colorfun` variant.

**Cause.** The transparency threshold is a `2.0` written in the code, `smoothstep(0.2, 0.6, ...)` has no effect, and with large scales everything tends to white.

**Proposed fix.** Turn the threshold into a `uniform`, normalize the color to 0-1 and remove the dead code.

### 14. Color of the `legacy` PBR shaders

**Where it was seen.** Reviewing `model_pbr_animation.glsl` and `model_pbr_animation_artistic.glsl`.

**Cause.** They use the sRGB texture as if it were linear and apply gamma at the end, so the color looks washed out.

**Proposed fix.** Convert the texture to linear and add a `lightIntensity` at the same time, as in `model_mega_material`. Converting alone leaves them too dark (tried and reverted).

### 15. Normals with non-uniform scale in other shaders

**Where it was seen.** While fixing `toon`, `rim` and `debug_normals`.

**Cause.** Several `legacy` shaders, `model_debug_skinning` and `model_debug_playback` use `mat3(model)` for the normals.

**Proposed fix.** Use the cofactor matrix of `model_mega_material`.

### 19. Sections are not initialized again when the demo goes back to them

**Where it was seen.** In the test project, after seeking back, the Mandelbub and Menger tests show the sphere left by a later test. The log has a single "inited" line for that `compute3D` section. Alone, both draw correctly.

**Cause.** `SectionLayer::ReInitSections` ([SectionLayer.cpp](../Engine/src/core/layers/SectionLayer.cpp)) only marks the sections that are active at the moment of the seek. The others keep `inited = true`, so `init` is not called when they become active again. It affects `compute3D` with `fEveryFrame 0`, the history of `efxAccum` and the restart of `drawEmitterSpline`, when seeking or rewinding (probably also when the demo loops).

**Proposed fix.** In `ProcessSections`, set `inited = false` for every render section that is outside its time window, so it is initialized again the next time it enters.

## Shader Editor (`C:\CODE\ShaderEditor-AI`)

Faults fixed in the Phoenix copies that are still in the editor, in `assets/shaders`. Nothing has been changed there.

### 16. White OBJ models

**Where it was seen.** In Phoenix, with a cube exported from Blender (`Ka 1 1 1`).

**Affects.** `model_mega_material`, `model_rim_lighting_material`, `model_toon_material`, `model_noise_distortion_material`, `legacy/model_bone_animation_material_only` and `legacy/model_material_pixel_lighting`.

**Proposed fix.** Do not add `Mat_Ka` as if it were light; in the `legacy` shaders, multiply it by `Mat_Kd` and a factor of 0.2.

### 17. Normals with non-uniform scale

**Affects.** `model_toon_material`, `model_rim_lighting_material` and `model_debug_normals`, among others.

**Proposed fix.** The cofactor matrix of `model_mega_material`.

### 18. Unused channel in `post_thermal`

**Where it was seen.** Phoenix logged an error when assigning `iChannel0`.

**Proposed fix.** Remove `uniform sampler2D iChannel0;` from `post/post_thermal.glsl`.
