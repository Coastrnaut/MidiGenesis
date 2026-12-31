# Feature Specification: Timeline and inspector follow the active track after Alt+Up/Down

**Feature Branch**: `feat/mg-4479-4635-lock-ref-write-order`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "MG-4519. After Alt+Up or Alt+Down in the layered roll the inspector still works on the track the person left, so Set instrument, Rename and Lock change the wrong track. Only the roll's editor listens to the change of active track; the main window listens only to the single-track roll. A one-line connection would cut a Shift-selection in the timeline to one track. Source: research JPEND MMM.md, MG-4519."

**Correction 2026-12-28**: the key that adds a track to the selection in the timeline is Ctrl+click, before this feature and after it. The input
above and earlier versions of this spec named Shift+click. Program numbers here are counted from 0, as the inspector's box shows and stores them.

## Background

The layered roll moves to another track with Alt+Up or Alt+Down (pianoroll_raster.cpp:1075-1098 at 4fd72c77b9). Only the
roll's own editor hears it (pianoroll_edit.cpp:35). The timeline and the inspector read the shell's shared selection
(timeline_view.cpp:167, context_inspector.cpp:155-161), and nothing writes the new track there. The single-track roll has the
same gap: its change only moves the current row of the Tracks panel (mainwindow.cpp:690-692), and that panel tells the shell
about clicks and Enter, not about a row set by the program.

Worked example (research): tracks Lead (program 79), Bass (37), Drums. Lead is clicked in the Tracks panel: the roll, the
timeline and the inspector say Lead. Alt+Down in the roll: all three must say Bass, and Set instrument 33 gives Bass 33 with
Lead still 79. Today the roll edits Bass, the inspector still says Lead, and Set instrument 33 changes Lead (the inspector's
track buttons use the inspected track, context_inspector.cpp:254-260). Rename and Lock do the same. One Undo brings it back.

A naive build that makes every roll change select that one track breaks two things: Ctrl+click on Bass in the timeline
while Lead is selected selects {Lead, Bass}, then makes Bass the roll's track, and "select only Bass" cuts the selection
back to {Bass} (timeline_view.cpp:405-422, studio_shell.cpp:636-641, selection.cpp:26-34); and opening a song would select
its first track, where nothing is selected today (studio_shell.cpp:596-601).

## Clarifications

### Session 2026-12-25

- Q: When the roll moves to a track that is not selected while notes of the old track are selected, are those notes cleared by this change? → A: No. This change sets only the selected tracks and the active track; notes are kept or dropped only by the roll's own rule, as today.
- Q: What happens when a roll's active track becomes "none" (an empty song, or the active track removed)? → A: The shared selection is left as it is; only a move to a real track changes it.
- Q: When a click in the timeline changes the roll's track and the roll answers with its own change, can that answer change the selection again? → A: No. An answer naming the track that is already active and selected changes nothing (no new selection, no extra notice), so a selection of several tracks is kept.
- Q: Which key adds a track in the timeline? → A: Ctrl+click on its lane, as today; Ctrl+Up/Down does the same by keyboard. Shift+click selects that one track and extends the bar range. (2026-12-28)
- Q: From which number are programs counted? → A: From 0, as in the inspector's box (0 to 127) and in the song. (2026-12-28)
- Q: Must the timeline, Tracks panel and inspector agree as soon as the key press has been handled? → A: Yes, before the next event; the test reads all three right after the press is processed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The inspector and timeline follow the roll's track (Priority: P1)

A person moves to another track with Alt+Up or Alt+Down in the layered roll or in the single-track roll, then uses the
inspector's track fields. The timeline marks the new track, the Tracks panel's current row is the new track, and the
inspector's Set instrument, Rename and Lock act on the new track.

**Why this priority**: today these change the wrong track without a question.

**Independent Test**: through the real main window with both rolls; tracks Lead 79, Bass 37, Drums; Lead clicked in the
Tracks panel; Alt+Down in the roll; the inspector says Bass; Set instrument 33 gives Bass 33 and Lead stays 79.

**Acceptance Scenarios**:

1. **Given** Lead selected, **When** Alt+Down is pressed in the layered roll, **Then** the shared selection's active track is
   Bass, the timeline marks Bass, the Tracks panel's current row is Bass, and the inspector's Set instrument 33 gives Bass
   program 33 with Lead still 79. [planted: no connection from the layered roll]
2. **Given** Lead selected, **When** Alt+Down is pressed in the single-track roll, **Then** the same holds. [planted: no
   connection from the single-track roll]
3. **Given** the same start, **When** Rename or Lock is used in the inspector after Alt+Down, **Then** Bass is renamed or
   locked and Lead is unchanged.

---

