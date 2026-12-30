# matrix-section-instancing Specification

## Purpose
Define the behaviour of the sections that draw many copies of models.
## Requirements
### Requirement: Copy count names
In the folder matrix sections, the expression variables `copies` and `instances` SHALL both hold the number of copies of each model.

#### Scenario: Script uses either name
- **WHEN** an expression uses `copies` or `instances`
- **THEN** it evaluates to the number of copies

### Requirement: Independent instance data
Each instanced section SHALL keep its own instance matrices per model, sized for its number of copies, without affecting other sections that draw the same model.

#### Scenario: Two sections instance the same model
- **WHEN** two instanced sections draw one model with different copies
- **THEN** each draws its own copies

#### Scenario: Folder with several models
- **WHEN** an instanced folder section draws several models
- **THEN** every copy of every model is placed by its own matrix and no memory is overrun

### Requirement: Model camera in matrix sections
Matrix sections drawing a model with a selected model camera SHALL send that camera's view and projection to every draw.

#### Scenario: Animated model camera
- **WHEN** a matrix section uses a model camera
- **THEN** all copies are seen through it

