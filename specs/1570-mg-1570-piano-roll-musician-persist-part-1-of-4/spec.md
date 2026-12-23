# Feature Specification: MG-1570 Copies keep their timing, duplicates undo at once, the roll folds to the scale

**Feature Branch**: `spec/mg-1570-copy-fold` (spec ahead, from 5a4c65af3e)
**Created**: 2026-12-23
**Status**: Draft (spec ahead; not built)
**Input**: Ledger MG-1570 ("piano roll, musician: persist (part 1 of 4)"). AC-1 is merged into MG-1569 (backlog.cap_0200.ac03_listening_note_links) and is not repeated here. AC-2: copying an off-grid phrase keeps each note's exact tick offset, also across meter changes (backlog.cap_0201.ac02_copy_keeps_exact_ticks). AC-3 (with AC-4 and AC-5): Ctrl-drag or the duplicate command copies a phrase once or several times into the following bars, leaves the originals, and one undo removes all copies (backlog.cap_0201.ac03_duplicate_phrase_one_undo). AC-6 (with AC-7): folding the roll to the scale hides rows outside the scale unless a note uses them, scale snap moves drawn notes to scale pitches, and turning fold off restores all 128 rows (backlog.cap_0201.ac06_scale_fold_rows).

## What is there at 5a4c65af3e (refute first)

- Copy, paste and duplicate exist (MG-422): a copy keeps every note's tick offset from the phrase's first note and the phrase's offset within its bar, and a paste or Ctrl+D is one edit and one undo. So AC-2 looks met in the code today, but no test with an off-grid phrase across a meter change proves it; the ledger test is not registered.
- Duplicate places one copy directly after the phrase. There is no way to make several copies at once, so several copies need several undos.
- Ctrl on a press toggles a note's selection (MG-419); a Ctrl-drag moves the notes like a plain drag. There is no copy by dragging.
- The roll can show chosen rows only (MG-1503, used for the folded drum view), and scale guides mark the key's rows (MG-425). Nothing folds the roll to the scale, and drawing does not snap to scale pitches (the theory library has a scale snap that the roll does not use).

## Clarifications

### Session 2026-12-23

- Q: How does Ctrl-drag tell a copy from a Ctrl-click? → A: (our reading) A Ctrl press on a selected note that moves past the drag threshold copies the selection to where it is dropped; a Ctrl press and release without movement still toggles the selection as today. The drop follows the same grid snapping as a move; the notes' relative ticks stay exact.
- Q: What is "several times"? → A: (our reading) "Duplicate several times..." in the note menu asks for a count from 2 to 64 and places that many copies back to back after the phrase, as one edit. Ctrl+D stays one copy.
- Q: Which rows does the scale fold show when the key changes during the song? → A: (our reading) The rows of every key's scale in the song, plus every pitch that holds a note in a visible track (borrowed notes stay visible), highest first. Fold off shows all 128 rows.
- Q: Do scale fold and scale snap change the song or only the view? → A: Only the view and the drawing tool: they are kept with the roll's other view settings, the way the drum fold is, and never change a stored note.
- Q: Where does a Ctrl-drag copy go in pitch and track? → A: Like a move: the copy shifts by the drag's time and pitch offset in the same tracks; with scale snap on, the copied pitches snap as moved notes do.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Copies keep my timing (Priority: P1)

**Why this priority**: an off-grid phrase that moves when copied changes the music.

**Independent Test**: backlog.cap_0201.ac02_copy_keeps_exact_ticks.

**Acceptance Scenarios**:

1. **Given** a phrase with notes 7, 13 and 29 ticks off the grid in a 4/4 bar, **When** it is copied and pasted into a 7/8 bar, **Then** every copied note keeps its tick offset from the phrase's first note and the phrase's offset in the bar.
2. **Given** the same phrase, **When** it is Ctrl-dragged or duplicated across the meter change, **Then** the same offsets hold.
3. **Plant**: a paste that snaps each note to the grid fails scenario 1.

### User Story 2 - Duplicates go after the phrase and undo at once (Priority: P1)

**Independent Test**: backlog.cap_0201.ac03_duplicate_phrase_one_undo.

**Acceptance Scenarios**:

1. **Given** a two-bar phrase in bars 3-4, **When** the person duplicates it 3 times, **Then** copies start at bars 5, 7 and 9 (each at the phrase's offset in its bar), the originals are unchanged, and one undo removes all three copies.
2. **Given** the phrase is selected, **When** the person Ctrl-drags it two bars later, **Then** a copy is there, the originals have not moved, and one undo removes the copy.
3. **Given** a Ctrl click on a note without moving, **Then** its selection toggles as today and nothing is copied.
4. **Plant**: originals moved, or copies placed as separate edits, fails scenarios 1-2.

### User Story 3 - Fold the roll to the scale (Priority: P2)

**Independent Test**: backlog.cap_0201.ac06_scale_fold_rows.

**Acceptance Scenarios**:

1. **Given** a song in C major with one F#, **When** the person turns on scale fold, **Then** the roll shows the C major rows of all octaves plus the F# row, and no other.
2. **Given** scale fold and scale snap are on, **When** the person draws a note on a row between two scale pitches (possible only on a borrowed row), **Then** the note lands on the nearest scale pitch below or above, as the scale snap of the theory library chooses.
3. **When** fold is turned off, **Then** all 128 rows are shown.
4. **Plant**: a fold that hides the F# row, or an off that leaves fewer than 128 rows, fails scenarios 1 and 3.

### Edge Cases

- A copy that would start past the end of the song's time range is refused as a paste is today, and nothing changes.
- A copy into locked notes or a locked track is refused as a paste is today.
- A song with no key: scale fold is not offered and says why ("The song has no key").
- A count outside 2-64 is refused before anything is made.
- Fold and the drum fold: on a drum track in drum view, the drum fold applies and the scale fold does not.

## Requirements *(mandatory)*

- **FR-001**: Copy, paste, duplicate and Ctrl-drag keep each note's exact tick offset from the phrase's first note and the phrase's offset in its bar, across meter changes.
- **FR-002**: "Duplicate several times..." makes 2-64 copies back to back after the phrase as one edit; Ctrl+D makes one.
- **FR-003**: A Ctrl-drag of selected notes past the drag threshold copies them to the drop place as one edit and leaves the originals; a Ctrl click without movement toggles selection.
- **FR-004**: Scale fold shows the rows of every key's scale in the song plus every pitch with a note in a visible track; off shows all 128.
- **FR-005**: With scale snap on, a drawn or moved note's pitch goes to the nearest scale pitch of the key at its bar.
- **FR-006**: Scale fold and scale snap are view settings; turning them on or off changes no stored note.

## Success Criteria *(mandatory)*

- **SC-001**: The three ledger tests pass and each plant fails its test.
- **SC-002**: The MG-422 copy and paste tests, the MG-1503 drum-fold tests and the MG-419 selection tests stay unchanged.

## Assumptions

- AC-1, AC-4, AC-5 and AC-7 are merged into other acceptance criteria by the ledger and add nothing here.
- "Following bars" means directly after the phrase's last bar.
- Behaviour change of MG-419: a Ctrl press on a note that is already selected toggles it on release (when it did not move), not on the press; a Ctrl press on an unselected note still toggles at once.
- The size of this work (about 5 h) suggests a split: A = US1 + US2, B = US3.
