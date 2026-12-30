# engine-logging Specification

## Purpose
Define the durability of the engine log, used to diagnose crashes and hangs.
## Requirements
### Requirement: Log lines are written immediately
Every entry written to `demo_log.txt` SHALL be flushed to the operating system when it is logged, from any thread.

#### Scenario: Process killed
- **WHEN** the process is terminated while running
- **THEN** the log ends with a complete line that includes the last messages

