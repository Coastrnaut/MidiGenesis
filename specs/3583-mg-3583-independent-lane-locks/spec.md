# Feature Specification: Independent per-lane locks

**Feature Branch**: `feat/mg-3580-3584-lane-identity`

**Created**: 2026-12-14

**Status**: Draft

**Input**: Lead brief group 1b, MG-3583: "Independent per-lane locks across edit, reopen and export." Codex steer/codex d40c4f92a: each lane has a stable ID, a duplicate-safe name and an independent lock.

## What exists today

Read at integ/build-1000 1ca4de95a.

- Each track has its own lock flag, saved with the song. The lock check before saving (MG-829, MG-3558) follows tracks by their stable ID, so a locked track is protected even when another track has the same name.
- Lock edits name a track by ID, or by a name only one track has (MG-829).
- The lock summary that agents, templates and the document bridge see lists locked tracks by **name only**. With two tracks named "Guitar", "Guitar is locked" does not say which one, and moving the lock from one Guitar to the other leaves the summary unchanged, so the template check and the document bridge do not notice the lock moved.
- There is no lane-level call to lock or unlock a lane by the references of MG-3580 (name or `id:<n>`).
- Export: MIDI files have no lock; per-port songs (MG-3582) copy tracks with their flags.

## Clarifications

### Session 2026-12-14

Answered with documented, reversible defaults (build-1000 rules).

- Q: How does the lock summary tell same-named locked lanes apart without changing today's summaries? → A: It keeps the list of locked names and adds a list of the IDs of locked lanes whose name is shared with another lane or empty. The ID list is saved (as `track_ids`) only when it is not empty, so summaries, envelopes and hashes of songs without such lanes are byte for byte as before.
- Q: Which lock comparisons use the ID list? → A: Every comparison of two lock summaries (template alternatives, the document bridge) treats a listed ID like a locked name, so moving a lock between same-named lanes counts as a lock change.
- Q: How is a lane locked by reference? → A: With the MG-3580 rules: a unique name or `id:<n>`; a shared name is refused (`lane.ambiguous`) and the song is unchanged.
- Q: When a lane is renamed so that its name becomes shared, does an older summary still compare equal? → A: No; the newer summary lists the lane's ID and the comparison reports the change. A rename alone is a lock-summary change only when a locked lane is involved (as today for any rename of a locked lane).
- Q: Does locking a lane change its notes' own lock flags? → A: No; the lane lock and note locks stay separate (as today).
- Q: What does "across export" mean when MIDI files cannot hold locks? → A: Locks survive saving and reopening the song and the per-port songs of an export plan. A MIDI file carries no lock (unchanged); this is stated, not hidden.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lock one of two lanes with the same name (Priority: P1)

**Why this priority**: 32-lane songs repeat names (two "Guitar" chairs); a lock must protect exactly the lane chosen.

**Independent Test**: lanes 31 and 32 both named "Horn"; lock lane 32 by `id:<n>`.

**Acceptance Scenarios**:

1. **Given** lanes 31 and 32 named "Horn", **When** lane 32 is locked by `id:<n>`, **Then** only lane 32 is locked; locking by "Horn" is refused with both IDs and nothing changes.
2. **Given** lane 32 locked, **When** lane 31's notes change, **Then** the lock check lets it save; **When** lane 32's notes change, **Then** it is refused naming `'Horn' (id <n>)`.
3. **Given** lane 32 locked, **When** the lanes are reordered, **Then** the lock stays with lane 32's ID.

### User Story 2 - The lock summary says which lane (Priority: P1)

**Independent Test**: lock summaries of songs with unique and with shared names.

**Acceptance Scenarios**:

1. **Given** a locked lane whose name no other lane has, **When** the summary is made, **Then** it is exactly as today (no `track_ids`).
2. **Given** locked lane 32 named like lane 31, **When** the summary is made, **Then** it lists "Horn" and the ID of lane 32 under `track_ids`.
3. **Given** the lock moves from lane 31 to lane 32, **When** the two summaries are compared, **Then** they differ.

### User Story 3 - Locks survive reopen and export (Priority: P1)

**Independent Test**: save, reopen, plan and split a 32-lane song with some lanes locked.

**Acceptance Scenarios**:

1. **Given** lanes 2, 17 and 32 locked, **When** the song is saved and reopened, **Then** exactly those lanes (by ID) are locked.
2. **Given** the same song, **When** it is planned on 3 ports and split, **Then** each per-port song has the same locked lanes by ID.

### Edge Cases

- Unlocking an unlocked lane or locking a locked one: no change, no error.
- An unknown reference: `lane.unknown`, nothing changes.
- A lane with an empty name that is locked: listed under `track_ids` (its name tells nothing).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A lane MUST be lockable and unlockable by a lane reference (MG-3580); an ambiguous or unknown reference MUST change nothing, and setting a lane to the state it already has is accepted without change.
- **FR-002**: The lock of a lane MUST follow its stable ID through edits, reordering, save and reopen.
- **FR-003**: The lock summary MUST list the IDs of locked lanes whose name is shared or empty, in song order, saved as `track_ids` only when not empty.
- **FR-004**: Comparisons of two lock summaries MUST treat a change in that ID list as a lock change.
- **FR-005**: Per-port songs of an export plan MUST keep every lane's lock.

### Key Entities

- **Lock summary**: locked names, IDs of locked lanes whose name does not identify them, locked notes, chords, sections, regions.

## Success Criteria *(mandatory)*

- **SC-001**: With 32 lanes and repeated names, locking one lane changes the lock of exactly 1 lane.
- **SC-002**: 100% of lock summaries of songs whose locked lanes have unique names are byte for byte as before.
- **SC-003**: Moving a lock between two same-named lanes is detected in 100% of summary comparisons.

## Assumptions

- Tests written and compiled, not run (build-1000).
- MIDI files keep carrying no lock.
