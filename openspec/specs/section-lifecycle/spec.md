# section-lifecycle Specification

## Purpose
Define when Phoenix initializes sections and how sections with state between frames react to pause, seek and loop.
## Requirements
### Requirement: Initialization on every entry
A section SHALL be initialized again each time the demo enters its time range, whether by playing, seeking or looping.

#### Scenario: Seek back to a compute section
- **WHEN** the demo seeks to a `compute3D` section with `fEveryFrame 0` that ran before
- **THEN** the compute shader runs again

### Requirement: Pause and resume keep state
Resuming playback SHALL restart only the sound sections.

#### Scenario: Resume with particle trails
- **WHEN** the demo is paused and resumed while an emitter is active
- **THEN** its trail is preserved

### Requirement: Emitters restart after time jumps
`drawEmitterScene` and `drawEmitterSpline` SHALL start with no particles when entered and after a loop or a seek of more than one second or backwards while playing, or of more than one second while paused.

#### Scenario: Loop
- **WHEN** the demo loops back to an emitter section
- **THEN** no particle from the previous pass remains

### Requirement: Accumulation restarts after time jumps
`efxAccum` SHALL discard its trails when entered or when time goes back, and SHALL keep them while paused. A restart while paused SHALL show the current frame.

#### Scenario: Pause during accumulation
- **WHEN** the demo is paused inside an `efxAccum` section
- **THEN** the accumulated image stays visible

