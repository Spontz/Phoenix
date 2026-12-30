## MODIFIED Requirements

### Requirement: Section script contract
The `drawParticleMorphing` section SHALL accept a fixed script contract of parameters, strings, shader block, and expression.

#### Scenario: Script contract is validated on load
- **WHEN** the section loads
- **THEN** the section requires exactly 2 numeric parameters: the number of particles to generate and the morph duration in seconds, in that order
- **AND** the section requires exactly 2 string parameters: the source scene model path and the destination scene model path, in that order
- **AND** the section requires exactly 1 shader block containing the shader filename and its uniform declarations
- **AND** the section requires 1 run expression for positioning the particle cloud
- **AND** if any of these counts is wrong the section fails to load and logs a structured error identifying the expected contract

#### Scenario: Particle count is validated
- **WHEN** the numeric parameter for particle count is less than or equal to 0
- **THEN** the section fails to load and logs an error indicating the particle count must be greater than 0

#### Scenario: Morph duration is validated
- **WHEN** the morph duration is less than or equal to 0
- **THEN** the section fails to load and logs an error indicating the duration must be greater than 0

### Requirement: Particle mesh initialization
The section SHALL build a particle mesh from the generated source and destination positions.

#### Scenario: Particles are created
- **WHEN** the source and destination position buffers are ready
- **THEN** the section creates one particle per requested particle
- **AND** each particle's initial position is the source position
- **AND** each particle's randomness attribute holds the destination position, so the destination is available to the shader
- **AND** each particle's identifier is its index
- **AND** each particle's life is the morph duration

#### Scenario: Particle mesh is initialized
- **WHEN** the particle data is populated
- **THEN** the section initializes the particle mesh and fails to load if the initialization fails

### Requirement: Shader uniforms for transition control
The section SHALL expose uniforms to the shader so that the transition between source and destination positions can be customized.

#### Scenario: Built-in transition uniforms are set
- **WHEN** the section executes
- **THEN** the shader receives a `float` uniform `fProgress`, the section run time divided by the morph duration and clamped to `[0, 1]`
- **AND** the shader receives a `float` uniform `fDuration` with the morph duration in seconds
- **AND** the shader receives an `int` uniform `iNumParticles` with the total number of particles

#### Scenario: Transition curve is customizable through shader uniforms
- **WHEN** the shader block declares additional uniforms (for example an easing exponent or a curve selector)
- **THEN** those uniforms are applied on each execution
- **AND** the shader is free to combine `fProgress` with them to produce a non-linear transition without changes to the section

#### Scenario: Shader is loaded
- **WHEN** the section loads
- **THEN** the shader of the shader block is loaded from the data folder
- **AND** if the shader fails to load the section fails to load
