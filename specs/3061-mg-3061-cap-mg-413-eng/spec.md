# Feature Specification: MG-3061 Undo after a track switch undoes the note edit and keeps the active track

**Feature Branch**: `feat/g-runs-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3061 New capability MG-413 (eng). AC-1: Edit a note, switch active track, Undo: the note
edit is undone and the active track stays; oracle: pass when it holds; planted run where it does not (test must reject)
[c R-B-0020]."

**Capability**: MG-413 focus mode (pass): the person edits only the active track; Alt+Up and Alt+Down in the roll make
another track active (MG-530). Undo (Ctrl+Z, the Edit menu's Undo) steps the song back one edit.

**What exists**: the active track is view state, kept by the roll's track layer model (MG-409), not by the song; Undo
changes only the song. Nothing in the tree proves the pair together: after a track switch, Undo must reverse the song
edit made on the earlier track and must not move the active track back. This feature adds that proof (a named test
with a planted negative); code changes only if the test finds the behaviour broken.

## Clarifications

### Session 2026-12-21

Autonomous run (group-agent rules): documented reversible defaults, no owner questions.

- Q: Which note edit does the test make? → A: A pointer drag of one note of the active track (one undo step), the same
  edit the MG-413 focus tests use; a keyboard nudge would be an equal edit and is not needed twice.
- Q: Should Undo of a song edit ever move the active track to the track it changed? → A: No; the active track is view
  state and only the person's own switch moves it. The planted run "active track went back" is the failure.
- Q: Which Undo is tested, the menu action or the document's Undo? → A: The document's Undo, which the Edit menu's
  Undo and Ctrl+Z call; the menu itself is covered by its own existing tests.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Undo reverses the edit, not the track switch (Priority: P1)

A musician moves a note in the bass, presses Alt+Down to go on to the next track, notices the bass move was wrong and
presses Undo. The bass note goes back to where it was; the roll stays on the track they switched to, so they can keep
working there.

**Why this priority**: it is the whole ask; a track switch is navigation and must never be "undone", and Undo must
still reach the edit made before it.

**Independent Test**: on the multi-track fixture, drag one note of the active track, press Alt+Down, run Undo; compare
the song with the song before the drag and read the active track.

**Acceptance Scenarios**:

1. **Given** track B active and one note of B moved by a drag, **When** the person presses Alt+Down and then Undo,
   **Then** the song is byte-equal to the song before the drag and track C (the next shown track) is still active,
   with drawing and the edit scope on C.
2. **Given** the same steps, **When** Undo runs, **Then** exactly one song change is reported for the Undo and no
   active-track change is reported.
3. **Given** a planted run where, after Undo, the active track went back to B, **When** the oracle reads it, **Then**
   the oracle refuses it.
4. **Given** a planted run where the track switch happened but the note edit was not undone, **When** the oracle reads
   it, **Then** the oracle refuses it.

### Edge Cases

- Redo after that Undo re-applies the note edit and still leaves the active track on C.
- A switch onto a hidden track is not possible (Alt+Down skips hidden tracks); the fixture hides one track and the
  test confirms the switch lands on the next shown track.
- With no edit to undo, Undo changes nothing and the active track stays (existing behaviour, not re-tested here).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a note edit on track X and a keyboard switch to track Y, Undo MUST restore the song to its exact
  state before the edit.
- **FR-002**: That Undo MUST leave Y active (layer model, drawing track and edit scope), and MUST report no change of
  the active track.
- **FR-003**: Redo MUST re-apply the edit and leave Y active.
- **FR-004**: A named test MUST pass on the real roll, editor and document, and its oracle MUST refuse the two planted
  runs of User Story 1 (active track moved back; edit not undone).
- **FR-005**: No new action or shortcut is added; Alt+Up/Alt+Down and Undo/Redo keep their existing keys.

### Key Entities

- **Active track**: the one track the roll edits in focus mode; view state, not part of the song.
- **Undo step**: one song edit; switching the active track makes none.

## Success Criteria *(mandatory)*

- **SC-001**: In the test, the song after Undo equals the song before the drag (1 exact comparison) and the active
  track is C in 3 of 3 places (layer model, drawing track, edit scope).
- **SC-002**: Both planted runs are refused by the oracle (2 of 2).
- **SC-003**: After Redo the edit is back (song equals the song after the drag) and C is still active.

## Assumptions

- The test drives the roll widget, its editor and the song document directly (as the MG-413 focus tests do); the
  Edit menu's Undo calls the same document Undo.
- Offline, no provider; the fixture is the existing multi-track roll fixture.
