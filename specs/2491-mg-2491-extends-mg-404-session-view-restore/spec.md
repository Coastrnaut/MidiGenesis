# Feature Specification: Session view restore keeps the selection, the saved viewport and the music (MG-2491, extends MG-404)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-2491 (rule-8 addition to the passed MG-404 session view restore; source R8-218, unit codex-wave-009:125). AC-1: restore the selection after a view switch @ studio-screen, test backlog.r8_218.ac01, fails on a planted copy where MG-404 behaviour is reverted to its passed state. AC-2: the saved viewport wins over the fit-song policy while the loaded revision is unchanged. AC-3: the fallback touches only the viewport and preferences; the revision content and the selected version are unchanged. AC-4: the resize case; the never-hide-every-track guard, untested today. Start: owner-start.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Is there a cap on how many selected notes a view stores? → A: Yes, 256 (the same cap as hidden tracks, kViewSessionMaxTracks); more is refused with shell.view.too_large, and the 4096-byte limit still applies (FR-001, Edge Cases).
- Q: What content size does the scroll clamp use? → A: The song length in ticks and the number of rows the roll shows, given by the caller with the viewport size in pixels (content width = ticks x zoom, content height = rows x row height); the largest valid scroll is content extent minus viewport extent, never below 0 (FR-005).
- Q: Does a damaged saved view stop the song from opening? → A: No: the song opens with the fit-song layout and the existing "could not be read" message; nothing is written (FR-003, FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The selected notes come back (Priority: P1)

The musician selects some notes, switches to another workspace or closes the song, and comes back. The same notes are selected
again. Notes that no longer exist are dropped from the selection, never invented.

**Why this priority**: AC-1; losing a selection breaks the editing flow.

**Independent Test**: A view with 5 selected notes is saved and read back: the 5 notes are selected. Against a song where 2 of
them were deleted, 3 remain and the count of dropped references is 2. A view saved before this feature (no selection field) reads
back with an empty selection and every other field as before. A planted copy that ignores the stored selection fails.

**Acceptance Scenarios**:

1. **Given** a saved view with selected notes, **When** it is restored, **Then** exactly those notes that still exist are selected.
2. **Given** a view saved by an older MidiGenesis, **When** it is restored, **Then** it restores as it did before (no selection, same viewport).

---

### User Story 2 - The saved viewport is used, not "fit the whole song" (Priority: P1)

On reopen, when a saved view exists for the branch, its zoom and scroll are used. The fit-song layout is used only when no saved
view exists or the saved view cannot be read.

**Why this priority**: AC-2.

**Independent Test**: The opening decision gives "saved" for a readable saved view (with the same or a newer loaded version) and
"fit song" for none or an unreadable one.

**Acceptance Scenarios**:

1. **Given** a readable saved view and the same loaded version, **When** the song opens, **Then** the saved viewport is used.

---

### User Story 3 - Restoring a view never touches the music (Priority: P1)

Whether the view restores, is missing or is damaged, the song's versions, its head and the selected version are unchanged; only
the viewport and the view preference may change.

**Why this priority**: AC-3; a view is a preference, never part of the music.

**Independent Test**: For a restored, a missing and a damaged view, the workspace head, version count and decisions are the same
before and after the restore.

---

### User Story 4 - A smaller window and a view that would hide everything (Priority: P2)

After the window becomes smaller (or the song shorter), a restored scroll position past the end is pulled back so the view still
shows the song. A saved view that hides every track shows them all instead.

**Why this priority**: AC-4.

**Independent Test**: A scroll beyond the content is clamped to the last valid position with zoom and row height unchanged; a view
hiding all 4 of 4 tracks restores with none hidden and reports 4 dropped references.

### Edge Cases

- An empty selection is not written, so views without a selection stay byte-identical to MG-404's encoding.
- A selection of more than 256 notes, or a view over 4096 bytes, is refused with the existing too-large error; it is never cut silently.
- A song with no tracks: the hide guard does not apply (nothing to show).
- The loaded version changed since the view was saved: the viewport is still used, and the selection is matched against the current notes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): A view MUST be able to carry the selected notes; restoring it MUST select exactly the stored notes that still exist and report how many were dropped.
- **FR-002** (AC-1): A view without a stored selection MUST restore exactly as MG-404 does, and a view with an empty selection MUST encode byte-identically to MG-404's encoding.
- **FR-003** (AC-2): When a readable saved view exists for the branch, the opening viewport MUST be the saved one; the fit-song layout MUST be used only when no readable saved view exists. Readable means the stored text decodes without error (not shell.view.malformed, shell.view.version, shell.view.out_of_range or shell.view.too_large). This covers AC-2's unchanged-revision case and, as a stricter rule, a changed revision too (Edge Cases).
- **FR-004** (AC-3): Restoring a view (restored, missing or unreadable) MUST NOT change any version, the branch head, the selected version or the decisions; it reads only the view preference.
- **FR-005** (AC-4): A restored scroll position outside the current content MUST be clamped into it without changing zoom or row height.
- **FR-006** (AC-4): A restored view MUST never hide every track of a song that has tracks.
- **FR-007**: Each AC has a planted copy its test rejects: AC-1 a reconcile that ignores the stored selection (SC-001), AC-2 a decision that returns fit-song for a readable view (SC-002), AC-3 a restore that commits a version (SC-003, caught by the before/after head and count), AC-4 a reconcile without the hide guard (SC-004).
- **FR-008**: Capturing the selection in the studio window and applying it on a switch is delivered by the split MG-2491-gui.

### Key Entities

- **View session** (MG-404): workspace, level, zoom, row height, scroll, inspector, hidden and active tracks; now also the selected notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 stored notes restore; with 2 deleted, 3 restore and 2 are reported dropped; an MG-404 view restores field-for-field equal (test `backlog.r8_218.ac01_restore_selection`).
- **SC-002**: The opening decision is "saved" in 2 of 2 readable cases and "fit song" in 2 of 2 no-view or unreadable cases (test `backlog.r8_218.ac02_saved_viewport_wins`).
- **SC-003**: In 3 of 3 restore outcomes the head, version count and decisions are unchanged (test `backlog.r8_218.ac03_fallback_view_only`).
- **SC-004**: The clamp and the hide guard hold in every case listed in User Story 4 (test `backlog.r8_218.ac04_resize_and_hide_guard`).
- **SC-005**: 4 of 4 planted copies are rejected.

## Assumptions

- The selection is stored by note id; notes keep their ids across versions (MG-325 stable ids).
- The core part is Qt-free; the studio window parts are the split MG-2491-gui.
- The ledger marks MG-2491 "Start: owner-start": the spec is written ahead; implementation waits for the owner's start.
