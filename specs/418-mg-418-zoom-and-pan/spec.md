# Feature Specification: MG-418 Zoom and pan

**Feature Branch**: `worktree-agent-ac7c9ba5d07f9f204` (spec directory `418-mg-418-zoom-and-pan`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-418 Zoom and pan: Horizontal/vertical zoom, wheel modifiers, scroll and fit selection/song. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Cursor-anchored zoom and predictable pan at DPI scales. Preserve existing functionality and approved Round 3 decisions."

**Context**: The layered roll has an exact integer viewport with an anchored zoom primitive (MG-408) but no way for
the musician to zoom, scroll or fit the view. This feature adds wheel and keyboard navigation: zoom time and row
height around the pointer, scroll in both directions, and fit the selection or the whole song, with the same result
at any Windows display scale.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: What exactly does "cursor-anchored" guarantee with integer pixels? → A: The first tick of the anchor pixel before zooming lies in the anchor pixel's tick span after zooming (the MG-408 zoomedAt invariant); vertically the anchor's pitch row still contains the anchor y. Exact sub-pixel position is not preserved.
- Q: How are display scales demonstrated without real monitors? → A: The same offscreen widget test runs four times with Qt's display scale factor set to 1, 1.25, 1.5 and 2 (real Qt high-DPI coordinate handling, logical coordinates in events); the core check additionally maps simulated physical pointer positions through each scale (floor of physical/scale). No monitor measurement is claimed.
- Q: Does the wheel zoom (Ctrl) conflict with the timeline (MG-435) or shared playhead? → A: No; this feature changes only the roll's own viewport. Synchronising the roll with the timeline view is out of scope.
- Q: What happens with a held mouse button during wheel zoom? → A: Any drag in progress continues; its preview recomputes with the new viewport on the next move (no edit is committed by zooming).
- Q: Is the viewport remembered? → A: No; view state for the session only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Zoom where I point (Priority: P1)

With the pointer over a note, the musician holds Ctrl and turns the wheel: time zooms in or out and the note stays
under the pointer. Holding Alt and turning the wheel changes the row height, and the pitch under the pointer stays
under it.

**Why this priority**: Acceptance criterion: cursor-anchored zoom.

**Independent Test**: For random viewports, anchors and zoom steps, the tick at the anchor pixel before zooming lies
inside the anchor pixel's tick span after zooming; the pitch row under the anchor stays under it.

**Acceptance Scenarios**:

1. **Given** the pointer at x over tick T, **When** the musician zooms time in or out by any number of steps, **Then** T remains within the pixel column at x (until a zoom limit is reached, where nothing changes).
2. **Given** the pointer over pitch P, **When** row height is zoomed, **Then** P's row still contains the pointer.
3. **Given** a high-resolution wheel sending eight 15-unit events, **When** zooming, **Then** the result equals one 120-unit notch.

---

### User Story 2 - Pan predictably (Priority: P1)

The plain wheel scrolls vertically (three rows per notch), Shift+wheel (or a tilt wheel) scrolls horizontally, Page
Up/Page Down scroll an octave and Ctrl+Page Up/Page Down scroll a page of time. Scrolling forward and back by the same
amount returns exactly to the starting view, and scrolling stops at the song's limits.

**Why this priority**: Acceptance criterion: predictable pan.

**Independent Test**: Pan +n then -n restores the viewport exactly for random n inside the limits; scroll amounts
equal their definitions; clamping at both ends.

---

### User Story 3 - Same behaviour at any display scale (Priority: P1)

At 100%, 125%, 150% and 200% display scale, zoom stays anchored at the pointer and panning moves by the same number of
logical pixels.

**Why this priority**: Acceptance criterion: at DPI scales.

**Independent Test**: The widget tests run at scale factors 1, 1.25, 1.5 and 2 and assert the same anchored-zoom and
pan invariants; the core check simulates fractional pointer positions of each scale.

---

### User Story 4 - Fit selection or song (Priority: P2)

Z fits the selected notes (time and pitch) into the view; X fits the whole song. Ctrl+= / Ctrl+- zoom time around the
pointer if it is over the roll, otherwise around the view centre; Ctrl+Shift+= / Ctrl+Shift+- zoom rows.

**Why this priority**: Fast navigation; keyboard equivalent of wheel zoom.

**Independent Test**: After fitting, every selected (or every) note's rectangle lies inside the view with the margin;
the chosen zoom is the largest level that fits.

### Edge Cases

- Zoom at the minimum or maximum level: further zoom steps change nothing.
- Fit with no selection: Z falls back to the whole song; empty song: nothing changes, status text says so.
- A single very short note: fit uses the largest zoom level and keeps it inside the view.
- Pointer outside the roll for keyboard zoom: the view centre is the anchor.
- Very tall rows or tiny view heights: vertical fit uses the smallest row height that shows the range, or the smallest level.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Time zoom MUST step through a fixed ladder of exact levels (1 pixel per 2^20 ticks up to 16 pixels per tick) and keep the tick under the anchor pixel inside that pixel.
- **FR-002**: Row-height zoom MUST step through 2, 3, 4, 5, 6, 8, 10, 12, 14, 16, 20, 24, 28, 32, 40, 48, 56, 64 pixels and keep the pitch row under the anchor under it.
- **FR-003**: Wheel MUST map as: plain = vertical scroll (3 rows per notch), Shift = horizontal scroll (48 logical px per notch), Ctrl = time zoom at the pointer, Alt = row zoom at the pointer; a horizontal wheel delta scrolls horizontally; partial deltas accumulate so 8 x 15 units equal one notch.
- **FR-004**: Pan MUST be exact and reversible within the scroll limits and clamped at the limits.
- **FR-005**: Keys MUST provide: Ctrl+= / Ctrl+- time zoom, Ctrl+Shift+= / Ctrl+Shift+- row zoom, Page Up/Down one octave, Ctrl+Page Up/Down one view width of time, Z fit selection (song when nothing is selected), X fit song.
- **FR-006**: Fit MUST choose the largest zoom level and row height that show the target range with a 16 px horizontal margin and centre the pitches.
- **FR-007**: All positions MUST be logical pixels; fractional pointer positions MUST map to the logical pixel containing them (floor), at any display scale.
- **FR-008**: Zoom, pan and fit MUST NOT change the song, the selection or files; the piano keyboard (MG-416) follows the roll.
- **FR-009**: The current zoom (time and rows) MUST be available as text in the accessible description.

### Non-functional Requirements

- **NFR-001**: Navigation logic MUST be Qt-free integer core logic.
- **NFR-002**: No network or file writes.

### Non-goals

- Scroll bars and an overview/minimap (timeline MG-435 provides navigation), animated/smooth zoom, touch pinch gestures, saving view state.

### Error states

- Fit with nothing to fit: status "Nothing to fit." and no change.

### Data ownership

- Viewport (zoom, scroll) is view state of the roll; nothing is written to the song.

### Key Entities

- **Zoom ladder**, **row ladder**, **wheel accumulator** (per action remainders), **note bounds** (tick range, low/high pitch).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Over at least 20,000 random anchored zooms, 100% keep the anchor tick inside the anchor pixel span and the anchor pitch under the anchor row.
- **SC-002**: Over at least 10,000 random pan round trips inside the limits, 100% restore the view exactly.
- **SC-003**: The same anchored-zoom and pan assertions pass at display scales 1, 1.25, 1.5 and 2.
- **SC-004**: After fit, 100% of target notes are fully visible and no larger ladder level would fit.

## Assumptions

- Modifier mapping follows a widely documented DAW convention (S564: Ctrl+wheel time zoom, Alt+wheel row zoom; Z/X fit; Page Up/Down octave). Wheel accumulation per Qt angle-delta guidance (S565).
- Sources S564, S565 (range S560..S569).
