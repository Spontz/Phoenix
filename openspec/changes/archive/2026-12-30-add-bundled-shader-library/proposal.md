## Why

The bundled data folder had shaders for the old layout, lacked the Shader Editor's post-processing and model shaders, and its section templates did not explain their values. Users had no reference documentation for the sections.

## What Changes

- Editor post-processing shaders in `resources/shaders/postprocessing`; `drawQuad` and `drawFbo2` folders keep only pass-through shaders.
- Editor model shaders in `sections/drawScene`, plus an instanced material in `sections/drawSceneInstanced`.
- Bundled shaders use GLSL 4.60 and the standard vertex layout.
- Section templates with a comment for every parameter and variable.
- English documentation of every section in `docs/`, linked from `README.md`.
- `drawQuad` is always fullscreen and `drawSkybox` no longer writes depth.

## Capabilities

### New Capabilities
- `bundled-shaders`: the shader library and templates shipped with Phoenix.
- `quad-and-sky-sections`: depth and placement behaviour of quad and sky sections.

### Modified Capabilities

None.

## Impact

`Launcher/data/resources/shaders`, `Launcher/CodeTemplates`, `Launcher/data/config`, `drawQuad`, `drawSkybox`, `docs/` and `README.md`.
