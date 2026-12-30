## Why

Shaders developed in the Phoenix Shader Editor expect values that the engine did not provide, and editing assets while connected to the editor could blank a section on a compile error or keep showing a stale model.

## What Changes

- Engine-filled uniforms (time, viewport, beat phase, camera) without `uniform` lines in scripts.
- Post-processing inputs: FBO depth, mipmapped color, camera matrices and scene range.
- New `demo_bpm` setting and `beatPhase` variable; `beat` keeps meaning audio detection.
- A shader that fails to recompile keeps its last valid program, and the editor API reports the failure. Unchanged shaders are not recompiled.
- In slave mode, a model is reloaded when the files in its folder change.
- `gl_multisample` takes effect, also with streaming; `efxMotionBlur` validates its FBO and follows FBO recreation.

## Capabilities

### New Capabilities
- `engine-shader-inputs`: uniforms and textures the engine supplies to section shaders.
- `asset-hot-reload`: behaviour when shaders and models change while running.
- `rendering-settings`: multisampling and motion blur robustness.

### Modified Capabilities

None.

## Impact

Shader variables, shader and model managers, editor API, framebuffer streaming, window creation, and `config/control.spo` (`demo_bpm`). Documented in `README.md`, `docs/scripting.md`, `docs/shaders.md` and `docs/configuration.md`.
