# Feature Specification: A contextual action works on the bars that the window shows as selected

**Feature Branch**: `feat/mg-4079-action-targets-shown-range`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4079 (ledger): "After a click on a note in bar 20 and a selection of bars 4-6 in the timeline the action targets bar 20, so a paid request goes out for the wrong
bars; only the preview names them." The lead, 2026-12-25: "What the preview names is what is sent." A reader's findings on an earlier draft are taken in.

## The fault

Read in the code, not reproduced.

- A note in bar 20 is clicked, then bars 4-6 are selected in the timeline. The piano roll shows the notes of bars 4-6 as selected, but the window still holds the old note. **AI
  Regenerate** (Ctrl+Alt+G) takes notes before bars, so it works on bar 20. With a model connected the paid request is for bar 20.
- After each change of the song the timeline sets its range again. The roll takes that for a new choice and shows other notes as selected than the person clicked.
- A range works on the selected lanes, not on the range's own tracks. A click on a section covers all tracks; with the Bass lane selected before, the action works on Bass only.
- "The selection was widened to whole bars" is said for every target, also for a whole track, where nothing was widened.
- The inspector shows the old note as the main thing and the bars as a side line.
- When the chosen notes or bars are locked, the toolbar goes on to the next target, up to the whole track.

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is the builder's careful default, not an answer of the owner. Each can be reversed.

- Q: Which click counts when the person drags a note of the selected bars to another place? → A: The bars stay newest; only a click without a drag, or a new choice, makes the notes
  newest. Moving a note is an edit, not a choice.
- Q: The person clicks one of several notes that are shown as selected. What is the target? → A: All the notes shown as selected, because the roll keeps them selected.
- Q: Does the roll show the old notes again when another lane is chosen while bars are newest? → A: No. What the roll shows stays; only notes that can't be edited any more are dropped.
- Q: The newest part is locked and an older part isn't. Which one does the toolbar take? → A: Neither. It stops and names the lock, because the older part is not what the person
  chose last. From the menu the person can still choose each other target.
- Q: Which bars decide whether a track "has a note starting in it" for a range that starts inside a bar? → A: The whole bars that the action works on.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The action works on what I selected last (Priority: P1)

A person clicks a note, later selects other bars and starts an AI action. It works on the bars.

**Why this priority**: today the paid request goes out for the wrong bars.

**Independent Test**: note in bar 20, bars 4-6 in the timeline, Ctrl+Alt+G with a stand-in model: preview and request name bars 4-6.

**Acceptance Scenarios**:

1. **Given** a clicked note in bar 20 and then bars 4-6 selected in the timeline, **When** the person starts AI Regenerate from the toolbar and creates, **Then** the preview, the
   request that is sent, the inspector and the timeline name bars 4-6, and exactly 1 request goes out.
2. **Given** bars 4-6 selected and then a note in bar 20 clicked, **When** the action starts, **Then** it works on that note, the inspector shows the note, and the timeline says
   that its bars are not in use.
3. **Given** bars 4-6, then a note, then bars 4-6 selected again, **Then** the bars are the target. The same holds for a second click on the same note.
4. **Given** bars 4-6 selected and then a note clicked and made louder, **Then** the note stays the target and the roll still shows only that note as selected.
5. **Given** the action's window is open for bars 4-6, **When** the person selects something else and then presses Create, **Then** the request is for bars 4-6, as the window says.

### User Story 2 - A range brings its own tracks (Priority: P1)

**Why this priority**: the wrong tracks cost the same money as the wrong bars.

**Independent Test**: Bass lane selected, then a click on a section in which Bass and Keys play and Lead is empty: the action works on Bass and Keys.

**Acceptance Scenarios**:

1. **Given** section bars 5-8 with notes in Bass and Keys and an empty Lead, **When** the section is clicked and the action starts, **Then** the target tracks are Bass and Keys.
2. **Given** a range in which no track has a note, **Then** the target tracks are all tracks of the range.
3. **Given** a range whose playing tracks are all locked, **When** the action starts from the toolbar, **Then** nothing opens, nothing is sent and the message names the lock. The old
   note isn't used instead.

