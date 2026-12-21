# Feature Specification: Open a finding in the piano roll and return with Alt+Left

**Feature Branch**: `feat/g-checks-2`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-3113 (review unit R-G-0003): "Open finding at bar 40 from bar 2 at zoom 4, press Alt+Left: the roll shows bar 2 at zoom 4
again and the undo stack is unchanged."

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: Where does the finding's bar appear in the roll? → A: At the left edge of the notes, so the bars after it are visible too.
- Q: Does opening move the playback position or start the audition? → A: No. It only changes what is shown.
- Q: Does opening select the finding's notes? → A: No. The selection belongs to the person's work and stays.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Look at a finding and come back (Priority: P1)

A musician works at bar 2. The list of findings names a problem at bar 40. The musician opens that finding: the piano roll shows
bar 40 on the track of the finding. After looking, Alt+Left brings back bar 2 at the zoom it had, and work goes on.

**Why this priority**: today a finding names its bar but does not lead there. The person has to scroll to it by hand and then find
the way back.

**Independent Test**: in the studio window, a song with one finding at bar 40; the roll at bar 2 and zoom 1/4; open, look, Alt+Left.

**Acceptance Scenarios**:

1. **Given** the roll at bar 2 and zoom 1/4 and a finding at bar 40, **When** the finding is opened, **Then** the roll shows bar 40.
2. **Given** that view, **When** Alt+Left is pressed, **Then** the roll shows bar 2 at zoom 1/4 on the earlier track.
3. **Given** a song with one step to undo, **When** a finding was opened and left again, **Then** the same step is next to undo, there
   is nothing to redo, and the song is the same.

### Edge Cases

- A finding without a place in the song (no bar): the view stays and the status line says so.
- The finding was made for an older version of the song: the list is read again first; a finding that is gone opens nothing.
- The finding's track has been deleted or it names no track: the bar is shown and the active track stays.
- The finding is opened right after a scroll: the place shown before the opening still counts as the earlier view.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A person MUST be able to open a chosen finding of the song with the keyboard (Enter) and the mouse (double-click).
- **FR-002**: Opening MUST show the first bar of the finding in the piano roll, at the left edge, on the finding's track, at the zoom in use.
  The playback position MUST stay.
- **FR-003**: The view shown just before the opening MUST be the one Alt+Left returns to: bar, zoom and active track.
- **FR-004**: Opening and returning MUST NOT change the song, the undo and redo steps, or the selection.
- **FR-005**: A finding without a place in the song MUST leave the view as it is and say so.
- **FR-006**: The description of the list MUST say how to open a finding, for screen readers too.

### Key Entities

- **Finding**: a problem found in the song, with its code, track, bars and message.
- **View**: active track, zoom and scroll place of the piano roll.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: From bar 2 at zoom 1/4, opening the finding shows bar 40 and one Alt+Left shows exactly the first view again.
- **SC-002**: The song, the next undo step and the redo state are identical before and after.
- **SC-003**: With the step that remembers the earlier view skipped, the test fails.

## Assumptions

- "Zoom 4" is the zoom 1/4 of the roll.
- The view history with Alt+Left and Alt+Right is that of MG-2211; the list of findings is that of MG-3794. Both exist.
- Findings made by agents have their own panel, which is out of scope.
- Offline; nothing is stored or sent.
