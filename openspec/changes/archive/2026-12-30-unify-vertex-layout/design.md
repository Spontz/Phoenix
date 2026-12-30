## Context

Each primitive built its own vertex array, and each particle system numbered its attributes independently. See `proposal.md` for the motivation.

## Goals / Non-Goals

**Goals:**
- One definition of the layout, used by models, primitives and particles.

**Non-Goals:**
- A compatibility layer for the old locations.

## Decisions

- **One header defines the layouts.** Primitives are built from the same vertex structure as models, so a model shader also runs on a quad or a cube.
- **Migrate shaders instead of adding a shim.** Keeping both layouts would leave two conventions to document and test.
- **Particle buffers keep their own layout**, because they hold simulation state, but the position a particle is drawn from is always at location 0 and its color at 1.

## Risks / Trade-offs

- [Shaders outside the repository stop rendering correctly] -> the layout is documented in `README.md`; the migration only changes `layout(location)` values.