### User Story 3 - "Widened" is said only when it is true (Priority: P2)

**Why this priority**: a false notice makes the true one worthless.

**Independent Test**: a range that starts inside a bar; read the preview for the section and for the track.

**Acceptance Scenarios**:

1. **Given** a range that starts inside a bar, **When** the section is the target, **Then** the preview says that the selection was widened to whole bars.
2. **Given** the same range, **When** the track or the notes are the target, **Then** the preview doesn't say it.
3. **Given** the text of the bars is taken out of the product's preview, **Then** a test fails.

### Edge Cases

- Esc in the timeline clears the bars: the notes chosen before are the target again, and the roll shows them. Esc in the roll clears the notes: the bars are the target.
- The newest notes are deleted: the bars are the target. With neither, the track is offered as today.
- Another branch: the selection is carried over, and what was newest stays newest. Another song: both are cleared.
- A drag or a click in the roll that is given up with Esc restores the notes shown before.
- Known limit against FR-001, not repaired here: a click on a velocity bar selects its note, and Esc brings the notes shown before back. If bars were newest, their notes are newest
  afterwards, not the bars. The preview names the target before anything is sent.
- A click on a note of a song without a timeline range: as today.
- More than 8 tracks: refused before any send, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The newest of the two parts of the selection (notes or bars) MUST decide the target. Newest means the person's last selecting gesture (click, drag, key, section
  marker, motif occurrence, task event), also when it selects what was already selected.
  Moving a note of the selected bars is an edit and doesn't count; a click without a drag does.
- **FR-002**: Notes or bars that are derived again after a song change, a branch switch or a repaint MUST NOT change what is newest and MUST NOT change what the roll shows as
  selected, except that notes which no longer exist or can't be edited any more are dropped.
- **FR-003**: Setting a range MUST NOT write the chosen notes. If the newest part becomes empty, the other part is the target; if both are empty, the track as today.
- **FR-004**: With the range newest, the target's tracks MUST be the range's tracks that have a note starting in its bars; if none has, all the range's tracks. The request's
  record names the same tracks.
- **FR-005**: The preview, the request that is sent, the inspector and the timeline MUST name the same bars. With notes newest, the timeline says that its bars are not in use.
- **FR-006**: If the newest part can't be used because all its tracks are locked, the toolbar action MUST stop with the reason and MUST NOT take another target.
  If only some of its tracks are locked, the action MUST work on the others, leave the locked ones alone and name them, as today.
- **FR-007**: While the range is newest, the inspector's title is the range, its list names the tracks that have notes there when not all have, and the menu lists the section
  entries first. The entries for the notes chosen before then name their bars.
- **FR-008**: "Widened to whole bars" MUST be said only for the section target that comes from the selected range and isn't on bar lines.
- **FR-009**: What is newest MUST NOT be written to the stored request, its fingerprint or the text that is sent. Records made before stay readable and unchanged.
- **FR-010**: An open action window MUST keep the target it was opened with; what it names is what is sent. Nothing is sent without the existing press on Create and the existing
  consent; nothing is sent twice.

### Key Entities

- **Selection**: chosen notes, a range of bars with its tracks, the selected lanes, and which of notes and range is newest. View state only, never stored.
- **Target**: bars, tracks and, for notes, the notes that an action works on.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all five cases of story 1, 5 of 5 previews and requests name the bars selected last.
- **SC-002**: 0 requests go out for bars or tracks that the preview doesn't name.
- **SC-003**: 0 "widened" notices for targets that weren't widened.
- **SC-004**: With every chosen track locked, 0 requests go out and the message names the lock.

## Assumptions

- Tests use a stand-in model; nothing is sent to a real one and nothing is spent.
- The section entries chosen from the menu while notes are newest work as today, with the selected lanes.
- The single-track roll of the classic window has no range and isn't touched.
- The menu's rule "the toolbar takes the menu's first entry that can be used" (MG-1581) stays; only the order follows the newest part.
- MG-1584 (passed) isn't edited. MG-4740 adds the lock check before the send in the same preview; this feature doesn't depend on it.
- Not part of this feature: pressing Enter in a field of the action window can start the paid request (found by the same reader, reported to the lead).
