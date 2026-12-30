## ADDED Requirements

### Requirement: Animation length available to scripts
`drawScene`, `drawSceneMatrix` and `drawSceneMatrixInstanced` SHALL expose the read-only expression constant `AnimationDuration`, the length in seconds of the selected animation, or 0 without one.

#### Scenario: Hold the last frame
- **WHEN** a script sets `AnimationTime:=min(t, AnimationDuration*0.999)`
- **THEN** the animation plays once and stays on its last frame
