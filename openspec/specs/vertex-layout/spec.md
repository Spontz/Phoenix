# vertex-layout Specification

## Purpose
Define the vertex attribute locations that Phoenix provides to section shaders, shared with the Phoenix Shader Editor.
## Requirements
### Requirement: Standard mesh vertex layout
Phoenix SHALL provide every model mesh and built-in primitive (fullscreen or placed quad, cube, skybox, grid) with the attributes: position (`vec3`, location 0), normal (`vec3`, 1), texture coordinates (`vec2`, 2), tangent (`vec3`, 3), bitangent (`vec3`, 4), bone indices (`uvec4`, 5) and bone weights (`vec4`, 6). A shader SHALL only need to declare the attributes it reads.

#### Scenario: Quad shader reads texture coordinates
- **WHEN** a quad section draws with a shader that declares `layout(location = 2) in vec2 aTexCoords`
- **THEN** the shader receives the quad's texture coordinates

#### Scenario: Unskinned geometry
- **WHEN** a mesh or primitive has no bones
- **THEN** all its bone weights are zero

### Requirement: Instance matrix location
Instanced model draws SHALL provide the per-instance model matrix as a `mat4` at locations 7 to 10.

#### Scenario: Instanced shader
- **WHEN** an instanced section draws with a shader that declares `layout(location = 7) in mat4 aInstanceMatrix`
- **THEN** each instance receives its own matrix

### Requirement: Shared particle attribute locations
All particle systems SHALL use the same locations: drawn position 0, color 1, velocity 2, initial position 3, initial color 4, initial velocity 5, randomness 6, rotation 7, age 8, life 9, start time 10, type 11 and identifier 12.

#### Scenario: Billboard shader of any particle system
- **WHEN** a particle section draws with a shader that reads the position at location 0 and the color at location 1
- **THEN** it receives the position and color of each particle

