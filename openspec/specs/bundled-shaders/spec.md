# bundled-shaders Specification

## Purpose
Define the shader library and section templates shipped with Phoenix.
## Requirements
### Requirement: Post-processing library
Phoenix SHALL ship post-processing shaders in `resources/shaders/postprocessing` that read the scene color from `iChannel0` and, when needed, its depth from `iChannel1` and mipmapped color from `iChannel2`.

#### Scenario: Effect on an FBO
- **WHEN** a `drawQuad` section uses a bundled effect with the inputs it declares
- **THEN** it renders the effect

### Requirement: Model shader library
Phoenix SHALL ship model shaders in `sections/drawScene`, supporting skinned animation and correct lighting with non-uniform and mirrored scale, and an instanced material in `sections/drawSceneInstanced`.

#### Scenario: Unskinned model with a skinning shader
- **WHEN** a mesh without bones is drawn with a bundled model shader
- **THEN** it is drawn in place

### Requirement: Commented section templates
Each section template SHALL explain every parameter and expression variable and SHALL reference shaders that exist in the bundled resources or user assets it names.

#### Scenario: New section from a template
- **WHEN** a script is created from a template and its asset paths exist
- **THEN** the section loads without errors

### Requirement: Section reference documentation
`docs/` SHALL describe every section type, its parameters and variables with an example, and `README.md` SHALL link to it.

#### Scenario: Looking up a section
- **WHEN** a user opens the documentation index
- **THEN** every section type is listed with a link to its description

