## Why

The `fFilter` parameter of `drawFbo2` was read but had no effect.

## What Changes

- `fFilter` selects bilinear (1) or no filtering (0) for that section only.
- The bundled `drawFbo2` templates use `fFilter 1`, which keeps their previous look.

## Capabilities

### New Capabilities
- `fbo-drawing`: sampling behaviour of the sections that draw FBOs.

### Modified Capabilities

None.

## Impact

`drawFbo2`, its templates and `docs/sections/framebuffers.md`. External scripts copied with `fFilter 0` now look pixelated.
