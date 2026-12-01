# Feature Specification: MG-436 Timeline navigation

**Feature Branch**: `worktree-agent-ad5b164d6783183bb` (spec directory `436-mg-436-timeline-navigation`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-436 Timeline navigation: Overview/minimap, zoom, scroll and fit section/song. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Works across 160 bars and large fixture; shared playhead. Preserve existing functionality and approved Round 3 decisions."

**Divergence (recorded)**: built with MG-432..MG-435 ahead of MG-411..MG-431. The lead records this divergence.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: How is a fit zoom chosen exactly? → A: For target span T ticks and usable width W pixels (canvas width minus 2 x 8 px margin), zoom = W/T reduced by their greatest common divisor; when T exceeds the zoom denominator bound (2^24) the denominator is 2^24 and the numerator floor(W x 2^24 / T) (at least 1, flagged "does not fit" when that still overflows the width); scroll puts the target's begin at the left margin.
- Q: What is the zoom step and its bounds? → A: Factor 2 per step: zoom in halves the denominator when it is even, else doubles the numerator; zoom out halves the numerator when even, else doubles the denominator; steps that would leave the MG-408 bounds (num <= 65,536, den <= 2^24) are no-ops reported as "at limit".
- Q: How is the large fixture demonstrated without a timing claim? → A: A deterministic 160-bar song with 3/4, 4/4 and 7/8 sections, 20 tracks and 100,000 notes; the test builds the timeline, markers, scene and full draw list at fit-song and at a deep zoom, checks exactness invariants and bounded command counts (density bars at most one per column per lane), and prints the measured times to the evidence log only.
- Q: What does "shared playhead" own and who changes it? → A: A Qt-free `SharedPlayhead` (tick, follow preference, serial, listeners) owned by the studio window and passed to views; transport writes the tick, views only read it; follow suspension after a manual scroll is per view (view state), the follow preference is shared.
- Q: Is navigation state persisted? → A: No. Zoom/scroll are per-view state; persisting layouts belongs to the shell's saved layouts (MG-392+).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the whole song, then zoom in (Priority: P1)

The musician opens a 160-bar song: the timeline first fits the whole song. They zoom in around the build with
+/- (anchored so the point under focus stays put), scroll with the wheel or scroll bar, fit a section or the current
selection with one key, and fit the whole song again.

**Why this priority**: Overview first, then zoom to detail; long songs must stay navigable without losing exactness.

**Independent Test**: On a 160-bar song and a large fixture (100,000+ notes, mixed meters), fit song/section/
selection, zoom in and out to the bounds and scroll to both ends; check every result stays exact and in bounds.

**Acceptance Scenarios**:

1. **Given** a 160-bar song, **When** the timeline opens, **Then** the whole song (bar 1 to the end of bar 160) is visible with a small margin.
2. **Given** a section, **When** "fit section" is used, **Then** exactly that section's begin and end are visible and fill the width (within the margin and integer rounding).
3. **Given** any zoom, **When** zooming in or out, **Then** the tick under the anchor stays under the anchor pixel, and zoom stops at its bounds without overflow.
4. **Given** any zoom, **When** scrolling to the far left or right, **Then** scrolling stops at the song's start and end (plus margin).

---

### User Story 2 - Overview strip (minimap) (Priority: P1)

A thin overview strip always shows the whole song with section blocks and an outline of the part currently visible;
clicking in the strip centres the view there.

**Why this priority**: The overview keeps orientation while zoomed in (overview+detail).

**Independent Test**: For many viewport states, the strip's window outline maps exactly to the visible tick range;
clicking at any strip column centres the main view on that column's tick.

**Acceptance Scenarios**:

1. **Given** a zoomed-in view, **Then** the strip's outline covers exactly the strip pixels of the visible tick range (at least 2 px wide).
2. **Given** a click at strip column x, **Then** the main view is centred on the tick at x (clamped to the song).

---

### User Story 3 - One shared playhead (Priority: P1)

A single playhead position is shared by every view: the timeline, the piano roll and transport all show the same
tick. With follow on, the timeline pages to keep the playhead visible; scrolling by hand suspends follow until the
musician fits or re-enables follow.

**Why this priority**: Acceptance - shared playhead.

**Independent Test**: Two views subscribed to one playhead show the line at their own exact x for the same tick;
follow pages exactly when the playhead leaves the view; manual scroll suspends follow.

**Acceptance Scenarios**:

1. **Given** two views at different zooms sharing a playhead, **When** the position changes, **Then** both draw it at x = their own mapping of the same tick, and both are notified once.
2. **Given** follow on, **When** the playhead moves past the right edge, **Then** the view pages so the playhead is at 10% of the width.
3. **Given** follow on and a manual scroll, **Then** follow is suspended for that view until fit or re-enable.

### Edge Cases

- Empty song: fit uses one default bar; strip shows nothing but the outline.
- Song longer than the zoom bounds allow to fit: fit uses the smallest zoom and reports that the song does not fit completely.
- Very wide views (16,384 px) and very long songs: no integer overflow in pixel mapping.
- Playhead beyond the song end or negative: clamped to [0, song end] for display.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Fit song, fit section, fit range (selection) MUST compute a zoom and scroll that show exactly the target ticks within the canvas width minus margins, within the MG-408 zoom bounds.
- **FR-002**: Zoom in/out MUST change zoom by a factor of 2 per step, anchored at a given pixel (the tick at the anchor stays in that pixel), clamped to the zoom bounds.
- **FR-003**: Scrolling MUST be clamped to the song extent plus margin.
- **FR-004**: The overview strip MUST map the whole song to its width and show section blocks and the visible window outline exactly; a strip click MUST centre the main view on the clicked tick.
- **FR-005**: A shared playhead model MUST hold one position and follow flag, notify listeners once per change, and be usable by any number of views.
- **FR-006**: Follow MUST page the view when the playhead leaves it; manual scrolling MUST suspend follow for that view until fit or re-enable.
- **FR-007**: The timeline MUST draw the playhead line at its exact x when visible.
- **FR-008**: The view MUST offer keyboard navigation: +/- zoom, F fit song, Shift+F fit selection or focused section, Home/End, PageUp/PageDown; wheel scroll and Ctrl+wheel zoom; a horizontal scroll bar mirrors the scroll position.
- **FR-009**: Navigation MUST NOT change the song.

### Key Entities

- **Navigation viewport**: zoom (rational pixels per tick) and scroll over the canvas.
- **Overview strip**: width, zoom fitting the song, window rectangle.
- **Shared playhead**: tick, follow flag, serial, listeners.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a 160-bar song and a large fixture (100,000 notes, mixed meters), fit song shows bar 160's end inside the canvas and bar 1's start at the left margin in 100% of tested widths (200..16,384 px).
- **SC-002**: Anchored zoom keeps the anchor tick inside the anchor pixel for 100% of tested steps; zooming 40 steps each way never leaves the bounds or overflows.
- **SC-003**: The strip window equals the visible range for 100% of tested states; strip clicks centre exactly.
- **SC-004**: Two views sharing one playhead agree on the tick and compute their own exact x in 100% of tested positions; follow pages exactly when needed.
- **SC-005**: Building the read model and the draw list for the large fixture is measured and recorded (no pass threshold claimed as user-perceived performance); core tests run in the core-only build.

## Assumptions

- The view stays an optional widget; it is not wired into the main window in this feature, because adding a dock changes the baseline UX inventory and studio layout that another agent is changing (MG-411..MG-415). The lead can add the optional dock and regenerate the inventory once at merge. The existing studio TimelineWidget is unchanged.
- The piano roll consumes the shared playhead when its own transport/playhead feature lands (MG-411..MG-431); this feature provides the shared model and proves the same tick maps exactly in any viewport.
- Research: S510 (Ableton 6.1 overview, 6.2 zoom/follow), S511 (overview+detail), S512 (overview first), S514 (Qt scroll area contract).
