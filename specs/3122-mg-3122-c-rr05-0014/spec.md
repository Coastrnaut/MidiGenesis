# Feature Specification: MG-3122 Previous view returns to bar 12's zoom and scroll

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Review c RR05-0014 (source e5-c-destinations.tsv:25): "Zoom into bar 12, then to bar 40, press View Back: the roll returns to bar 12's zoom and scroll and the revision is unchanged"; a planted run where it does not must be rejected.

## What already exists on main

MG-2211 built the piano roll's view history: View > Go > Previous view (Alt+Left) and Next view (Alt+Right), up to 50 places, view state only, never saved with the song. Its test, backlog.cap_0570.ac01_back_forward_view_history (tests/gui/test_view_history.cpp), shows three views that differ in track, zoom and bars, goes back and forward through them exactly, and checks that the song, selection and revision stay as they are. That covers the behaviour RR05-0014 asks for. What it does not check is the exact sequence in the source (bar 12, then bar 40), or the row height and vertical scroll, which are part of "zoom and scroll".

## Clarifications

### Session 2026-12-22

- Q: Which command is "View Back"? → A: View > Go > Previous view (Alt+Left), the window's view history; the roll's own "Back one zoom step" (U) is a different command and is not changed here.
- Q: Is this a new test or a change to the existing one? → A: A new test slot in the same test file, registered as backlog.rr05_0014.ac01_view_back_bar12; the existing test is unchanged.
- Q: Does the stored place already hold row height and vertical scroll? → A: Yes, the view history's place holds active track, zoom, row height, horizontal and vertical scroll; this id checks that all of them come back.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Back to the bar the person zoomed into (Priority: P1)

A musician zooms into bar 12, looks there, then zooms to bar 40. They press Previous view. The roll shows bar 12 again at the same horizontal zoom, row height, horizontal scroll and vertical scroll, and the song is not changed.

**Why this priority**: It is the source's only acceptance.

**Independent Test**: In the studio window, set the view to bar 12 at one zoom and row height and a vertical scroll, rest, set it to bar 40 at another, then press Alt+Left: all four view values equal those at bar 12 and the revision is unchanged.

**Acceptance Scenarios**:

1. **Given** a song of at least 48 bars and a view at bar 12 (zoom A, row height A, vertical scroll A; each different from bar 40's values) that the person rested on, **When** they move to bar 40 (zoom B, row height B, vertical scroll B) and press Previous view, **Then** the roll shows bar 12 at zoom A, row height A and vertical scroll A, with bar 12 at the same horizontal position as before.
2. **Given** the same steps, **When** Previous view is pressed, **Then** the song bytes, the revision and the undo history are unchanged.
3. **Given** a planted restore that keeps the current horizontal scroll (or zoom) instead of the stored one, **When** the test runs, **Then** it fails.
4. **Given** the person did not rest at bar 40, **When** they press Previous view, **Then** bar 40 is still recorded first and the roll returns to bar 12 (the step itself records the view shown).

### Edge Cases

- Bar 12 was never rested on: Previous view goes to the earlier place (MG-2211 rule, unchanged), or says "There is no earlier view."
- A meter change between bar 12 and bar 40: bar positions come from the song's own bar grid.
- Both song kinds (song workspace and classic .mgproj) show the same view; the view is never stored in either.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After the bar 12, bar 40, Previous view sequence, the roll MUST show bar 12 with the horizontal zoom, row height, horizontal scroll and vertical scroll it had there.
- **FR-002**: The active track stays the same in this sequence (the existing test covers a track change). Previous view MUST NOT change the song, its revision or its undo history.
- **FR-003**: A planted restore that drops the stored horizontal scroll or zoom MUST fail the test.
- **FR-004**: The sequence is checked by a new test, backlog.rr05_0014.ac01_view_back_bar12, a new case in the same test program. The existing test backlog.cap_0570.ac01_back_forward_view_history MUST keep its name and its own case unchanged; because it runs the whole program, it also runs the new case.
- **FR-005**: No provider calls; the test runs offscreen.

## Success Criteria *(mandatory)*

- **SC-001**: 4 of 4 view values (horizontal zoom, row height, horizontal scroll, vertical scroll) equal those at bar 12 after Previous view.
- **SC-002**: The revision and song bytes are identical before and after the navigation.
- **SC-003**: The planted restore fails the test 1 of 1 times.

## Assumptions

- "Zoom into bar 12" means the view the person sets with the roll's zoom and scroll at bar 12; the test sets it the way the existing test does (the roll's view restore), then rests longer than the rest time.
- This is the smallest testable reading: the behaviour is implemented on main (MG-2211); this id adds the source's exact sequence and the two values the existing test does not compare. If row height or vertical scroll are not restored on main, that is a product fix under this id in StudioShell::stepView.
- No edit path is involved (view only): no lock, guard or song kind rule applies, and no song is written.
- No metric registry rows and nothing the CHART reads.
- GUI test, studio window slot; about 1 h; no split.
