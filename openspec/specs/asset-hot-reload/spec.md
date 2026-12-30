# asset-hot-reload Specification

## Purpose
Define how Phoenix applies shader and model changes made while the demo is running, without losing what is on screen.
## Requirements
### Requirement: Keep the last valid shader program
When a changed shader fails to compile or link, Phoenix SHALL keep using its last valid program and SHALL log the error.

#### Scenario: Broken edit
- **WHEN** a loaded shader is saved with a syntax error and reloaded
- **THEN** the sections keep rendering with the previous program

#### Scenario: Editor API reports the failure
- **WHEN** an editor API request reloads a section whose shader fails to compile
- **THEN** the response lists that section as failed

### Requirement: Unchanged shaders are not recompiled
Loading a shader whose source has not changed SHALL keep the current program and its uniform values.

#### Scenario: Section reloaded after a script change
- **WHEN** a section is reloaded and its shader file is unchanged
- **THEN** uniform values set by other sections using that shader are preserved

### Requirement: Reload changed models in slave mode
In slave mode, Phoenix SHALL load a model again when files in its folder are newer than when it was loaded.

#### Scenario: Model re-exported
- **WHEN** a model file is replaced and a section that uses it is loaded again
- **THEN** the section draws the new model

