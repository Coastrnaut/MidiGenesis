# Feature Specification: Renaming a track or section leaves realised notes unchanged

**Feature Branch**: `feat/mg-1226-1239-workspace`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1271. Renaming a track or section leaves the realised notes unchanged. AC-1: rename
track lead to melody: canonical MIDI bytes identical (dev plan, fixed seed) (fail: name-keyed substreams, today).
AC-2: a real edit of one cell changes only that cell (fail: global reseed)."

## Clarifications

### Session 2026-12-12

Resolved by the agent with reversible defaults (no owner question, per the standing autonomy rule):

- Q: Should position keys become the default now? → A: No; the default stays `name` so historical fixture hashes are preserved (CLAUDE.md: preserve fixture hashes or version changes explicitly). Switching the default is a separate version decision.
- Q: What is the section index for a section used several times? → A: The index of the first section entry with that name in the arrangement, so repeated uses keep sharing draws as today.
- Q: Which plan is "the dev plan"? → A: A small inline test plan (two sections, lead and bass) compiled with seed 7, no external fixture.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Rename without new music (Priority: P1)

A person renames the track `LEAD` to `MELODY` (or the section `B` to `CHORUS`) in an MGL plan and compiles again with
the same seed. Today every note of that track (or section) changes, because each cell's random draws are keyed by the
names. With position-keyed cells the notes stay exactly the same; only the names change.

**Why this priority**: a rename silently rewriting the music is the planted failure.

**Independent Test**: compile a dev plan with a fixed seed, rename one track and one section, compile again, compare
the canonical MIDI.

**Acceptance Scenarios**:

1. **Given** a dev plan compiled with seed 7 and position-keyed cells, **When** the track `LEAD` is renamed `MELODY`,
   **Then** the canonical MIDI bytes are identical.
2. **Given** the same plan, **When** the section `B` is renamed `CHORUS` everywhere it appears, **Then** the canonical
   MIDI bytes are identical.
3. **Given** the same plan compiled with name-keyed cells (today's default), **When** the track is renamed, **Then**
   the notes differ (this documents the old behaviour the option fixes).

---

### User Story 2 - A real edit changes only its own cell (Priority: P1)

**Why this priority**: a global reseed would make every small edit rewrite the whole song.

**Acceptance Scenarios**:

1. **Given** the plan, **When** one cell's engine parameter (one track in one section) changes, **Then** only that
   track's notes inside that section differ; every other track and section is identical.

### Edge Cases

- A section used several times keeps sharing one key across its uses (as today with the name).
- Reordering tracks or sections is a real change; the keys follow the new positions.
- The canonical MIDI excludes names: track name and marker meta events are normalised before comparing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The compiler MUST offer a cell seed key mode: `name` (default, today's keys; every existing output stays
  byte-identical) and `position` (keys from the track's declaration index and the index of the section's first
  declaration).
- **FR-002**: With `position`, renaming a track or a section MUST leave every realised note (start, duration, pitch,
  velocity, channel, program) unchanged for the same plan and seed.
- **FR-003**: With either mode, a change to one cell's settings MUST change only that cell's notes.
- **FR-004**: Every per-cell random step (engine, variation, tension, tension shape) MUST use the same key mode.
- **FR-005**: The canonical MIDI used for comparison is the standard MIDI file of the compiled song with track names
  and section markers replaced by fixed placeholders.

## Success Criteria *(mandatory)*

- **SC-001**: Track and section renames give identical canonical MIDI bytes with `position` (name-keyed draws fail).
- **SC-002**: A one-cell edit changes notes in exactly 1 track-section cell (a global reseed fails).
- **SC-003**: The default mode leaves the existing compiled fixtures byte-identical (no fixture hash changes).

## Assumptions

- Making `position` the default would change historical fixture hashes; that needs an explicit version decision, so
  this feature adds the mode and leaves the default (recorded as a follow-up for the lead).
- The mode is a compiler option for callers in this feature (tests, tools); a studio CLI flag or an MGL header line to
  select it is a follow-up.
