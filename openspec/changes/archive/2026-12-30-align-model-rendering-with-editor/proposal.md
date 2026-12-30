## Why

Models looked different in the engine and in the Phoenix Shader Editor: model cameras had a doubled field of view, glass was opaque, materials without ambient or specular color inherited the diffuse one, meshes leaked textures to each other, and the instanced matrix sections corrupted memory.

## What Changes

- Model cameras use the file's field of view and clip planes; matrix sections use the model camera too.
- Missing material values use the editor's defaults, textures are isolated per mesh, and PBR values are supplied.
- **BREAKING** (visual): OBJ, FBX and 3DS materials without shininess strength have no highlight, and formats without ambient or specular color get black.
- Translucent materials are drawn after opaque ones and blended.
- Model textures use anisotropic filtering.
- `AnimationDuration` lets a script hold the last animation frame.
- Matrix sections: `copies` and `instances` aliases, per-model instance matrices, and buffers owned per section.
- Scripted cameras: `cameraTarget` looks at its target by default and `cameraFPS` honours the up vector.
- The user's model shaders were aligned: skinning with zero weights, bone attribute types, PBR texture names and material fallbacks.

## Capabilities

### New Capabilities
- `model-material-rendering`: material values, textures and transparency of model draws.
- `model-camera-rendering`: cameras stored in model files and scripted camera defaults.
- `matrix-section-instancing`: behaviour of the `drawSceneMatrix*` sections.

### Modified Capabilities
- `model-animation-interpolation`: the animation length is available to scripts.

## Impact

Materials, meshes, models, textures, camera sections and matrix sections; model shaders in `Launcher/data` and `Launcher_WD`; `docs/sections/models.md` and `docs/sections/cameras-and-lights.md`.
