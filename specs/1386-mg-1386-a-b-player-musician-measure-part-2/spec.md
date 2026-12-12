# Feature Specification: Compare two songs by beats or by time

**Feature Branch**: `feat/b1000-studio-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1386: the timeline compare panel offers a beat-aligned view and a time-aligned view, and switching between
them redraws both songs on the chosen axis.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Is the axis remembered after the studio is closed? → A: No; a new panel starts with beats (FR-001).
- Q: What happens to the zoom when the axis changes? → A: The whole of the longer song is shown again (Edge Cases).
- Q: Which scale has the time view? → A: One scale for both songs; a second is as wide in one as in the other (FR-003).
- Q: Does the beat view line up bars or beats? → A: Quarter notes from the start, as today (Edge Cases, FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Switch the axis (Priority: P1)

A musician compares two versions of a song with different tempos. By beats, bar 9 of both stands at the same place. By time,
what sounds after 20 seconds in both stands at the same place, and the faster version is shorter.

**Why this priority**: with beats only, a difference in tempo can't be seen at all.

**Independent Test**: compare a song with a faster copy, switch to time and see that the copy's bar 9 moves to the left.

**Acceptance Scenarios**:

1. **Given** two songs with the same bars and different tempos, **When** the beat view is chosen, **Then** the same bar of
   both songs stands at the same horizontal place.
2. **Given** the same songs, **When** the time view is chosen, **Then** both songs are drawn again, the same second of both
   stands at the same place, and the same bar stands at different places.
3. **Given** the time view, **When** the musician goes back to beats, **Then** both songs look as they did at first.

### User Story 2 - Keep working in the time view (Priority: P2)

Scrolling, zooming, choosing a section and choosing bars work in the time view as they do in the beat view.

**Why this priority**: a view that can only be looked at is of little use in a comparison.

**Independent Test**: in the time view, zoom, scroll and choose a bar, and see that both songs follow and the right bar is chosen.

**Acceptance Scenarios**:

1. **Given** the time view, **When** the musician zooms or scrolls one song, **Then** the other shows the same seconds.
2. **Given** the time view, **When** the musician chooses a place in a song, **Then** the bar that sounds at that time is chosen.
3. **Given** a chosen axis, **When** assistive technology reads the panel, **Then** it says which axis is used.

### Edge Cases

- A song changes its tempo in the middle: in the time view its later bars are wider or narrower from that place on.
- The songs have different time signatures: the beat view lines up quarter notes, as before.
- One of the songs is missing or can't be shown: the choice still works for the other and the message stays.
- Two other songs are put into the panel: the chosen axis stays.
- A section is chosen when the axis changes: it stays chosen and its name, bars and time stay the same in the text.
- The marks of changed places between the two songs follow the chosen axis.
- A very long song: the time view fits the longer song in seconds; if it doesn't fit, the existing message says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The panel MUST offer "Beats" and "Time" as the axis. "Beats" MUST be chosen at first.
- **FR-002**: Switching MUST redraw both songs and the marks between them on the chosen axis at once.
- **FR-003**: In the time view, the horizontal place MUST depend only on the time in seconds from the start, for both songs
  with the same scale, with every tempo change taken into account.
- **FR-004**: Scrolling and zooming MUST keep both songs at the same place on the chosen axis.
- **FR-005**: Choosing sections, tracks and bars MUST give the same musical result on both axes.
- **FR-006**: The choice MUST have a spoken name, MUST work with the keyboard alone, and the panel's text MUST name the axis.
- **FR-007**: The beat view MUST look and behave exactly as it did before this feature.
- **FR-008**: Switching MUST NOT change either song.

### Key Entities

- **Axis**: beats or time; one for the whole panel.
- **Place**: the horizontal position of a bar, a section, a note or a mark.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the time view, the same second of both songs is at most one pixel apart, for constant and changing tempos.
- **SC-002**: After a switch to time and back, the drawing of both songs is identical to the first.
- **SC-003**: The whole switch takes one key action after the choice has the focus.

## Assumptions

- The time is that of the notes as written, from the start of each song, without silence added by a player.
- Other windows with a timeline keep their beat view.

## Dependencies

The existing timeline compare panel and the songs' tempo maps. Offline; no provider call.
