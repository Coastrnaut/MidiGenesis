# Feature Specification: MG-422 Copy paste duplicate

**Feature Branch**: `worktree-agent-af14609098ad1970f` (spec directory `422-mg-422-copy-paste-duplicate`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-422 Copy paste duplicate: Copy selected note groups across bars/tracks with explicit mapping. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Preserve relative timing, generate unique IDs, undo exact. Preserve existing functionality and approved Round 3 decisions."

**Context**: The layered roll (MG-413..MG-421) can select, draw, move and resize notes. Musicians also need to repeat
material: copy a group of notes (possibly from several tracks) and place it in another bar, into the same tracks or
into a chosen track, or duplicate it right after itself. Every placement must keep the group's internal rhythm and
pitches, give the new notes their own identities and be undoable in one step.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Which edit carries a paste through the single edit path? → A: The existing "create" edit (MG-420) with one new-note entry per pasted note, extended so each entry also carries the note's articulation; validation (scope token, target tracks exist, in scope, unlocked, ranges) and ID allocation at apply are unchanged, so a paste is one undo step and one workspace version.
- Q: Where does Ctrl+V paste? → A: At the bar under the pointer when the pointer is over the roll; otherwise at the bar after the previous paste, or after the copied group's last bar for the first paste after a copy. An API takes an explicit bar for other callers.
- Q: How do the new notes become the selection when IDs are assigned at apply? → A: After a successful submit the roll selects the notes whose IDs were not in the song before the paste and that lie in the mapped target tracks.
- Q: How is "preserve relative timing, unique IDs, undo exact" demonstrated? → A: A Qt-free randomized driver (>= 2,000 operations over random groups, bars, variable meters and mappings) applies the paste edit to a song copy through the core undo history and checks pairwise start differences and attributes, ID novelty and distinctness, and byte-identical undo; a widget test drives Ctrl+C/Ctrl+V/Ctrl+Shift+V/Ctrl+D through the document.
- Q: Is the clipboard persisted or shared? → A: No: it is an in-memory snapshot owned by the roll, replaced by the next copy, never written to disk or the system clipboard.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Duplicate a phrase (Priority: P1)

The musician selects a group of notes and presses the duplicate command. A copy appears starting in the bar right after
the group's last bar, at the same position within the bar, in the same tracks, with identical relative timing,
pitches, lengths, velocities and articulations. The copies become the selection so that repeating the command keeps
extending the phrase. One undo removes exactly the copies.

**Why this priority**: The most frequent repetition workflow; directly proves relative timing, new IDs and exact undo.

**Independent Test**: Duplicating a random group yields notes whose pairwise start differences equal the originals',
whose IDs are all new and distinct, and whose undo restores the song byte-identically.

**Acceptance Scenarios**:

1. **Given** notes at ticks 480 and 720 in bar 1 (4/4, 480 per beat), **When** duplicated, **Then** copies start at 2400 and 2640 (bar 2, same offsets).
2. **Given** a group spanning bars 1-2, **When** duplicated, **Then** the copy starts in bar 3.
3. **Given** a 3/4 bar after a 4/4 bar, **When** a group in the 4/4 bar is duplicated, **Then** the copy keeps its offset from the start of the 3/4 bar and its internal spacing in ticks.

---

### User Story 2 - Copy and paste into another bar (Priority: P1)

The musician copies the selection, then pastes it at a chosen bar: the bar under the pointer, or (from the keyboard)
the bar after the last paste or copy. The group keeps its offset within the bar and its relative timing.

**Why this priority**: "Across bars" in the scope.

**Independent Test**: Pasting at any bar index places the group at bar start + original in-bar offset with identical
relative timing, for random groups and variable meters.

---

### User Story 3 - Explicit track mapping (Priority: P1)

Pasting uses an explicit track mapping that the musician can see and choose: "same tracks" (each note to the track it
came from), "into the active track" (all notes to one track), or a per-track mapping. If a note's target track cannot
receive notes (not in the edit scope, locked, hidden, missing), the paste is refused naming the track; nothing is
added. Notes are never silently moved to another track.

**Why this priority**: "Across tracks with explicit mapping" in the scope; lock safety.

**Independent Test**: For random mappings, every pasted note lands in exactly the track the mapping names; unmapped or
unavailable targets refuse the whole paste with no change.

---

### User Story 4 - Keyboard and status (Priority: P2)

Ctrl+C copies, Ctrl+V pastes (same tracks), Ctrl+Shift+V pastes into the active track, Ctrl+D duplicates. The status
line and accessible description say what was copied ("Copied 5 notes from 2 tracks") and the current mapping.

**Why this priority**: Keyboard equivalence and visible state.

### Edge Cases

- Empty selection: copy refused ("Nothing is selected"); empty clipboard: paste refused.
- Paste or duplicate beyond the end of the tick domain: refused, nothing added.
- A source track deleted after copying: "same tracks" refuses naming it; "into the active track" still works.
- Copy then edit the source notes: the clipboard keeps the copied values (a snapshot).
- Multi-track edit mode: a paste into several tracks needs the existing multi-track confirmation (MG-414).
- Pasting over existing notes: allowed (overlaps are permitted in the song), as with drawing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Copy MUST store a snapshot of the selected notes (source track, start offset from the group's earliest start, pitch, length, velocity, articulation) plus the group's in-bar offset and bar span; copying never changes the song.
- **FR-002**: Paste at bar B MUST place each note at barStart(B) + group in-bar offset + its offset, keeping every pairwise start difference, pitch, length, velocity and articulation.
- **FR-003**: Duplicate MUST paste the selection at the bar after the group's last bar (the bar containing its latest note end minus one tick) into the same tracks.
- **FR-004**: Every paste/duplicate MUST be exactly one edit through the edit path (one undo step; one workspace version in workspace mode) whose application gives each new note a new stable ID unique in the song.
- **FR-005**: The track mapping MUST be explicit: same tracks (default), active track, or a per-track map; a source track without a usable target MUST refuse the whole paste naming the track.
- **FR-006**: Target tracks MUST be in the edit scope and unlocked at apply time (refused otherwise, no change).
- **FR-007**: After a successful paste or duplicate the new notes MUST become the selection.
- **FR-008**: Ctrl+C, Ctrl+V, Ctrl+Shift+V and Ctrl+D MUST be available; the status and accessible text MUST describe the clipboard and the mapping.

### Non-functional Requirements

- **NFR-001**: Clipboard, placement and mapping logic MUST be Qt-free core logic; the clipboard is in-memory view state.
- **NFR-002**: No network, no system clipboard, no new persistence.
- **NFR-003**: Existing selection, move, resize, draw and keyboard behaviour MUST be unchanged.

### Non-goals

- System clipboard exchange, pasting controllers/expression data, paste-replace (clearing the target range), pasting into drum maps by name, cross-song paste.

### Error states

- pianoroll.empty_selection (copy/duplicate), pianoroll.clipboard_empty, pianoroll.paste_unmapped_track, pianoroll.paste_out_of_range; at apply: pianoroll.out_of_scope, pianoroll.track_locked, pianoroll.track_missing, pianoroll.scope_changed.

### Data ownership

- Pasted notes belong to the song and are written only through the edit sink; the clipboard and the mapping are transient view state of the roll and are never persisted. Pastes and duplicates happen only on the musician's command; nothing is copied or pasted automatically.

### Key Entities

- **Note clipboard**: copied notes (source track, offset, pitch, length, velocity, articulation), in-bar offset, bar span, source tracks.
- **Track mapping**: mode (same tracks, active track, explicit) and the source-to-target pairs.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Over at least 2,000 random paste/duplicate operations (random groups, bars, meters and mappings), 100% keep every pairwise start difference and note attribute.
- **SC-002**: 100% of pasted notes have IDs not present in the song before the paste, all distinct.
- **SC-003**: 100% of undos restore the song byte-identically.
- **SC-004**: 0 notes are ever added to a track the mapping does not name or to a locked/out-of-scope track.

## Assumptions

- Conventions per sources in range S610..S619 (two for this feature).
- "Bar" positions come from the song's time map (variable meters); in-bar offsets are kept in ticks.
