# Feature Specification: Edit apply names a note that a move takes out of the key

**Feature Branch**: `fix/part-edit-faults`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4152 (re-check of MG-2279, G2; report `MidiGenesis-tmp/rechecks/MG-2279.md`). Acceptance: "AC-1: F moved
from a C major bar to a G major bar gives one warning [planted: the pitch condition] | AC-2: a move inside C major gives
none".

Fault confirmed by reading the code at fb5dd0b012 (not cured by batch P): `studio edit apply` passes a moved note to the
left-key check only when its pitch changed (`src/cli/studio/studio_edit.cpp:263`), so a move in time across a key change
is never named. Smallest testable reading: a note counts as moved when its place or its pitch changed; for a `move` op
the warning says "moving puts" instead of "transposing moves".

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Is the motif answer's warning text changed too? → A: No: only `studio edit apply` words a `move` op as "moving
  puts"; the shared check and the motif answer keep their text.
- Q: Which window path is covered? → A: The command line only; the window's piano roll has its own edit path, not named in
  this id's acceptance.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A move across a key change is named (Priority: P1)

A musician moves an F from bar 1 (C major) to bar 2 (G major, where F is outside the key). The edit is written as asked and
one warning names F4 and G major.

**Why this priority**: today such a move is silent.

**Independent Test**: `studio edit apply` with `{"op":"move","notes":[F],"delta_ticks":1920}` on a song in C major
changing to G major at bar 2: exit 0, one warning naming F4 and G major.

**Acceptance Scenarios**:

1. **Given** the song above, **When** the F is moved one bar later, **Then** one warning `op 1: moving puts 1 note out of
   the key: F4, first at bar 2, outside G major; ...`, and the note is written.
2. **Given** a song in C major only, **When** an E is moved one bar later, **Then** no warning.
3. **Given** the same song, **When** C is transposed up one semitone, **Then** the existing transpose warning is unchanged.

### Edge Cases

- A move with a new pitch and a new place: one warning when the note left the key (counted once).
- A drum note or a song without a declared key: no warning (as before).
- A note already outside the key before the move: no warning (as before).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio edit apply` MUST check a note named by a `move` or `transpose` op for leaving the key when its place
  or its pitch changed.
- **FR-002**: For a `move` op the warning MUST start "moving puts"; a `transpose` op keeps "transposing moves".
- **FR-003**: The notes MUST be written as asked; the warning never refuses the edit.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted move gives exactly 1 warning naming F4 and G major; the move inside C major gives 0.
- **SC-002**: The MG-2279 test passes unchanged.

## Assumptions

- The key at a place is the song's key changes (MG-2279's `keyAt`); no provider, no network.
