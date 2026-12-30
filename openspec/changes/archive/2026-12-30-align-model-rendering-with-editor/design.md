## Context

The Shader Editor is the reference for model rendering. Existing demos rely on the previous material values, so their shaders had to keep the same look where possible.

## Goals / Non-Goals

**Goals:**
- The same model and shader look alike in both programs.

**Non-Goals:**
- Depth sorting between translucent meshes, or across sections.
- Using the OBJ shininess (`Ns`), ignored by both programs (tracked in `docs/TODO.md`).

## Decisions

- **Editor defaults for missing values**, plus in-shader fallbacks in user shaders that relied on the old values, instead of keeping the inherited colors.
- **Two passes per model** (opaque, then translucent without depth writes). The section's own `blend` is respected.
- **Opacity 0 is read as opaque**: exporters write it by mistake and a fully invisible material is useless.
- **Normal matrices use the cofactor with the determinant sign**, so mirrored models stay lit.

## Risks / Trade-offs

- [Visual changes in OBJ materials] -> matches the editor; user shaders that used the values were adapted.
- [Translucent geometry over a background drawn later] -> draw backgrounds on a lower layer.
