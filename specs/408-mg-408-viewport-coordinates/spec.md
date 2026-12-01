# Feature Specification: MG-408 Viewport coordinates

**Feature Branch**: `worktree-agent-a7a892f10ec719927` (spec directory `408-mg-408-viewport-coordinates`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-408 Viewport coordinates: Use integer ticks and pitch rows, viewport-relative coordinates and exact inverse mapping. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Roundtrip for variable meter, zoom and long songs; avoid giant coordinate overflow. Preserve existing functionality and approved Round 3 decisions."

**Divergence (recorded)**: built with MG-407 ahead of the studio shell phase (MG-392..MG-406); pure model work with no
shell dependency. The lead records this divergence.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: What happens when a requested viewport is out of bounds (for example a zoom step past the limit)? → A: Validation refuses it with a typed error and the caller keeps the previous valid viewport; a separate clamp helper brings scroll into range for callers that prefer clamping. Nothing is silently altered by validation itself.
- Q: When bars are narrower than two pixels, which bar lines are kept? → A: Walking left to right, the next bar line drawn is the first bar starting at or after two pixels beyond the previous drawn line; every drawn line is at an exact bar start, iterations stay bounded by the viewport width, and the result reports that bars were thinned.
- Q: What does the mapping do with a position outside the supported domain (before 0 or past 2^40)? → A: The forward mapping saturates the tick to plus or minus 2^40 so arithmetic can never overflow; such positions are always far off screen and clipped. The scene rejects notes outside the domain, so valid content never relies on saturation.
- Q: Is zoom or scroll persisted? → A: No. They are transient view state of this feature; persistence of view preferences is a later workspace concern (MG-409 and the workspace view-preferences table).
- Q: How are "round trips" demonstrated for long songs without trusting the implementation under test? → A: An independent integer oracle (quotient/remainder decomposition instead of a single multiply-divide) computes the expected pixel for each tick; exhaustive sweeps near 0 and near 2^40 compare both and check the span properties.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Click lands exactly where the music is (Priority: P1)

A musician clicks at a point in the roll. The click maps to an exact musical position (tick and pitch) and back to
the same screen position, at any zoom level, anywhere in the song, so notes are placed, selected and snapped where
they appear.

**Why this priority**: Every edit, hit test and snap depends on an exact, reversible mapping between screen and
music.

**Independent Test**: For many zoom levels and scroll positions, map every tick in a range to a pixel and back, and
every pixel to its tick span and back; all round trips are exact.

**Acceptance Scenarios**:

1. **Given** any valid zoom and scroll, **When** a tick is mapped to a pixel, **Then** that tick lies inside the tick span reported for that pixel.
2. **Given** a pixel whose span is not empty, **When** its first tick is mapped back to a pixel, **Then** the result is the same pixel.
3. **Given** a zoom of at least one pixel per tick, **When** a tick is mapped to a pixel and the tick under that pixel is read back, **Then** it is the same tick.
4. **Given** any vertical scroll and row height, **When** a pixel row is mapped to a pitch and the pitch back to its row, **Then** the pixel lies inside that pitch's row.

---

### User Story 2 - Zooming keeps the music under the pointer (Priority: P1)

The musician zooms in and out around the mouse pointer. The musical position under the pointer stays under the
pointer, and zooming in from an overview and back out returns exactly to the previous view.

**Why this priority**: Zoom drift is a common source of disorientation and the acceptance names zoom round trips.

**Independent Test**: Apply anchored zoom steps at random anchors; the anchor tick stays in the anchor pixel's span
after each step; overview -> detail -> overview restores the scroll position exactly.

**Acceptance Scenarios**:

1. **Given** an anchor pixel, **When** the zoom changes, **Then** the tick that was at the anchor is still inside the anchor pixel's span.
2. **Given** an overview zoom (at most one pixel per tick), **When** the user zooms to a detail zoom (at least one pixel per tick) and back at the same anchor, **Then** the scroll position is identical to the start.

---

### User Story 3 - Bars and beats line up in songs with changing meter (Priority: P1)

The grid shows bar and beat lines that line up exactly with the song's meter, including meter changes (e.g. 4/4 ->
3/4 -> 7/8 -> 5/4), and the bar under any line is the bar the musician expects.

**Why this priority**: Variable meter round trips are named in the acceptance.

**Independent Test**: Generate grid lines for a song with several meter changes at several zooms; every bar line
sits at the exact bar start tick and its pixel; reading the tick back from the line's pixel gives the same bar.

**Acceptance Scenarios**:

1. **Given** meter changes, **When** grid lines are produced, **Then** every bar line's tick equals the bar's start tick and its position equals the mapped pixel of that tick.
2. **Given** a zoom where a bar is narrower than two pixels, **When** grid lines are produced, **Then** bar lines are thinned (not dropped silently: the result reports the thinning) and the line count stays bounded by the viewport width.
3. **Given** beats narrower than six pixels, **When** grid lines are produced, **Then** beat lines are omitted and bar lines remain.

---

