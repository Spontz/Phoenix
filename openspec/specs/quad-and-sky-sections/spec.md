# quad-and-sky-sections Specification

## Purpose
Define the placement and depth behaviour of the quad and sky sections.
## Requirements
### Requirement: drawQuad is always fullscreen
`drawQuad` SHALL cover the screen even when its shader program was used by a section that placed its quad.

#### Scenario: Shared quad shader
- **WHEN** `drawImage` places a quad and a later `drawQuad` uses the same shader
- **THEN** the `drawQuad` covers the screen

### Requirement: Quads ignore depth
`drawQuad`, `drawFbo`, `drawImage`, `drawVideo` and `drawFbo2` SHALL neither test nor write depth; their `layer` decides what is on top.

#### Scenario: Placed image and a model
- **WHEN** a placed image runs on a higher layer than a model
- **THEN** the image is drawn over the model

### Requirement: Sky is depth background
`drawSkybox` SHALL NOT write depth.

#### Scenario: Depth based effect over the sky
- **WHEN** a depth effect processes a scene with a skybox
- **THEN** sky pixels are treated as background in every frame

