# TODO

Faults found and still to be fixed (30/12/2026). Faults already fixed are not listed, so some numbers are missing (numbers are not reused).

How each one was checked:
- **Seen**: reproduced on screen or measured.
- **Code**: read in the code, not reproduced on screen.
- **Unknown cause**: it happened, but the reason is not known.

To test a fix, use `Launcher_WD/data_templates_test` (its README lists what runs at each second). `Launcher_WD` is ignored by git, so this test project only exists on the machine that created it.

| # | Priority | Fault | Status |
|---|---|---|---|
| 1 | High | Volumes are drawn twice | Seen |
| 2 | High | Sections that use the same shader share its values | Seen |
| 4 | High | Release hung once | Unknown cause |
| 6 | Medium | `nP` is one behind in `drawParticles` | Seen |
| 7 | Medium | `velX`, `velY`, `velZ` do nothing | Code |
| 9 | Medium | Cameras in spline mode log an error | Seen |
| 10 | Medium | `drawEmitterSceneEx` repeats the same pattern on every emitter | Code |
| 12 | Low | Extra image and FBO particles are not drawn | Code |
| 13 | Low | Fixed color function in `drawVolumeImage` | Code |
| 14 | Low | Color of the `legacy` PBR shaders | Code |
| 16-18, 20 | - | Faults of the same kind in the Shader Editor | Code |
| 21 | Low | The shininess of OBJ files is ignored | Seen |
| 22 | Medium | The editor API answers `200 OK` to failed requests | Seen |
| 23 | Low | `graphics-api-smoke.ps1` stops before testing anything | Seen |
| 24 | Medium | Some post-processing shaders zoom in when the FBO they draw into is smaller than the one they read | Seen |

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

### 4. Release hung once

**Where it was seen.** In the first Release run of the test project, drawing stopped at 24 s (when `drawEmitterScene` starts) and the process did not answer the close request for 60 s. That whole run was at about 27 fps instead of 75. It did not happen again in the next 9 runs, and Windows logged neither a hang nor a driver reset.

**Proposed fix.** If it happens again, do not kill the process: create a dump file from Task Manager and open it in Visual Studio. Keep `demo_log.txt` too: it is written line by line, so it shows the last message before the hang.

## Medium

### 6. `nP` is one behind in `drawParticles`

**Where it was seen.** While writing the particle documentation.

**Cause.** [drawParticles.cpp](../Engine/src/sections/drawParticles.cpp) evaluates the expression and then assigns `m_fCurrentParticle = i`. Particles 0 and 1 get `nP = 0`, particle 2 gets 1, and so on.

**Proposed fix.** Assign `m_fCurrentParticle` before `executeFormula()`. Then remove the note in [particles.md](sections/particles.md). Demos will look very slightly different.

### 7. `velX`, `velY`, `velZ` do nothing

**Where it was seen.** While documenting `drawEmitterScene` and `drawEmitterSpline`.

**Cause.** The variables are registered in [drawEmitterScene.cpp](../Engine/src/sections/drawEmitterScene.cpp) and [drawEmitterSpline.cpp](../Engine/src/sections/drawEmitterSpline.cpp), but their value never reaches a shader.

**Proposed fix.** Send them as `uniform vec3 u_v3Velocity` and add them to the velocity of each particle at birth in the `update.glsl` shaders. With a value of 0 the result does not change. Do not remove the variables: scripts that assign them would stop compiling.

### 9. Cameras in spline mode log an error

**Where it was seen.** Testing the camera examples: in mode 1, without an `[expression:run]` block, the log says "Empty expression".

**Cause.** [cameraFPS.cpp](../Engine/src/sections/cameraFPS.cpp) and [cameraTarget.cpp](../Engine/src/sections/cameraTarget.cpp) compile the expression in every mode.

**Proposed fix.** Compile and run it only if the block is not empty. Remove the placeholder block from the example in [cameras-and-lights.md](sections/cameras-and-lights.md).

### 10. `drawEmitterSceneEx` repeats the same pattern on every emitter

**Where it was seen.** Reviewing [update.glsl](../Launcher/data/resources/shaders/sections/drawEmitterSceneEx/update.glsl).

**Cause.** The randomness depends only on the particle number within its emitter, so every vertex of the model produces the same pattern.

**Proposed fix.** Add `gl_PrimitiveIDIn` to the seed, as the `update.glsl` of `drawEmitterScene` does.

### 22. The editor API answers `200 OK` to failed requests

**Where it was seen.** Testing the editor API: a runtime loop that ends before it starts gets an error body, but the status is `200`. `runtime-loop-api-smoke.ps1` fails for this reason.

**Cause.** `sendJson` in [EditorApiServer.cpp](../Engine/src/core/drivers/EditorApiServer.cpp) writes the CORS headers before the status. uWebSockets sends `200 OK` with the first header and ignores the later status.

**Proposed fix.** Call `writeStatus` first and then `writeCors`. Then check Cacablu: it tests `response.ok`, so errors that it accepts today would start to be reported.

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

### 21. The shininess of OBJ files is ignored

**Where it was seen.** While aligning the material values with the Shader Editor. OBJ, DAE and FBX files often declare a shininess (`Ns`), but `model_mega_material` draws them without highlight.

**Cause.** [Material.cpp](../Engine/src/core/renderer/Material.cpp) fills `Mat_KsStrenght` only from `AI_MATKEY_SHININESS_STRENGTH`, which these files do not declare. The Shader Editor does the same.

**Proposed fix.** When there is no strength, use `AI_MATKEY_SHININESS` as `Mat_KsStrenght`, in the engine and in the editor. It changes the look of those models.

### 23. `graphics-api-smoke.ps1` stops before testing anything

**Where it was seen.** Running [graphics-api-smoke.ps1](../tools/graphics-api-smoke.ps1) against a slave instance: "property `requestId` cannot be found".

**Cause.** The script assigns `requestId` to the object returned by `GET /api/graphics`, which does not have that property.

**Proposed fix.** Add it with `Add-Member -NotePropertyName requestId`.

### 24. Post-processing shaders and FBOs of different sizes

**Where it was seen.** In the FBO grid: `post_comic`, `post_debug_normals` and `post_edges` drawn into a half size FBO, reading a full size one, show only a corner of the picture.

**Cause.** They read with `texelFetch` using pixel coordinates of the output as if they were pixels of the input. The same pattern is in `post_ssao`, `post_fog`, `post_depth_contours` and `post_depth_of_field`. In the Shader Editor both sizes always match.

**Proposed fix.** Compute the input pixel from `uv * textureSize(iChannelN, 0)`, or sample with `texture`.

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

### 20. Mirrored models are lit inside out

**Where it was seen.** In Phoenix, with a quad scaled by `sx:=-1`: its normal pointed away from the camera. The editor has no scale control, but glTF nodes can have a negative scale.

**Affects.** `model_mega_material`, `model_toon_material`, `model_rim_lighting_material`, `model_noise_distortion_material` and `model_debug_normals`.

**Proposed fix.** Multiply the cofactor matrix by `sign(determinant(basis))`, as the Phoenix copies do.
