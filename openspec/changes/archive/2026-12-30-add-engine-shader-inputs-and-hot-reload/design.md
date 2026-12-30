## Context

Section scripts had to send every value with `uniform` lines, and reloading a shader deleted the program before compiling the new one. See `proposal.md`.

## Goals / Non-Goals

**Goals:**
- Editor shaders run in the engine without extra script lines.
- A broken edit never removes what is on screen.

**Non-Goals:**
- Resetting uniform values between sections that share a shader (tracked in `docs/TODO.md`).

## Decisions

- **Fill engine uniforms only when the shader declares them with the expected type**, before the script values, so a `uniform` line with the same name wins.
- **Build a new program and swap it only when it links.** The previous program stays in use otherwise.
- **Detect model changes by the newest write time in the model folder**, which also covers external buffers and textures.

## Risks / Trade-offs

- [Scripts that already used an engine uniform name] -> the script value still overrides the engine value.
- [Sections holding the previous model] -> they keep it until they are reloaded.