### User Story 4 - Very long songs stay exact and safe (Priority: P2)

A very long song (hours, or an imported file with extreme positions) scrolls to its end without drift, and no
drawing receives coordinates far outside the screen.

**Why this priority**: Acceptance: long songs, avoid giant coordinate overflow.

**Independent Test**: Map ticks near the maximum supported position at several zooms against an independent integer
oracle; check every coordinate handed to drawing stays within the guard band; check out-of-range viewports and notes
are refused with typed errors.

**Acceptance Scenarios**:

1. **Given** ticks near the maximum position (2^40), **When** mapped at extreme zooms, **Then** the result equals the independent oracle exactly and round trips hold.
2. **Given** a viewport with a zoom, size, row height or scroll outside the supported bounds, **When** validated, **Then** a typed error names the bound.
3. **Given** a note starting before 0 or ending after the maximum position, **When** the scene is built, **Then** the note is rejected and counted, never drawn.

---

### Edge Cases

- Zoom so far out that many bars share one pixel; zoom so far in that one tick spans many pixels (empty pixel spans).
- Negative pixel positions (left of the viewport) and positions left of tick 0.
- Pointer above pitch 127 or below pitch 0: pitch reported outside the keyboard (not clamped into a wrong note).
- Meter change on the first visible bar; song with no meter change; bars beyond the last meter change.
- Device pixel ratios such as 1.25 or 1.75: mapping is in device-independent pixels and unaffected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Musical positions MUST be integer ticks and integer pitch rows; drawing positions MUST be integer device-independent pixels relative to the viewport's top-left corner; no floating-point value may take part in the mapping.
- **FR-002**: Zoom MUST be a ratio of two positive integers (pixels per ticks); the forward mapping MUST be `x = floor(tick * num / den) - scroll`.
- **FR-003**: The system MUST provide the exact inverse: for each pixel, the half-open tick span of ticks that map to it (first tick, end tick), and the tick under a pixel (largest tick whose pixel is at or left of it).
- **FR-004**: The system MUST provide anchored zoom: changing zoom keeps the anchor tick (first tick of the anchor pixel) inside the anchor pixel's span.
- **FR-005**: The vertical mapping MUST be exact: pitch row `y = (127 - pitch) * rowHeight - scrollY`; inverse reports the pitch whose row contains the pixel, including values outside 0..127 above or below the keyboard.
- **FR-006**: The system MUST produce bar and beat grid lines from the song's meter map with exact bar-start ticks, bounded in count by the viewport width, thinning bar lines when bars are narrower than 2 pixels and omitting beat lines narrower than 6 pixels; the draw list MUST use these lines.
- **FR-007**: The system MUST validate a viewport and return typed errors for: size outside 0..16384, row height outside 1..256, zoom numerator outside 1..65536 or denominator outside 1..16,777,216, scroll outside the range reachable for positions 0..2^40.
- **FR-008**: The scene MUST reject (skip and count) notes starting before tick 0 or ending after tick 2^40.
- **FR-009**: Viewport-relative coordinates handed to any backend MUST lie within the guard band (64 pixels around the viewport), as established in MG-407.
- **FR-010**: The mapping MUST be independent of the display's device pixel ratio.
- **FR-011**: Positions outside -2^40..2^40 MUST be saturated before multiplication so no arithmetic overflows; a clamp helper MUST bring scroll into the valid range.

### Key Entities

- **Zoom**: integer ratio pixels/ticks.
- **Viewport**: size, scroll (absolute pixels), row height, zoom; validated.
- **Pixel span**: half-open tick range mapping to one pixel column (may be empty when zoomed in).
- **Grid line**: kind (bar/beat), bar index, tick, x.
- **Grid result**: lines plus flags for thinned bars and omitted beats.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of tick->pixel->span and pixel->tick->pixel round trips hold over at least 40 zoom levels x 20 scroll positions x 2,000 positions, including positions within 10,000 ticks of 2^40.
- **SC-002**: Overview -> detail -> overview anchored zoom restores the scroll position exactly in 100% of 1,000 random trials.
- **SC-003**: For a song with at least four meter changes, every produced bar line matches the bar start tick and pixel in 100% of cases at 10 zoom levels.
- **SC-004**: Grid line count never exceeds viewport width + 2 bar lines plus width beat lines.
- **SC-005**: 100% of invalid viewports in the negative suite are refused with the expected error code.

## Assumptions

- Maximum supported position 2^40 ticks (about 290,000 hours at 960 PPQ and 120 BPM); larger positions are out of domain.
- Bounds keep every intermediate product below 2^63: tick x numerator <= 2^56 and pixel x denominator stays within the same range.
- Snap to grid and tuplets belong to later roll features (MG-411+); this feature provides the exact mapping they use.
- No persistence: zoom and scroll are view state; persisting them belongs to the layer/view-preference model (MG-409) and the workspace.
- Sources: S420 (raster coordinate limit), S424 (logical vs device coordinates), S425 (floating-point rounding), S428 (high DPI device-independent pixels).
