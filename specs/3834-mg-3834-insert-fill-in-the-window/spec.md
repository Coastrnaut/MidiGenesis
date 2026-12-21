# Feature Specification: Insert a drum fill before the selected section from the studio window

**Feature Branch**: `feat/g-pianoroll-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: ledger MG-3834 (a finding of MG-1492, lead decision 322). AC-1: with a section selected, the musician can
insert a drum fill before it: the fill is shown as a preview first, Keep stores one revision, Discard leaves the song
unchanged, and Undo restores the exact revision. Test `gui.insert_fill_preview_keep_undo` [fail: planted: the fill is
written before Keep].

## Background

MG-1492 gave the AI route a drum fill in the last bar before a section (`rhythm.apply` with `fill_before`), and MG-3758
gave the command line `mgl fill`. A person at the studio window can only regenerate a whole selected range with the
track's own engine, so there is no way to ask for a fill at a section boundary.

## Clarifications

### Session 2026-12-21 (autonomous defaults, recorded as reversible lead decisions)

- Q: Where does the control live? → A: in the section inspector (the place that already previews a section change before
  it is kept), so "the selected section" is the inspector's section; the timeline selects it there.
- Q: Does Keep replace or add to the bar? → A: it replaces the part's unlocked notes that start in the bar, as
  regenerating that bar does; locked notes stay.
- Q: Which part is preselected with several drum parts? → A: the first unlocked drum part in song order, or the first
  drum part when all are locked.
- Q: What does the fill do to a section edit or shorten preview that is shown in the same inspector? → A: only one
  preview exists at a time; making one drops the others.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear about a fill before it is in the song (Priority: P1)

A musician selects the chorus and asks for a drum fill before it. The studio works the fill out for the one bar before
the chorus and shows it: which bar, which drum part, how many notes come and go, and the changed notes drawn over the
piano roll. The song is still exactly as it was. The musician then keeps the fill or discards it.

**Why this priority**: it is the acceptance itself; a fill that lands in the song before the person agreed is the
planted failure.

**Independent Test**: open a song with a verse, a chorus and a drum part, select the chorus, preview, and compare the
stored song before and after the preview; then keep, undo, preview again and discard.

**Acceptance Scenarios**:

1. **Given** a song whose chorus has at least one bar before it, **When** the musician selects the chorus and previews
   the fill, **Then** the preview names the bar and the drum part and counts the notes added and removed, the piano roll
   shows the changes as a preview, and the song and its undo history are unchanged.
2. **Given** that preview, **When** the musician chooses Keep, **Then** the song equals the preview, exactly one undo
   step (in a song workspace: exactly one stored version) is added, and only notes of the drum part that start in the
   fill bar differ.
3. **Given** the kept fill, **When** the musician chooses Undo, **Then** the song is exactly the song from before the
   fill.
4. **Given** a preview, **When** the musician chooses Discard, **Then** the song, its undo history and its stored
   versions are unchanged and the piano roll shows no preview.
5. **Given** a song with several drum parts or a fill the musician does not like, **When** they choose another part or
   another variation, **Then** the shown preview is dropped and a new preview can be made.

### User Story 2 - A fill that cannot be made says why (Priority: P2)

**Why this priority**: a silent button is not usable.

**Independent Test**: ask for the fill in each refusing song and read the message; the song is unchanged.

**Acceptance Scenarios**:

1. **Given** the first section is selected, **When** the musician previews, **Then** the studio says there is no bar
   before it and offers nothing to keep.
2. **Given** a song without a drum part, **When** the section inspector is open, **Then** the fill cannot be previewed
   and the reason is shown.
3. **Given** a locked drum part, or a fill bar that lies in a locked section or locked region, **When** the musician
   previews, **Then** the studio refuses, names what is locked, and changes nothing.
4. **Given** a preview, **When** the song changes in any other way, **Then** the preview is dropped, Keep is not
   available and the musician is told to preview again.

### User Story 3 - The section picked on the timeline is the one the fill goes before (Priority: P2)

**Why this priority**: "the selected section" is the one the musician clicked, not a second list they must set by hand.

**Independent Test**: activate a section marker on the arrangement timeline and read the section inspector.

**Acceptance Scenarios**:

1. **Given** the studio window, **When** the musician activates a section on the arrangement timeline by mouse or
   keyboard, **Then** the section inspector's section is that section.

### Edge Cases

- A single locked note in the fill bar is kept as it is; the fill is written around it and the preview says how many
  notes of the bar were kept because they are locked.
- A lock covers only a part of the fill bar: refused like a lock over the whole bar, because a fill with a hole is not the
  fill that was asked for.
- A drum note that starts before the fill bar and sounds into it is kept unchanged.
- The engine writes the same notes the bar already has: refused, there is nothing to keep.
- The musician moves to another section while a preview is shown: the preview is dropped.
- A section edit preview or a shorten preview is shown: making a fill preview replaces it, and the other way round.
- A song without sections: the fill controls are off, as the other section controls are.
- A song workspace that was opened read-only, or a failed save: Keep reports the reason and the song stays as it was.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The section inspector MUST offer a drum fill before its selected section: a choice of drum part, a
  variation number (1 to 9999, 1 at first), and the commands Preview fill, Keep fill and Discard fill.
- **FR-002**: The fill MUST occupy exactly the one bar before the section, and MUST be written by the existing drum fill
  engine (`tr_drum_fill`) with the variation number as its seed; the same song, section, part and number give the same
  fill.
- **FR-003**: Preview MUST NOT change the song, its undo history, its stored versions or its unsaved state.
- **FR-004**: The preview MUST state the bar (counted from 1), the section, the drum part and the numbers of notes
  added, removed and kept because of a note lock, and the piano roll MUST show the same changes as a read-only preview
  while it shows the same song.
- **FR-005**: Keep MUST be available only while a current preview exists, MUST apply exactly the previewed song as one
  undo step (one stored version in a song workspace), and MUST be refused when the song changed since the preview.
- **FR-006**: Only the drum part's notes that start in the fill bar and are not locked may differ after Keep; every
  other note, part, section, chord, tempo, metre and the part's recorded engine name stay the same. The record of which
  engine wrote which bars may gain the fill bar.
- **FR-007**: Undo after Keep MUST give back exactly the song from before the fill.
- **FR-008**: Discard MUST drop the preview and its piano roll drawing and change nothing else.
- **FR-009**: The preview MUST be dropped when the section, the part or the variation changes, or when the song changes.
- **FR-010**: Refusals MUST carry a code and a plain sentence: no bar before the section (`fill.no_bar_before`), unknown
  section (`fill.section`), no drum part (`fill.no_drum_part`), not a drum part (`fill.not_drums`), locked material
  (`regen.locked`), nothing new (`fill.unchanged`).
- **FR-011**: Activating a section on the arrangement timeline MUST select it in the section inspector.
- **FR-012**: Every new control MUST be reachable by Tab, have an accessible name and work with the keyboard alone.
- **FR-013**: The feature MUST work offline, send nothing and add no generator.

### Key Entities

- **Fill request**: section, drum part, variation number.
- **Fill preview**: the request, the song it was made for, the resulting song, the bar and the note counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a preview, 100% of the song (byte comparison of the saved form) and the number of undo steps are
  unchanged; after Keep the number of undo steps is exactly one more; after Undo the saved form equals the original.
- **SC-002**: In a song workspace, preview and Discard store no version and Keep stores exactly one.
- **SC-003**: Every refusal of FR-010 leaves the song byte-identical and offers nothing to keep.
- **SC-004**: The whole path (preview, keep) can be done with the keyboard alone and no new control lacks an accessible
  name.
- **SC-005**: The test fails when the fill is planted to be written at preview time.

## Assumptions

- The notes come from the same engine as MG-1492 but through the studio's own scoped regeneration, because the studio's
  song need not have an MGL plan; the notes for a given number therefore need not equal those of the MCP tool.
- "Drum part" means a track with the drums or percussion role.
- One bar only; longer fills stay with `mgl fill --bars`. Playing the preview is out of scope.
- In a song workspace the kept fill is a note edit, so an attached plan follows the existing rule for note edits.
