# Feature Specification: Back and forward view history (MG-2211)

**Feature Branch**: `feat/g-studio-window-4`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-2211 (CAP-0570). Test `backlog.cap_0570.ac01_back_forward_view_history` [fail: only one saved view exists,
so there is no way back to the earlier view].

## Clarifications

### Session 2026-12-20

- Q: When does a view become a history entry? → A: when the person has rested on it for 0.6 seconds, or at once when they press Alt+Left or Alt+Right.
- Q: What do Alt+Left and Alt+Right do today in the roll? → A: the same as Left and Right without Alt except that Alt flips snapping for that nudge; the plain, Shift, Ctrl and Alt+Shift/Ctrl keys stay, only Alt alone with Left/Right now belongs to the history.
- Q: Which status texts are shown? → A: "Previous view." and "Next view."; at the ends "There is no earlier view." and "There is no later view.".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Go back to where I was looking, and forward again (Priority: P1)

A musician looks at the bass in bars 5-8 at high zoom, jumps to another track elsewhere in the song, and wants to
return. Alt+Left brings back the earlier view: the same active track, the same bars and the same zoom. Alt+Right goes
forward again.

**Why this priority**: moving between two places of a song is constant work; today it needs scrolling, zooming and
choosing the track by hand each time.

**Independent Test**: set three views that differ in track, bars and zoom; go back twice and forward twice; compare
track, first visible bar and zoom with each view.

**Acceptance Scenarios**:

1. **Given** view A, then view B, **When** the person presses Alt+Left, **Then** the active track, visible bars and zoom
   are those of A.
2. **Given** the person went back to A, **When** they press Alt+Right, **Then** B is shown again.
3. **Given** the person went back to A and then moved to a new view C, **When** they press Alt+Right, **Then** nothing
   changes and the status line says there is no later view.
4. **Given** no earlier view, **When** the person presses Alt+Left, **Then** nothing changes and the status line says so.

### Edge Cases

- One long scroll or a run of zoom steps is one view: a view counts once the person has rested on it for a short time,
  or when they go back.
- Playback that scrolls the roll by itself adds no view. After such scrolling Alt+Left first returns to the view the
  person chose last.
- The song is replaced or another project is opened: the history starts empty.
- A track of a remembered view was deleted: bars and zoom come back, and the active track stays as it is.
- More than 50 views: the oldest is dropped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST keep the views the person has visited (active track, visible bars and pitch area, zoom) in
  order, at most 50.
- **FR-002**: Alt+Left MUST show the previous view and Alt+Right the next one; both MUST also be menu commands.
- **FR-003**: A new view after going back MUST replace the later views.
- **FR-004**: Views that playback alone produced MUST NOT be added.
- **FR-005**: Going back or forward MUST NOT change the song, the selection, playback or the undo history.
- **FR-006**: At either end the command MUST change nothing and say so in the status line.
- **FR-007**: Opening or replacing a song MUST empty the history.

### Key Entities

- **View**: active track, horizontal zoom, row height, first visible time and pitch position.
- **View history**: the ordered views and the current place in them; kept in the window only, never saved.

## Success Criteria *(mandatory)*

- **SC-001**: After any walk of three different views, two steps back and two forward show each view exactly: same track,
  same zoom, same first visible time.
- **SC-002**: The way back takes one key press.
- **SC-003**: The song's content and version are identical before and after ten history steps.

## Assumptions

- The view is that of the Studio's piano roll. The workspace page and the open panels are not part of it.
- The rest time that ends a view is 0.6 seconds; going back does not wait for it.
