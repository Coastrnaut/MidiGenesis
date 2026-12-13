# Feature Specification: The piano roll protects the view and the notes the musician works on

**Feature**: MG-1562 | **Created**: 2026-12-12 | **Status**: Draft
**Source**: CAP-0195 (AC-1 to AC-5 kept, AC-6 and AC-7 merged into AC-3). Nearest: MG-412, MG-418, MG-428, MG-409.

## Background

Four small things disturb a musician in the layered piano roll. A wheel or touchpad that is still rolling after a scroll zooms the
view when Ctrl or Alt is pressed a moment later. A busy song cannot be reduced to one track or a few bars for a while and then be
brought back exactly. Two protections exist but nothing checks them: the view does not page while a note edge is being trimmed
(MG-428), and ghost notes keep an outline without colour (MG-412). The last point is trust: a locked track must refuse an edit in
the same words whichever way the edit is started.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: How is leftover scroll movement told apart from a wanted zoom? → A: By the device's own gesture phase where it exists, else by a rest of more than 150 ms between wheel events
- Q: Which tracks does "only these tracks" keep? → A: The active track and the tracks of selected notes
- Q: Does isolation change the saved visibility of tracks? → A: No; it lies on top of it, so ending it restores it exactly
- Q: May an edit put a note where it would vanish from sight? → A: No, it is refused with the reason
- Q: What does Escape do first? → A: It cancels a held gesture, then ends the isolation, then clears the selection

## User Scenarios & Testing

### User Story 1 - A late modifier key does not zoom (Priority: P1)

The musician scrolls, and presses Ctrl or Alt while the wheel is still delivering movement.

**Why this priority**: the place in the song is lost by a movement nobody asked for.

**Independent Test**: send scroll events, then the same stream with Ctrl held; compare the zoom.

**Acceptance Scenarios**:

1. **Given** a running scroll, **When** Ctrl or Alt is pressed and more movement of the same scroll arrives, **Then** the view keeps
   scrolling in the same direction and the zoom stays.
2. **Given** the wheel rested for more than 150 ms or a new touchpad gesture began, **When** the wheel moves with Ctrl or Alt held,
   **Then** the view zooms as before.

### User Story 2 - Isolate tracks or bars, then get everything back (Priority: P1)

The musician wants to see only the tracks or only the bars of the selected notes, works there, and returns.

**Why this priority**: hiding tracks one by one and remembering which were hidden before is slow and goes wrong.

**Independent Test**: hide one track, select notes in two places, isolate, edit, press Escape; compare visibility, selection and song.

**Acceptance Scenarios**:

1. **Given** four tracks of which one is hidden and a selection, **When** the musician isolates tracks, **Then** only the active track
   and the tracks of selected notes are shown, and the selection stays.
2. **Given** selected notes in bars 1 and 3, **When** the musician isolates bars, **Then** only notes that sound in bar 1 or bar 3 are
   shown, those of other tracks still as ghost notes with outline, and the selection stays.
3. **Given** any isolation, **When** Escape is pressed, **Then** exactly the tracks that were visible before are visible, all bars are
   shown, the ghost notes look as before, and the selection is kept. A second Escape clears the selection.
4. **Given** isolated bars, **When** an edit would put a note outside them, **Then** the edit is refused with the reason and the song
   is unchanged.
5. **Given** any isolation, **Then** the song has no new undo step, the roll says in words what is isolated, and the saved view
   holds the visibility from before.

### User Story 3 - The view stays still while a note edge is trimmed (Priority: P2)

**Independent Test**: play with follow on, hold an end edge, let the playhead pass the view, release.

**Acceptance Scenarios**:

1. **Given** playback with follow on and a held note edge, **When** the playhead leaves the view, **Then** the view does not move; after
   the release the edit is one step and the view follows again.

### User Story 4 - Ghost notes are recognisable without colour (Priority: P2)

**Independent Test**: convert the drawn colours of every theme to grey and compare ghost and active notes.

**Acceptance Scenarios**:

1. **Given** the light, dark or high-contrast theme shown in greyscale, **Then** every ghost note has an outline that differs from its
   own fill in lightness, and an ordinary active note has none.

### User Story 5 - A lock refuses in the same words everywhere (Priority: P2)

**Independent Test**: start "Regenerate selection" on a locked track from its key and from action search.

**Acceptance Scenarios**:

1. **Given** a locked track and a chosen range, **When** the edit is started with its key and then through action search, **Then** both
   are refused with the same message and the song is unchanged.

### Edge Cases

- Isolating bars with nothing selected, or tracks without any track: refused with a message, nothing changes.
- Isolating again with the same command ends that isolation only; tracks and bars can be isolated together.
- Another track outside the isolated ones becomes active, or the edit mode changes: the track isolation ends and the person is told.
- A track's visibility is changed elsewhere during an isolation: the change is kept and seen after the isolation ends.
- An isolated track is deleted: the others stay isolated; when none is left, the isolation ends.
- Another song is opened: the isolation ends.
- Escape during a drag cancels the drag first; the isolation stays.
- A device that gives no time for its wheel events: every event counts as new, as before.

## Requirements

### Functional Requirements

- **FR-001**: Wheel movement that continues a scroll MUST keep scrolling when Ctrl or Alt is pressed later, until the movement rests for
  more than 150 ms or the device reports a new gesture.
- **FR-002**: The roll MUST offer "only these tracks" (key I) and "only these bars" (Shift+I), and Escape MUST end both. All three MUST
  also be reachable with the pointer in the Studio window.
- **FR-003**: Isolation MUST be a view state: no song change, no undo step, not saved, and the stored visibility is not touched.
- **FR-004**: Isolation MUST keep the selection, when it starts and when it ends.
- **FR-005**: Isolated bars MUST be the bars in which the selected notes sound, as one or several separate ranges.
- **FR-006**: While bars are isolated, an edit that would create a note outside them, or move or lengthen one so that it no longer
  touches them, MUST be refused with code `pianoroll.outside_isolation` and a message saying how to end the isolation.
- **FR-007**: The roll MUST say what is isolated: in the drawing, in the description for screen readers, and at the control.
- **FR-008**: The tracks that isolation hides MUST NOT be editable in the roll while they are hidden.
- **FR-009**: The view MUST NOT page while a mouse button holds a gesture in the roll.
- **FR-010**: In greyscale each ghost note's outline MUST differ from its fill by at least 8 of 255 steps in every built-in theme.
- **FR-011**: A locked track MUST refuse "Regenerate selection" with the same message from the key and from action search.

### Key Entities

- **Isolation**: a set of tracks, a list of bar ranges, or both; lives only while the roll is open.

## Success Criteria

- **SC-001**: 0 zoom steps in all tested continued scrolls; 100% of the tested new Ctrl or Alt wheel movements still zoom.
- **SC-002**: After Escape, visibility of every track, selection and song are identical to those before the isolation in all tested cases.
- **SC-003**: Every ghost note of the test song has a distinguishable outline in all three themes.

## Assumptions

- The program has no greyscale display mode. FR-010 is judged on the drawn colours converted to grey, as a greyscale display or
  printout would show them.
- Regenerating is the edit that has both a key and an entry in action search; the keys of the roll itself are not listed there.
- FR-009 and FR-011 describe what the program already does; this feature adds the missing checks.
- Isolation belongs to the roll in the main window. Extra roll windows keep their own view.
