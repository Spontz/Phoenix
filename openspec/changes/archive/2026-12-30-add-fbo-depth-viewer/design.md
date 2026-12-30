## Context

Every color FBO has a depth-stencil texture and depth FBOs store it in attachment 0. Raw depth looks almost uniform with perspective cameras, and the overlay draws into the current framebuffer.

## Goals / Non-Goals

**Goals:**
- Readable depth for any camera scale, without changing the demo's rendering.

**Non-Goals:**
- Distances in world units, since the projection that wrote each FBO is unknown.

## Decisions

- **Find the written range on the GPU** with a compute shader, and read it back only for the tooltip.
- **Logarithmic mapping of `1 / (1 - depth)`**, proportional to distance in perspective and readable at any scale.
- **Shaders built into the engine**, because data folders carry their own `resources` copies.
- **Save and restore the OpenGL state** around the preview.

## Risks / Trade-offs

- [Orthographic depth is shown slightly non-linear] -> "Raw values" shows the stored values.
