# rendering-settings Specification

## Purpose
Define the behaviour of screen rendering options and of effects that depend on the FBO configuration.
## Requirements
### Requirement: Screen multisampling
With `gl_multisample 1`, Phoenix SHALL render the window with 4x multisampling, and framebuffer streaming SHALL send the resolved image.

#### Scenario: Antialiasing with streaming
- **WHEN** multisampling and streaming are both enabled
- **THEN** the streamed frames contain the antialiased image

### Requirement: Motion blur FBO requirements
`efxMotionBlur` SHALL fail to load, with a logged error, when its FBO does not exist or has fewer than 2 color attachments, and SHALL keep working when the FBOs are recreated.

#### Scenario: FBO with one attachment
- **WHEN** `efxMotionBlur` names an FBO with a single color attachment
- **THEN** the section is not loaded and the log explains why

