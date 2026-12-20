# Feature Specification: Piano roll paste modes (merge, replace, insert)

**Feature Branch**: `feat/g-pianoroll-2`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-3777 (split by the lead from MG-1565 AC-3/AC-4 under cycle-time rule 7; CAP-0198; actor musician; artifact
piano roll). AC-3: Paste offers merge, replace and insert; replace leaves only the pasted notes in the span, insert
shifts later notes, merge keeps both, and one undo restores the span. Test `backlog.cap_0198.ac03_paste_modes_and_undo`
(fail: Replace keeps old notes in the span, or undo needs several steps).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose how a paste lands (Priority: P1)

A musician copied two bars of a part and wants to put them somewhere else. Sometimes the new notes should sit on top of
what is there (merge), sometimes they should take the place of what is there (replace), and sometimes the music after
the paste point should make room for them (insert). The musician chooses the paste mode, pastes, and listens. If it is
wrong, one undo puts the passage back exactly as it was.

**Why this priority**: without replace and insert, the musician must delete or move notes by hand before every paste.

**Independent Test**: copy one bar, paste it at bar 3 in each mode on a planted song, compare the notes of the target
track with the expected result, and undo once.

**Acceptance Scenarios**:

1. **Given** a copied one-bar phrase and a target bar with notes, **When** it is pasted in merge mode, **Then** the
   old notes and the pasted notes are both there.
2. **Given** the same, **When** it is pasted in replace mode, **Then** the only notes starting in the pasted span's
   bars of the target tracks are the pasted notes.
3. **Given** the same, **When** it is pasted in insert mode, **Then** every note of the target tracks that started at
   or after the paste bar starts later by the span's length, and the pasted notes fill the opened bars.
4. **Given** any of the three pastes, **When** the musician undoes once, **Then** the song is exactly as before the
   paste (byte-identical), and redo once brings the paste back.
5. **Given** the roll, **When** the musician cycles the paste mode, **Then** the status and accessible text name the
   mode ("Paste mode: replace") and the next paste uses it.

### Edge Cases

- A locked note (or locked track) in the replace span or among the notes insert would move: the whole paste is refused
  (`pianoroll.note_locked` / `pianoroll.track_locked`), nothing changes.
- A note that starts before the span and sounds into it: replace keeps it (notes belong to the bar they start in);
  insert keeps it where it is (it started before the paste bar).
- Replace on an empty span, or insert with nothing after the paste bar: the paste is the same as a merge paste, still
  one undo step.
- Insert that would push a note past the end of the song range: refused (`pianoroll.edit_out_of_range`), nothing
  changes.
- Tracks that receive no pasted notes are never touched, in any mode.
- Controller events, chords and section markers are not moved by insert (notes only); the status says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Paste MUST offer three modes: merge (default, today's behaviour), replace and insert.
- **FR-002**: The pasted span MUST be the bars from the paste bar for as many bars as the clipboard covers (its first
  to last bar), in the target tracks that receive pasted notes.
- **FR-003**: Replace MUST remove every note of the target tracks that starts inside the span, then add the pasted
  notes.
- **FR-004**: Insert MUST move every note of the target tracks that starts at or after the span's first tick later by
  the span's length in ticks, then add the pasted notes in the opened span.
- **FR-005**: Merge MUST add the pasted notes and change nothing else.
- **FR-006**: Each paste, in every mode, MUST be one change: one undo restores the song exactly, one redo repeats it.
- **FR-007**: A paste MUST be refused as a whole, with nothing changed, when it would remove or move a locked note or
  touch a locked track, or move a note past the end of the song range; the refusal names the first such note.
- **FR-008**: The roll MUST let the musician choose the mode (Ctrl+Alt+V cycles merge, replace, insert) and MUST show
  the current mode in its status and accessible description ("paste same tracks, replace"); Ctrl+V and Ctrl+Shift+V
  paste in the current mode. Ctrl+Alt+V is not used by any other roll shortcut.
- **FR-010**: After a paste in any mode the pasted notes MUST be the selection and the next keyboard paste bar MUST be
  the bar after the pasted span.
- **FR-011**: The paste mode MUST start as merge and MUST return to merge when another song is opened; it is never
  saved in the song.
- **FR-009**: The undo label MUST name the mode: "Paste (replace) N notes in K tracks, R removed", "Paste (insert) N notes in K
  tracks, M moved later"; a merge paste keeps today's label ("Create N notes in K tracks").

### Key Entities

- **Paste mode**: merge, replace or insert.
- **Pasted span**: target tracks plus the half-open tick range [start of the paste bar, start of the bar after the
  last pasted bar).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the acceptance test, after a replace paste 0 old notes start inside the span of the target track.
- **SC-002**: After an insert paste, every later note of the target track is shifted by exactly the span length, and
  the count of notes grows by exactly the pasted count.
- **SC-003**: After a merge paste, the note count grows by exactly the pasted count and every old note is unchanged.
- **SC-004**: For each of the 3 modes, exactly 1 undo restores the song byte-identically.

## Clarifications

### Session 2026-12-20

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Which notes are "in the span" for replace? → A: Notes whose start lies in the span (ownership by onset, as for
  section editing); notes that started earlier and ring into it are kept.
- Q: How is the mode chosen? → A: A roll setting (view state, never saved in the song), merge by default, cycled with
  Ctrl+Alt+V; it stays until changed or the song changes.
- Q: Does insert move other tracks or the song's tempo, meter and sections? → A: No: only notes of the tracks that
  receive pasted notes move (the musician pastes per part); the status says "Only the pasted tracks moved".
- Q: What is selected after a paste, and where does the next keyboard paste go? → A: As today in every mode: the pasted
  notes become the selection and the next keyboard paste goes to the bar after the pasted span.

## Assumptions

- The MG-422 clipboard, mapping and refusal rules are reused unchanged; merge equals today's paste.
- Bars after the paste bar have the meter of the paste bar for the span length (the span's tick length is measured from
  the song's bar positions).
- Dependency: MG-1565 is the parent id (listed as predecessor by the split); nothing in it blocks this work.
