## Context

Sections were initialized once, and a seek re-initialized only the sections of the time it left. See `proposal.md`.

## Goals / Non-Goals

**Goals:**
- The same state after reaching a time by playing, seeking or looping, for sections that can rebuild it.

**Non-Goals:**
- Simulating particles for an arbitrary time after a seek.

## Decisions

- **Mark sections outside their time range as not initialized**, so they are initialized on the next entry.
- **Detect jumps in the sections that simulate** (backwards while playing, or more than one second), so rewinding in small steps while paused does not reset them.
- **Flush every log line** (about 2 microseconds each) instead of flushing periodically, so the last line before a hang is kept.

## Risks / Trade-offs

- [`compute3D` with `fEveryFrame 0` runs again on every entry] -> required for correct results after a seek.
