# engine-shader-inputs Specification

## Purpose
Define the values and textures Phoenix supplies to section shaders without script declarations, compatible with the Phoenix Shader Editor.
## Requirements
### Requirement: Engine-supplied uniforms
Phoenix SHALL fill, when a section shader declares them with the listed type: `t` and `iTime` (seconds since the section start), `tend` (section duration), `beat` (audio beat), `beatPhase`, `vpWidth`, `vpHeight`, `aspectRatio` (all `float`), `iResolution` (`vec3`) and `uCameraPos` (`vec3`, active camera, including a selected model camera).

#### Scenario: Shader uses time without a script line
- **WHEN** a shader declares `uniform float t` and the script has no `uniform` line for `t`
- **THEN** `t` holds the seconds since the section start

#### Scenario: Script value takes precedence
- **WHEN** the script assigns a `uniform` with the name of an engine uniform
- **THEN** the shader receives the script value

### Requirement: Musical beat phase
Phoenix SHALL compute `beatPhase` in `[0, 1)` from the demo time and the `demo_bpm` setting (default 120), and SHALL expose it to shaders and script expressions, independently of the audio-driven `beat`.

#### Scenario: Tempo set in control.spo
- **WHEN** `demo_bpm 120` is configured
- **THEN** `beatPhase` restarts from 0 every half second of demo time

### Requirement: FBO depth and mipmapped color inputs
A `uniform sampler2D` script line naming an FBO SHALL accept `ATTACHMENT:DEPTH`, to sample the FBO depth, and `MIPMAP`, to sample a mipmapped copy of a color attachment.

#### Scenario: Depth based post-processing
- **WHEN** a script declares `uniform sampler2D iChannel1 fbo0 ATTACHMENT:DEPTH`
- **THEN** the shader samples the depth written into FBO 0

### Requirement: Scene camera and range inputs
Phoenix SHALL supply `iProjection`, `iInverseProjection`, `iView`, `iInverseView`, `iCameraRange`, `iSceneDepthRange` and `iSceneRadius`, taken from the camera and the models drawn earlier in the frame, or from the active camera when no model has been drawn.

#### Scenario: Post-processing after a model
- **WHEN** a model is drawn into an FBO and a later quad declares `uniform mat4 iProjection`
- **THEN** it receives the projection used to draw the model

### Requirement: Independent texture units
2D samplers and cubemap samplers of one shader SHALL use different texture units.

#### Scenario: Shader with a 2D texture and a cubemap
- **WHEN** a script assigns both a `sampler2D` and a `samplerCube`
- **THEN** both samplers read their own texture

