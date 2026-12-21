# Feature Specification: Work state kept across a panel switch while playing (MG-2573)

**Feature Branch**: `feat/g-studio-window-4`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-2573, the residual after MG-584: selection, loop location, unsaved control values and transport position
kept across a panel switch while playing. Test `backlog.r8_300.ac01` [fail: a switch loses one of the four].

## Clarifications

### Session 2026-12-20

- Q: Which switches count? → A: the Studio/Panels tab, the workspace pages, and moving one panel between its page and the Panels tab.
- Q: How is "playhead kept" checked while playing a loop? → A: the song is still playing and the position lies inside the loop, never outside it; when stopped it is exactly the same.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Switching panels while the song loops loses nothing (Priority: P1)

A musician loops a few bars, has notes selected and is half-way through typing in a panel. They switch to another panel
and back while the song plays. The loop, the selection, the playhead and the typed text are as they were.

**Why this priority**: losing any of them interrupts listening, the moment the studio is meant to protect.

**Independent Test**: start a loop, select notes, type into a panel without applying, switch panels and pages in every
way the studio offers, and compare all four after each switch.

**Acceptance Scenarios**:

1. **Given** a song playing in a loop with notes and a track selected, **When** the person switches between the Studio
   and Panels tabs, **Then** it keeps playing, the loop starts and ends at the same place, the playhead stays in the
   loop and is not reset, and the selection is the same.
2. **Given** a text and a number typed into a panel but not applied, **When** the panel moves to the Panels tab and back
   to its page, **Then** both are still there, unapplied.
3. **Given** the same state, **When** the person changes the workspace page and returns, **Then** all four are kept.

### Edge Cases

- The switch happens while a typed value has keyboard focus: the value is kept and not applied to the song.
- The song is stopped: the playhead stays exactly where it was.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Switching the top tab, the workspace page or the place of a panel MUST keep playback running and MUST NOT
  reset the playhead.
- **FR-002**: The loop's on/off state, start and end MUST be unchanged by a switch.
- **FR-003**: The selected notes and the selected track MUST be unchanged by a switch.
- **FR-004**: Values typed or chosen in a panel and not yet applied MUST be unchanged by a switch and MUST NOT be applied
  by it.
- **FR-005**: A switch MUST NOT change the song or its version.

## Success Criteria *(mandatory)*

- **SC-001**: After each of at least six switches of three kinds (tab, page, panel place), all four kinds of state equal
  their values before the first switch; while playing, the playhead is inside the loop and playing.
- **SC-002**: The song's version is the same before and after.

## Assumptions

- A level change (Simple or Professional) and closing a window are not panel switches.
- A gap found by the test is fixed in this feature; where the studio already keeps the state, the test guards it.
