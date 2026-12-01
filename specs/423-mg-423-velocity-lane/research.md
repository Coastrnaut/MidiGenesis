# Research: MG-423 Velocity lane

Sources S614, S615 (docs/research/sources.json; notes in docs/round3/research/velocity-lane.md).

## Group drag semantics

- Decision: Dragging a selected bar moves all selected velocities by the same delta and stops when any note reaches 1 or 127 (differences kept); Alt continues per note to its own limit.
- Rationale: S615 documents that relative differences are kept and editing stops at a limit, with a modifier to continue per note; S614 documents dragging a group to a limit to set a shared value. The default protects the phrase's internal dynamics.
- Alternatives: Always per-note clamping (loses shape silently).

## Ramps

- Decision: A ramp line (Shift-drag on empty lane space) or the R key interpolates linearly by start time across the selected notes, rounded half away from zero, clamped.
- Rationale: S614's ramp start/end set the first and last selected notes with the notes between spaced evenly; interpolating by time (not by index) keeps rhythm-aware crescendi.
- Alternatives: Index-even spacing (S614's literal description; differs for uneven rhythms).

## Audition

- Decision: Re-sound the dragged note when its previewed velocity changes, through the existing audition output.
- Rationale: S615: with MIDI out active, the note is heard while its velocity changes.

## Range

- Decision: 1..127 (velocity 0 is a note-off in MIDI and is excluded, as in the song model); S615 lists 0..127 for its own model.
