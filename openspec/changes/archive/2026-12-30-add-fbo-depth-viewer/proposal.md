## Why

The FBO viewer only showed color attachments, so the depth being written into an FBO could not be inspected.

## What Changes

- The attachment arrows of "Fbo detail" and "Fbo grid" also select the depth buffer.
- The depth view stretches the written range from dark (near) to light (far), marks untouched pixels, shows the range on hover and can show the raw values.

## Capabilities

### New Capabilities
- `fbo-debug-viewer`: inspection of FBO attachments in debug mode.

### Modified Capabilities

None.

## Impact

Debug overlay (`ImGuiLayer`), new `DepthPreview` renderer and `docs/sections/framebuffers.md`.