### User Story 2 - A selection of several tracks is kept (Priority: P1)

A person has selected several tracks (Ctrl+click in the timeline) and the roll's track changes to one of them.

**Why this priority**: the naive fix cuts the person's selection.

**Independent Test**: Lead selected, Ctrl+click Bass in the timeline: Lead and Bass stay selected and Bass is active.

**Acceptance Scenarios**:

1. **Given** Lead selected, **When** the person Ctrl+clicks Bass in the timeline, **Then** Lead and Bass stay selected and
   Bass is the active track. [planted: the roll's change always selects one track]
2. **Given** Lead and Bass selected with Bass active, **When** Alt+Up makes Lead active, **Then** both stay selected and only
   the active one changes.
3. **Given** Lead and Bass selected, **When** Alt+Down from Bass makes Drums active, **Then** Drums becomes the only selected
   track.

---

### User Story 3 - The other ways of changing the roll's track (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a song, **When** Alt+Left, Alt+Right or opening a finding changes the roll's track, **Then** the same rule as
   US1 and US2 applies.
2. **Given** no track selected, **When** a song is opened, **Then** no track is selected that is not selected today.
3. **Given** a second editor window, **When** Alt+Up/Down is pressed there, **Then** only that window's track changes; the
   shared selection, the main timeline and the inspector stay as they were.
4. **Given** a song with the changes it has, **When** the roll's track is changed in any of the ways above, **Then** no undo step and no new
   version are made.

### Edge Cases

- The bar range of the selection is not changed.
- A roll moving to no track (an empty song, the active track removed) leaves the shared selection as it is.
- A roll's answer that names the track already active and selected changes nothing, so the timeline's selection of several tracks is kept.
- Shift+click on a lane selects that one track and extends the bar range, as today; this feature doesn't change it.
- Selected notes follow the roll's own rule (`LayeredRollWidget::setEditScope`, src/gui/pianoroll_raster.cpp; MG-4127 FR-004): when the
  tracks that the roll edits change, notes on tracks it no longer edits are dropped and the roll announces what is left. While one track
  is edited (focus mode) those are the notes of the track that was left; while several are edited, notes on them stay. While notes stay selected the inspector's table shows the notes, and its track
  fields belong to the active track.
- A locked track can become active; the inspector then shows it as locked and its fields refuse edits as today.
- The other ways in which a roll's track changes keep their own rule, as today; contracts/follow-roll-track.md point 3 lists them all.
- Commands that read the single-track roll's track (Record arm, Regenerate selection and others) are MG-4986's.
- MG-4489 changes the same place in studio_shell.cpp and is built first; MG-4489's test stays green with this change taken out.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After Alt+Up or Alt+Down in the layered roll or the single-track roll of the main window, the shared
  selection's active track MUST be the roll's active track.
- **FR-002**: The timeline MUST mark that track, the Tracks panel's current row MUST be it, and the inspector's track fields
  and buttons (Set instrument, Rename, Lock) MUST act on it.
- **FR-003**: If the new active track is among several selected tracks, all MUST stay selected and only the active one
  changes; otherwise it MUST become the only selected track. Ctrl+click on a second lane in the timeline MUST still select two tracks.
- **FR-004**: The selection's bar range MUST NOT change; selected notes are kept or dropped only by the roll's own rule (named in the edge cases). A
  roll moving to no track MUST leave the shared selection as it is.
- **FR-005**: Alt+Left, Alt+Right and opening a finding MUST follow FR-001..FR-004.
- **FR-006**: Opening a song MUST NOT select a track that is not selected today.
- **FR-007**: Alt+Up/Down in a second editor window MUST change only that window's track.
- **FR-008**: None of these changes MUST add an undo step or a version.
- **FR-009**: The test MUST run through the real main window with both rolls, and each planted fault (no connection from
  the layered roll; none from the single-track roll; always one track selected) MUST turn it red with its own failure and
  green again after revert.

### Key Entities

- **Shared selection**: the selected tracks, their active track, the bar range and the selected notes, read by the
  timeline and the inspector.
- **Roll's active track**: the track a roll edits; set by Alt+Up/Down and the other moves of FR-005.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After each tested move (Alt+Up, Alt+Down in both rolls), Set instrument, Rename and Lock change the new active
  track in 100% of cases and leave the old one unchanged.
- **SC-002**: A selection of two tracks stays two tracks after the roll's track changes to one of them, in 100% of cases.
- **SC-003**: Opening a song selects the same tracks as before this feature.
- **SC-004**: The three planted faults are red with their own failure and green after revert.

## Assumptions

- No new text is shown; the inspector's existing labels name the track.
- The second editor window keeps its own active track (aux_window.cpp:50-54); syncing it is out of scope.
