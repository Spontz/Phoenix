# fbo-drawing Specification

## Purpose
Define how the sections that draw FBO attachments sample them.
## Requirements
### Requirement: drawFbo2 filter parameter
`drawFbo2` SHALL sample its FBO attachment with bilinear filtering when `fFilter` is 1 and without filtering when it is 0, regardless of `fbo_N_useFilter`, without affecting other sections that sample the FBO.

#### Scenario: Pixelated FBO
- **WHEN** a small FBO is drawn fullscreen with `fFilter 0`
- **THEN** its texels are visible as sharp blocks

#### Scenario: Following sections
- **WHEN** another section samples the same FBO after a `drawFbo2` with `fFilter 0`
- **THEN** it uses the filtering of the FBO

