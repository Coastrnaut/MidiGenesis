# Feature Specification: Commit and Undo timed separately on the million-note song

**Feature Branch**: `feat/w1-g001-provider` (group branch; spec folder `1295-mg-1295-privacy-provider-performance-bench-musician-persist`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-1295 Privacy/provider: performance bench, musician: persist. AC-1: Measure
release-to-commit and user Undo separately on the million-note fixture. Verify original note multiset restored. Plant
fast preview with slow store/undo."

## Context

The interaction latency bench (MG-545) times the drag preview and the commit of one note move, but undoes each edit
untimed. A song where the preview is fast but storing the edit or undoing it takes seconds would pass it. The
musician's edit is only safe once it is stored, and Undo must bring the song back exactly.

## Clarifications

### Session 2026-12-18

Autonomous run (lead brief: documented defaults, no owner questions).

- Q: Which note is moved? → A: The first note of the third track, one semitone up (deterministic; notes1m is seeded).
- Q: How are the planted delays tested without waiting 15 s? → A: The verdict logic is checked on a small song with
  small budgets (50 ms) and planted stages slowed by 120 ms; the notes1m run checks the real figures (FR-003, FR-004).
- Q: Is the bench a product command or a test? → A: A Qt-free library function in the workspace module used by the
  CTest check; no new CLI command in this item.
- Q: Are the figures written anywhere? → A: Printed by the check (one line with the three figures); no evidence file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Store and Undo are measured on their own (Priority: P1)

On the million-note stress song (MG-543 case notes1m) a musician moves one note: the preview, the release-to-commit
(the edit stored as a new version) and then a user Undo are each timed separately, and after Undo the song holds
exactly the notes it held before the edit.

**Why this priority**: it is the acceptance item.

**Independent Test**: a Qt-free run on the notes1m song in a memory workspace.

**Acceptance Scenarios**:

1. **Given** the notes1m song in a workspace, **When** one note is moved and released, **Then** the bench reports the
   preview time, the release-to-commit time and the Undo time as three separate figures, the commit adds one version
   and the Undo adds one version.
2. **Given** the Undo, **Then** the multiset of notes (track, start, duration, pitch, velocity) equals the original and
   differs from the edited song.
3. **Given** stage budgets (preview 250 ms, release-to-commit 15 s, Undo 15 s on notes1m), **When** every stage is
   within budget and the notes are restored, **Then** the verdict passes; timing budgets are enforced in optimized
   builds only (unoptimized builds report the figures).

### User Story 2 - A fast preview cannot hide a slow store or Undo (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a planted run whose preview is fast but whose store and Undo are each slowed past their budgets, **Then**
   the verdict fails and names release-to-commit and Undo (not the preview).
2. **Given** a planted Undo that does not restore the song, **Then** the verdict fails on the note multiset.

### Edge Cases

- The edit does not change the song (no note moved): refused, nothing is timed as a commit.
- The commit or Undo returns an error: the verdict fails with the error code.
- A stage figure is never reported for a stage that did not run.

## Requirements *(mandatory)*

- **FR-001**: The bench MUST time preview, release-to-commit and Undo separately.
- **FR-002**: The bench MUST check that Undo restores the original note multiset (ids ignored) and that the edit
  changed it.
- **FR-003**: The verdict MUST name every stage over its budget and fail when the multiset is not restored.
- **FR-004**: Budgets MUST be per stage; the timing verdict applies in optimized builds only.
- **FR-005**: The bench MUST use the shared workspace commit and Undo paths (no special fast path) and send nothing.

### Key Entities

- **Stage timing**: stage name, milliseconds, ran or not.
- **Bench verdict**: pass, stages over budget, multiset restored, error.

## Success Criteria *(mandatory)*

- **SC-001**: On notes1m, three separate figures are reported and Undo restores 100% of the original notes.
- **SC-002**: The planted slow store/Undo run fails naming both stages; the planted no-restore Undo fails.
- **SC-003**: Release-to-commit and Undo each stay within 15 s on notes1m in an optimized build on the baseline host.

## Assumptions

- "Release-to-commit" is from the gesture's release to the new version stored by the shared workspace service; the
  in-memory edited song is built in the preview stage.
- The memory workspace store is used (no disk); the SQLite store's cost is covered by MG-547's store checks.
- No carried rows are merged into this item.
