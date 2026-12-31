# Feature Specification: MG-4127 Coming back from a finding keeps the selected notes

**Feature Branch**: `fix/studio-faults`
**Created**: 2026-12-22
**Status**: Draft
**Ledger**: MG-4127, a fault found by the re-check of MG-3113 (C:/GIT/MidiGenesis-tmp/rechecks/MG-3113.md, G1). MG-3113's
FR-004 says the person's selection stays when a finding is opened and when they come back.

**The fault, confirmed on fb5dd0b012**: opening a finding on another track makes that track the active one; in focus mode
the roll then edits only that track and drops every selected note outside it. Alt+Left brings back the track, zoom and
scroll, but not the notes. The roll does not announce the drop, so the shared selection (and the inspector reading it)
still names notes that the roll shows as unselected.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Which views remember notes? → A: Only the view recorded when a finding is opened. Views recorded while resting keep no notes, so ordinary Alt+Left after scrolling never changes a selection. Other track switches in focus mode still drop notes as today (outside this fault; FR-004 makes the drop visible).
- Q: How is "the person changed the selection" told apart? → A: When going back, if every note the roll holds is among the remembered ones (in focus mode the opening usually leaves none), the remembered notes come back. If the roll holds any other note, apart from notes that an earlier step of the history (back or forward) selected again, the person chose something new, and it stays as far as it can still be edited there. Only deselecting some of the remembered notes is therefore undone by the return; that is accepted as the simple rule.
- Q: Does the restored selection reach the shared selection? → A: Yes; it is announced like any selection the person makes, so the inspector names it too.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Back from a finding, my notes are still selected (Priority: P1)

The musician selects two notes of the part they are working on, opens a finding on another track to look at it, and
presses Alt+Left. They are back where they were, with the same two notes selected, ready to go on.

**Why this priority**: losing a selection while only looking at something breaks the person's work and is what MG-3113
promised not to do.

**Independent Test**: in the studio window (offscreen), select two notes on track B, press Enter on a finding of track A,
then Alt+Left: the roll and the shared selection hold the same two notes.

**Acceptance Scenarios**:

1. **Given** two notes selected on track B, **When** a finding on track A is opened and then Alt+Left is pressed,
   **Then** the same two notes are selected in the roll and in the shared selection.
2. **Given** the same, **When** one of the two notes was deleted while the finding was shown, **Then** Alt+Left selects the
   remaining note only.
3. **Given** the person selected other notes while the finding was shown, **When** they press Alt+Left, **Then** their new
   selection is kept where it can still be edited, and the earlier notes are not forced back.
4. **Given** a build where only the scope changes back (the notes are not restored), **When** the check runs, **Then** it
   fails.

---

### User Story 2 - The roll and the inspector agree while the finding is shown (Priority: P1)

While the finding is shown, the roll and the inspector name the same selection: notes that the roll can no longer edit
are not still listed elsewhere as selected.

**Why this priority**: an inspector that names notes the roll shows as unselected misleads the next edit.

**Independent Test**: after opening the finding, the shared selection equals the roll's selection.

**Acceptance Scenarios**:

1. **Given** focus mode and two notes selected on track B, **When** a finding on track A is opened, **Then** the roll and
   the shared selection hold the same notes (none of track B).
2. **Given** a finding on the same track, or multi-track mode, **When** it is opened, **Then** the selection is unchanged
   (nothing was dropped).

### Edge Cases

- No note selected when the finding is opened: nothing is restored; the view returns as today. This holds also when
  notes were remembered for the same place before: opening a finding again from it with nothing selected replaces them
  with nothing (FR-001).
- The person goes forward to the finding again and back again: the notes are restored again.
- The person opens a second finding from the first one and goes back twice: each return restores what was selected
  before that step, also when notes were selected at the first finding (FR-003).
- The track of the notes is deleted meanwhile: its notes are left out, the view returns as MG-3113 says (the place in
  the song is shown and the active track stays).
- Undo and redo are unchanged: restoring a selection is not an edit.
- The remembered notes stay with that place while it is in the history and no finding is opened from it again: a
  later Alt+Left or Alt+Right to it with nothing selected selects them again (accepted; no music changes, and the person
  can deselect).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Opening a finding MUST remember the notes selected at that moment with the view it records, replacing
  what was remembered for that view before, also when nothing is selected.
- **FR-002**: Going back to that view MUST select the remembered notes that still exist and can be edited there.
- **FR-003**: If the roll holds a note when going back that is not among the remembered ones, the person chose something
  new, and going back MUST keep their selection instead, as far as it can still be edited there. A note that an earlier step of the history selected again at the
  view being left is not a new choice.
- **FR-007**: Only the view recorded when a finding is opened remembers notes; views recorded while resting remember none.
- **FR-008**: A restored selection MUST be announced like one the person makes, so the shared selection and the inspector
  name it.
- **FR-004**: When a change of the edited tracks drops selected notes, the roll MUST announce the new selection so that
  the shared selection and the inspector name the same notes.
- **FR-005**: Restoring a selection MUST NOT change the song, the undo or the redo history.
- **FR-006**: The view history stays view state only: never stored, never part of the song.

### Key Entities

- **Remembered notes**: the ids of the notes selected when a finding was opened, kept with the view recorded then.

## Success Criteria *(mandatory)*

- **SC-001**: 2 of 2 notes selected again after Alt+Left; 1 of 1 when the other was deleted.
- **SC-002**: While the finding is shown, the roll's and the shared selection are equal (0 notes differ).
- **SC-003**: The planted build (scope change alone) is caught.
  Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.
- **SC-004**: 0 song changes and 0 undo steps from opening and returning.

## Assumptions

- MG-4126 (the active track resets after every document change) is recorded as passed, and its code (228ab609f4) is
  contained in this branch, so AC-4 (built after or with it) is met.
- The test goes the person's way: the real studio window offscreen, keys Enter and Alt+Left.
