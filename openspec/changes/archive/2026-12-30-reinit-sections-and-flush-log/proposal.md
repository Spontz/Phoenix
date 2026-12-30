## Why

After a seek or a loop, sections kept the state of their previous run (particle trails, accumulation, compute results), pausing erased trails, and the log could lose its last lines when the process was killed.

## What Changes

- A section is initialized again every time the demo enters its time range.
- Pausing and resuming only restarts the sound.
- Particle emitters and `efxAccum` restart on a jump in time and keep their state while paused.
- Every log line is written to disk immediately.

## Capabilities

### New Capabilities
- `section-lifecycle`: when sections are initialized and how stateful sections react to time changes.
- `engine-logging`: durability of the log file.

### Modified Capabilities

None.

## Impact

Section layer, demo kernel, emitter and `efxAccum` sections, particle systems and logger. Documented in `docs/scripting.md`, `docs/configuration.md` and the section pages.
