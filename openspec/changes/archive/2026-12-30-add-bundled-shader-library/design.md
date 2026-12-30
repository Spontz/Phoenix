## Context

The Shader Editor already contains tested post-processing and model shaders. Sections that use the same shader file share one program.

## Goals / Non-Goals

**Goals:**
- Every bundled shader and template works in the engine as shipped.

**Non-Goals:**
- Keeping copies of the shaders in the user's old data folders up to date.

## Decisions

- **Post-processing shaders position their quad**, so they work in `drawQuad` and in the sections that place quads.
- **`drawQuad` resets the quad placement**, because another section sharing the program may have moved it.
- **The sky does not write depth**, so depth based effects treat it as background without flicker.

## Risks / Trade-offs

- [Shared programs keep uniform values between sections] -> templates set the values they rely on; tracked in `docs/TODO.md`.
