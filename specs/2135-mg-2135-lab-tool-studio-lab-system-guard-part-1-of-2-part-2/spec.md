# Feature Specification: Empty start state of a new song

**Feature Branch**: `feat/g-lab-2`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-2135 (lab tool, system: guard, part 2: new song start state; source CAP-0511). AC-3: A new song starts
with zero notes and only the structure from the brief, and its state hash matches the recorded empty-start hash. Test
backlog.cap_0511b.ac01_empty_song_start_state [fail: The initial state carries notes from a prior song.]

## Current state on main

No function builds the start state of a new song from its brief alone, and nothing checks that a start state is empty:
`studio song create` makes its draft branch from the current branch, so whatever that branch holds comes along. There
is no recorded empty-start hash.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new song starts clean (Priority: P1)

A system that starts a song from a brief (the song flow, a factory lane, a lab run) gets a start state with zero notes
and only the brief's structure (tempo, meter, length as one section), with a hash that is the same on every run and
machine, so a song can never silently start with another song's notes.

**Why this priority**: it is the acceptance criterion; a carried note makes every later measurement of the song wrong.

**Independent Test**: build the start state of a recorded brief and compare its hash with the recorded hash.

**Acceptance Scenarios**:

1. **Given** the recorded brief (tempo 96, meter 3/4, 20 seconds), **When** the start state is built, **Then** it has
   0 notes, 0 chords, 0 motifs, 0 tracks, tempo 96, meter 3/4 and one section of 11 bars (20 s x 96/60 = 32 beats =
   10.67 bars of 3 beats, rounded up), and its hash equals the hash recorded in the fixture.
2. **Given** a start state that carries one note of a prior song, **When** it is checked against its brief, **Then** it is
   refused with `composer.start.carried_notes`, naming the count.
3. **Given** a start state built from another brief, **When** it is checked against this brief, **Then** it is refused
   with `composer.start.structure`.
4. **Given** a brief with no tempo, meter or duration, **When** the start state is built, **Then** it has the defaults
   (120 qpm, 4/4) and no section, still with zero notes.

### Edge Cases

- Chords or motifs carried over are refused as `composer.start.carried_material`.
- The build is deterministic: two runs give byte-identical states and hashes.

## Clarifications

### Session 2026-12-20

- Q: What is "only the structure from the brief"? → A: Tempo (brief tempo, else 120 qpm), meter (brief meter, else 4/4)
  and, when the brief gives a duration, one section labelled "song" whose bar count is the duration in beats divided by
  the meter's beats per bar, rounded up (at least 1). The title comes from the brief's prompt. Instruments are not
  turned into tracks: a track is made by the first generation step, never by the start state. (Lead decision,
  reversible.)
- Q: Does the start state claim a key or a tempo the brief did not give? → A: No. The brief has no key field, so the
  key stays the default and is marked not declared; the tempo is marked declared only when the brief gives one. A later
  step that chooses them declares them.
- Q: What is the state hash? → A: SHA-256 hex of the song's canonical JSON (the project's existing deterministic
  serialization), so it changes only when the brief's structure changes.
- Q: Where is the guard applied in this feature? → A: As a Qt-free core function (`composer` module) plus its test; the
  song flow and the factory call it in a follow-up id (risk recorded), because changing the draft-branch base of
  `studio song create` changes recorded flows.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The core MUST build a song start state from a brief alone, with zero notes, chords, motifs and tracks and
  only the structure defined in Clarifications; key never declared, tempo declared only when the brief gives one.
- **FR-002**: The core MUST compute a state hash (SHA-256 hex of the canonical song JSON).
- **FR-003**: The core MUST check a given start state against its brief and refuse: notes present
  (`composer.start.carried_notes`, naming the count), chords or motifs present (`composer.start.carried_material`), or
  any other difference from the brief's start state (`composer.start.structure`).
- **FR-004**: A fixture MUST record one brief and its empty-start hash; the test compares the built hash with it.
- **FR-005**: The functions MUST be Qt-free, deterministic and free of I/O.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The recorded brief's start state has 0 notes and its hash equals the recorded hash.
- **SC-002**: All three planted bad start states (carried note, carried chord, other brief) are refused with their codes.

## Assumptions

- `briefTitle`, `SongBrief` and the song JSON serialization are the existing composer and core functions.
- No locked CHART metric is involved.
