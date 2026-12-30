## Why

Meshes, built-in primitives and particle systems used different attribute locations, and none matched the Phoenix Shader Editor, so a shader written in the editor could not be used in the engine unchanged.

## What Changes

- **BREAKING**: every mesh and built-in primitive uses the Shader Editor's vertex layout. Fullscreen and placed quads now provide texture coordinates at location 2 (previously 1).
- **BREAKING**: the four particle systems share one set of attribute locations.
- All shaders in `Launcher/data` and the user's data folders were migrated.
- Spec correction: `drawParticleMorphing` has two numeric parameters (particle count and morph duration), as the code already did.

## Capabilities

### New Capabilities
- `vertex-layout`: the attribute locations that section shaders can rely on.

### Modified Capabilities
- `draw-particle-morphing`: script contract and transition progress match the implemented behaviour.

## Impact

`Engine/src/core/renderer` (new `VertexLayout.h` and `Primitives.*`, meshes, particle systems), image, video and FBO quad sections, all section shaders, and `README.md`. External shaders written for the previous layout must be updated.
