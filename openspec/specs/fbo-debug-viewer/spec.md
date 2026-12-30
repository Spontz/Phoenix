# fbo-debug-viewer Specification

## Purpose
Define how FBO attachments, including depth, can be inspected in debug mode.
## Requirements
### Requirement: Depth selectable in the viewer
"Fbo detail" (key 3) and "Fbo grid" (key 4) SHALL let the attachment arrows cycle through the color attachments and then the depth buffer of each FBO, including depth format FBOs.

#### Scenario: Select depth from the first color attachment
- **WHEN** the left attachment arrow is pressed on color attachment 0
- **THEN** the depth buffer is shown

### Requirement: Readable depth image
The depth view SHALL show the written depth range from dark (near) to light (far), pixels never written in blue, and the lowest and highest written values on hover. A "Raw values" option SHALL show the stored values from black (0) to white (1).

#### Scenario: Two objects at different distances
- **WHEN** an FBO holds a near and a far object
- **THEN** the near one is darker than the far one and the background is blue

### Requirement: Viewing does not change the demo
Showing the depth view SHALL NOT change the demo image or the FBO contents.

#### Scenario: Viewer open during playback
- **WHEN** the depth view is open
- **THEN** the demo renders as without it

