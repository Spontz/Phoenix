# model-camera-rendering Specification

## Purpose
Define how Phoenix views a scene through cameras stored in model files and through the scripted camera sections.
## Requirements
### Requirement: Model camera projection and view
A selected model camera SHALL use the vertical field of view and clip planes declared by the file, and the view given by its node, including its animation.

#### Scenario: glTF camera
- **WHEN** a glTF camera with a 45 degree vertical field of view is selected
- **THEN** the scene is framed with a 45 degree vertical field of view

### Requirement: Scripted camera orientation
By default, `cameraTarget` SHALL look exactly at its target, and `cameraFPS` in formula modes SHALL keep the scripted up vector (`UpX`, `UpY`, `UpZ`) as its upright direction.

#### Scenario: Target camera without angles
- **WHEN** a `cameraTarget` section sets position and target only
- **THEN** the target is at the center of the screen

