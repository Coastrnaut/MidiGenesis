# Feature Specification: Passage and track undo that keeps later independent changes

**Feature Branch**: `feat/g-pianoroll-2`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1576 (CAP-0204 part 4; actor musician; artifact piano roll; edit history: passage and track undo). AC-4:
Undoing a passage or a track change reverts only that passage or track and keeps later independent changes to other
tracks; an overlapping later change is reported as a conflict instead of being lost. Test
`backlog.cap_0204.ac04_scoped_undo_keeps_independent_changes` (fail: Undo reverts later changes to other tracks, or
silently drops an overlapping one; track undo restores other tracks too). AC-5 is merged into AC-4.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Undo one track or passage without losing later work (Priority: P1)

A musician rewrote the bass line, then edited the drums and the lead. They decide the old bass was better. Plain undo
would first throw away the lead and drum edits. Instead they undo "the last change to the bass track" (or to the selected
bars of it): only the bass notes that change touched go back; the drum and lead edits stay. If something later touched
the same bass notes, the studio says which notes conflict and changes nothing.

**Why this priority**: linear undo forces musicians to lose good later work to recover an earlier part.

**Independent Test**: make three changes on two tracks, undo the first one scoped to its track (and to its bars), and
check that only those notes return; then plant a later change to the same notes and check the conflict refusal.

**Acceptance Scenarios**:

1. **Given** a change to track A followed by changes to track B, **When** the musician undoes the track A change scoped
   to track A, **Then** track A's notes changed by it return to their earlier state, track B keeps its later changes, and
   the result is one new undo step.
2. **Given** a change that touched bars 1-4 of track A, **When** it is undone scoped to bars 1-2 of track A, **Then**
   only the notes of bars 1-2 return; bars 3-4 keep the change.
3. **Given** a later change edited or deleted a note the scoped change had also edited, **When** the scoped undo is
   asked, **Then** it is refused (`pianoroll.undo_conflict`) naming the notes (track, bar, pitch), and the song is
   unchanged.
4. **Given** a later note now sits where a restored note would go (same track, same pitch, overlapping time), **When**
   the scoped undo is asked, **Then** it is refused as a conflict, naming that note.
5. **Given** a whole-track scope and a change that renamed the track or changed its settings, **When** it is undone,
   **Then** the track's settings return too, and no other track's settings change.

### Edge Cases

- The change touched nothing in the scope: refused (`pianoroll.undo_nothing_in_scope`), nothing changes.
- The scope names a track that no longer exists: refused (`pianoroll.undo_track_missing`).
- A locked track or note in the scope would change: refused (`pianoroll.note_locked` / `pianoroll.track_locked`).
- No earlier change exists for the scope in the history: refused (`pianoroll.undo_nothing_in_scope`).
- A song attached to a shared workspace keeps its own revision history; there the command is refused
  (`doc.ws.scoped_undo_unsupported`) and nothing changes.
- Notes moved out of or into the bar range by the change count when either their old or new start is in the range.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST undo one earlier change limited to a scope: one or more tracks, optionally a bar range.
- **FR-002**: Only notes in the scope that the change created, deleted or edited MUST return to their state before the
  change; every other note, track and song part MUST stay as it is now.
- **FR-003**: For a whole-track scope (no bar range), the track's settings (name, role, channel, program, volume, pan,
  mute, solo, lock) that the change altered MUST return too, unless they changed again later (conflict).
- **FR-004**: When a later change altered any note or setting the scoped undo would restore, the undo MUST be refused as
  a conflict listing the notes (track name, 1-based bar, pitch) and settings, with nothing changed.
- **FR-005**: When a restored note would overlap a later note of the same pitch on the same track, the undo MUST be
  refused as a conflict naming that note.
- **FR-006**: A successful scoped undo MUST be one new undo step (so it can itself be undone), labelled
  "Undo <change label> in <scope>".
- **FR-007**: The piano roll MUST offer the scoped undo from the keyboard (Ctrl+Alt+Z): for the bars spanned by the
  selected notes of the active track when some are selected, else for the whole active track, applied to the latest change that touched that
  scope; the result or the refusal is announced in the status text.
- **FR-008**: A note belongs to the bar range when its start before or after the change lies in it.

### Key Entities

- **Undo scope**: tracks (stable ids), optional bar range (1-based, inclusive).
- **Scoped undo result**: the new song, notes restored, notes removed, settings restored, label; or a conflict list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the acceptance test, 100% of later changes on other tracks survive a scoped undo.
- **SC-002**: Every overlapping later change produces a refusal; 0 notes are silently lost.
- **SC-003**: A track undo changes 0 notes or settings of other tracks.
- **SC-004**: One ordinary undo after a scoped undo restores the song byte-identically.

## Clarifications

### Session 2026-12-20

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Which change does the piano roll undo? → A: The latest change before the current point in the history that touched
  the scope. A scoped undo is itself such a change, so repeating the command puts the notes back (a toggle); older
  changes are reached with ordinary undo.
- Q: Where does the bar range come from in the roll? → A: From the bars spanned by the selected notes of the active
  track (1-based, inclusive); with no notes of it selected, the whole active track.
- Q: What happens on a conflict? → A: Refuse whole, list the conflicting notes; no partial undo.

## Assumptions

- The edit history keeps full song states per step (as today), so the before and after of a past step are available.
- Song parts other than notes and track settings (sections, chords, tempo) are out of scope for this id.
