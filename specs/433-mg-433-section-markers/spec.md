# Feature Specification: MG-433 Section markers

**Feature Branch**: `worktree-agent-ad5b164d6783183bb` (spec directory `433-mg-433-section-markers`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-433 Section markers: Display intro/build/theme/break/climax/outro/custom markers with lengths. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Exact tempo/meter boundaries; click selects correct region. Preserve existing functionality and approved Round 3 decisions."

**Divergence (recorded)**: built with MG-432 ahead of MG-411..MG-431; consumes the merged MG-407..MG-410 viewport
contract and the MG-432 timeline read model. The lead records this divergence.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Which type words map to which marker kind? → A: Case-insensitive exact words: intro, introduction → intro; build, buildup, build-up, riser, prechorus, pre-chorus → build; theme, verse, chorus, hook, a, b → theme; break, breakdown, bridge, interlude → break; climax, drop, peak → climax; outro, ending, coda → outro; anything else (including empty) → custom. The original type text is always shown, so the mapping only chooses the kind badge.
- Q: How is "exact" time demonstrated without floating point? → A: Microseconds = floor(sum over tempo segments of ticks x microsPerQuarter / ppq), computed with exact integer arithmetic (checked 64-bit products; one division at the end); the oracle sums tick by tick with an independent rational accumulator. Overflow is refused with `timeline.time_overflow`, never approximated silently.
- Q: What is the pixel rectangle of a marker for drawing and hitting? → A: x0 = viewport x of begin, x1 = max(x0 + 1, viewport x of end), using the shared MG-408 integer viewport; a pixel x hits when x0 <= x < x1; among hits the later-starting marker (then higher index) wins, matching the draw order (time order, later drawn on top).
- Q: Does clicking a marker change the song or persist anything? → A: No. A hit returns region data; the view emits it as a selection request. Persisting or acting on selections is MG-435 (shared selection model) and later edit features through the document/workspace path.
- Q: Where does the marker row appear? → A: In a new arrangement timeline view (optional advanced dock, not default, hidden at startup); the existing studio TimelineWidget and layout are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read the song form from markers (Priority: P1)

A musician looks at the marker row above the track lanes and sees, for every section, a labelled marker with its
kind (intro, build, theme, break, climax, outro or custom), its bar range and length in bars, and its start time and
duration in minutes and seconds - correct even where the tempo or meter changes inside or between sections.

**Why this priority**: The section row is how a musician reads and talks about song form; wrong boundaries or times
mislead every later edit and AI instruction.

**Independent Test**: Build markers for fixtures with meter and tempo changes and compare bar ticks, bar ranges and
exact microsecond times against an independent tick-by-tick oracle.

**Acceptance Scenarios**:

1. **Given** a section of type "build" starting at bar 9 for 8 bars, **When** markers are built, **Then** its marker reads kind "build", bars 9-16 (1-based display), 8 bars, with begin/end ticks equal to the exact bar boundaries.
2. **Given** a tempo change in the middle of a section, **When** markers are built, **Then** the section's start time and duration equal the exact sum of each tempo segment, with no rounding drift across the song.
3. **Given** a meter change at a section boundary, **When** markers are built, **Then** the boundary tick is the exact bar start under the new meter and the marker lists the meter at its start.
4. **Given** a section type that is not one of the six named kinds, **When** markers are built, **Then** the marker kind is "custom" and the original type text is still shown.

---

### User Story 2 - Click a marker to select its region (Priority: P1)

The musician clicks a marker and the whole section region is selected; clicking exactly on the first or last pixel
of a marker, or on adjacent markers, always selects the marker that is drawn under the pointer.

**Why this priority**: Acceptance - click selects the correct region.

**Independent Test**: For every pixel column of the marker row at several zoom levels and scroll offsets, compare the
hit result with a brute-force check against the drawn marker rectangles.

**Acceptance Scenarios**:

1. **Given** markers drawn at some zoom, **When** the user clicks inside a marker's rectangle, **Then** that section's exact region (begin and end ticks, section key) is reported as selected.
2. **Given** a click between markers (a gap) or beyond the song, **Then** nothing is selected.
3. **Given** overlapping sections, **When** the user clicks where they overlap, **Then** the marker drawn on top (the later-starting one) is selected, consistently with the drawing order.
4. **Given** keyboard focus on the marker row, **When** the user presses next/previous, **Then** the next/previous marker in time order is selected (no pointer needed).

### Edge Cases

- No sections: empty marker row, no selection; the row says "No sections".
- Section narrower than one pixel at the current zoom: drawn as a one-pixel marker that is still hittable; label hidden but available to screen readers and the tooltip.
- Overflowing time computation (extreme tempo values on very long songs): refused with `timeline.time_overflow`; the marker row shows the bar information only.
- Tempo change exactly at a section boundary: belongs to the following section.
- Song changes while a marker is selected: the selection is re-derived from the new snapshot by section key or cleared (MG-435 owns selection lifetime).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each section MUST have a marker with kind (intro, build, theme, break, climax, outro, custom), label, original type text, 1-based first and last bar, length in bars, begin/end tick and lock state.
- **FR-002**: Kind mapping MUST be a fixed, documented, case-insensitive table from section type text; unknown types map to custom.
- **FR-003**: Marker begin/end ticks MUST equal the exact bar-start ticks of the song's meter map.
- **FR-004**: Marker start time and duration MUST be computed exactly from the tempo map (integer microseconds, floor), with tempo changes inside a section included and a change at the boundary assigned to the later section.
- **FR-005**: Each marker MUST list the meter and tempo at its start and the tempo/meter changes strictly inside it.
- **FR-006**: Hit testing MUST use the same pixel rectangles as drawing (minimum one pixel wide); overlapping markers resolve to the later-starting (drawn on top) marker; gaps and out-of-song positions return no hit.
- **FR-007**: A hit MUST yield the section's exact region (index, key, begin, end).
- **FR-008**: Previous/next marker navigation MUST follow time order (begin tick, then index) and be operable without a pointer.
- **FR-009**: Each marker MUST provide a text description for labels, tooltips and screen readers (kind, label, bars, length, start time, duration) so meaning never depends on colour.
- **FR-010**: Markers MUST be derived from the MG-432 read model only; they MUST NOT change the song and MUST be rebuilt when the song changes.
- **FR-011**: A timeline view MUST draw the marker row and report marker clicks, available as an optional, non-default view (the existing studio layout is unchanged).

### Key Entities

- **Section marker**: section index and key, kind, label, type text, bar range, ticks, exact start/duration in microseconds, start meter and tempo, inner changes, lock, description text.
- **Marker hit**: section index, key, begin and end tick.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For all fixtures (fixed and at least 200 randomized songs with meter and tempo changes), 100% of marker ticks and microsecond times equal the independent oracle.
- **SC-002**: For every pixel column at at least 6 zoom/scroll combinations, 100% of click results equal the brute-force rectangle check.
- **SC-003**: Every named kind and at least 5 unknown types map as documented in 100% of cases.
- **SC-004**: Building markers never changes the song (byte-identical in 100% of runs).
- **SC-005**: The core-only configuration builds and runs the marker tests; the timeline view test runs offscreen.

## Assumptions

- Sections remain the canonical `Composition::sections` (MG-432); markers add display data only. Editing sections (move, resize, rename) is a later arrangement feature (MG-437+), through the document/workspace edit path.
- Bars are 0-based internally and 1-based in all displayed text.
- Times are displayed as m:ss.mmm from integer microseconds (floor); the exact value is kept for tests and AI scope text.
- The view is added as an optional advanced view; making it the default belongs to the shell features.
- Research: S510 (Ableton Arrangement View: locators and selection), S513 (WCAG 2.2 SC 2.5.7: single-pointer alternatives - click instead of drag).
