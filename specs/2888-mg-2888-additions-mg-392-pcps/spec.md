# Feature Specification: A set range of bars keeps the chosen notes (MG-2888)

**Feature Branch**: `feat/mg-2888-range-keeps-selection`

**Created**: 2026-12-26

**Status**: Draft

**Input**: User description: "With a bar range set on the timeline, every edit, undo or redo selects all notes of the range in the piano roll"

## Background

All views of the studio show one song version, and each keeps what a person selected in it. One case breaks this. A person sets a range of bars on the timeline; that
selects the notes of these bars in the piano roll, as it should. Then the person clicks one note and edits it. The studio works the range out again for the changed song, and
the roll takes this for a new choice: all notes of the range are selected again.

Example: the Lead has 8 notes in bars 1 and 2. The person chooses bars 1 and 2, clicks note 3 and presses Up twice. Expected: note 3 is two semitones higher, the other
seven are as before. Today: the first Up moves note 3 and selects all 8; the second moves all 8, and Delete would remove all 8.

## Clarifications

### Session 2026-12-26 (autonomous defaults, recorded as reversible decisions)

- Q: When does a range select notes? → A: Only when a person chooses it (timeline bars, a section marker, a motif occurrence, a task's region). Working the same range out
  again selects nothing (FR-001, FR-002).
- Q: And choosing the range that is set already? → A: It selects its notes again, since the person asked for it (FR-003).
- Q: What if the range was chosen and no note clicked after it? → A: All its notes stay selected after an edit, an undo and a redo, as today (FR-004).
- Q: What is selected for the other views after bars were chosen? → A: The bars, over all their tracks, and no single notes (lead, ruling 406). The roll shows its own part of
  them as selected and does not hand it on; so the inspector shows the bars and the AI actions take the section (FR-007).
- Q: What about a change of branch? → A: The same rule: the notes that the person chose and that exist there stay selected (FR-005).
- Q: What does this id not cover? → A: That each view shows the new version, that a selection stays without a range, and that note, version and playback place survive a
  change of tab are built and tested already; see Assumptions.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The next key edits the note I chose (Priority: P1)

A person has a range of bars set and edits one note in it.

**Why this priority**: today the next key changes or deletes notes that the person did not choose.

**Independent Test**: the example of the background, by real clicks and keys.

**Acceptance Scenarios**:

1. **Given** bars 1 and 2 chosen and note 3 clicked, **When** the person presses Up twice, **Then** note 3 is two semitones higher, seven notes are unchanged and one note is
   selected.
2. **Given** that state, **When** the person undoes and redoes, **Then** each step changes note 3 only, and note 3 stays the one selected note.
3. **Given** bars 1 and 2 chosen, note 3 clicked and moved, **When** the person presses Delete, **Then** 7 notes are left; a second Delete removes nothing.

### User Story 2 - The whole range stays chosen when I chose it (Priority: P1)

A person moves all notes of a range.

**Why this priority**: the repair must not lose the selection that the range made.

**Independent Test**: choose the range, press Up twice.

**Acceptance Scenarios**:

1. **Given** bars 1 and 2 chosen and no note clicked after it, **When** the person presses Up twice, **Then** all 8 notes are two semitones higher and selected.
2. **Given** note 3 clicked, **When** the person chooses the same bars again, **Then** all 8 notes are selected.
3. **Given** note 3 clicked, **When** the person chooses bar 1 only, **Then** its 4 notes are selected.
4. **Given** a section over the Lead and the Bass, the Lead active in the roll, **When** the person clicks the section once or twice, **Then** the roll shows the 8 notes of the Lead as
   selected, the inspector shows "Bars 1-2", the AI actions offer the section, and Up in the roll moves the 8 notes of the Lead and none of the Bass.

### User Story 3 - Another branch (Priority: P2)

A person changes to another branch with a range set and one note chosen.

**Why this priority**: the change works the range out again too.

**Independent Test**: carry the selection to a changed song.

**Acceptance Scenarios**:

1. **Given** bars 1 and 2 chosen and note 3 clicked, **When** the song changes to another version with note 3, **Then** note 3 is the one selected note and the range is
   still set.

### Edge Cases

- An edit makes notes of the range longer, shorter or removes them: the range covers the song as it is now; the chosen notes that exist stay selected.
- The range does not exist in the changed song: it is dropped; a note clicked after it stays selected, notes that only the range selected do
  not. The same when the person removes the range with Escape.
- A new, opened or imported song: range and selection are dropped, as before.
- Another view reports a change that is not about notes, such as another selected track: the selected notes stay.

- The range covers two tracks and the person makes the other one active in the roll: no note is selected until the person chooses again.
- A second editor window with another active track: each roll selects its own track's part of the range.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An edit, an undo or a redo MUST NOT add a note to the selection of the piano roll because a range of bars is set.
- **FR-002**: Choosing a range of bars MUST select its notes that the roll can edit, by every way to choose one: timeline, section marker, motif occurrence, task region.
- **FR-003**: Choosing the range that is set already MUST do exactly the same as choosing it the first time.
- **FR-004**: The notes selected by a range MUST stay selected after an edit, an undo and a redo, until the person selects something else.
- **FR-005**: A change of branch MUST keep the chosen notes that exist there, also with a range set.
- **FR-006**: The range MUST still follow the changed song, and every view MUST show the same new version.
- **FR-007**: After a range was chosen, the shared selection MUST be the bars, without single notes: neither those selected before, nor the roll's part, nor notes of other
  tracks. The inspector MUST show the bars and the AI actions MUST offer the section. A note action in the roll MUST change only notes of the tracks that the roll edits.

### Key Entities

- **Range of bars**: bars and tracks chosen on the timeline, with the notes in them; belongs to the window, not to the song.
- **Selected notes**: the notes that the next key or command changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the example exactly 1 of 8 notes changes with each key, undo and redo, and exactly 1 note goes with Delete.
- **SC-002**: With the range chosen and no note clicked, 8 of 8 notes change with each key.
- **SC-003**: The results are the same whichever of the two views hears of a change first.
- **SC-004**: With the fault put back, the tests of stories 1 and 3 fail; with the roll handing on its notes, or a second choice handled differently, those of story 2 fail.

## Assumptions

- Already built and tested, and not built again here: each edit reaches all five views (test_shell_presentation); a selection stays after undo without a range
  (test_layered_roll_tools); the active track stays (test_active_track_kept_after_edit); song version, chosen note and playback place survive a change of tab (test_panels_tab).
- The finished features MG-419 and MG-435 are not opened again; their tests stay as they are.
