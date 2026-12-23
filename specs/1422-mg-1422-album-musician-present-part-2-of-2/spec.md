# Feature Specification: Boundary report with novelty proposals and the play range around a boundary

**Feature Branch**: `feat/r7-g147-album` (spec folder `specs/1422-mg-1422-album-musician-present-part-2-of-2`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1422 (album, musician: present, part 2 of 2; source CAP-0118). AC-1: A boundary report lists each section
boundary with its transition measures, and selecting a boundary plays the bars around it; the analysis also proposes
boundaries at checkerboard novelty peaks where none is declared. Test `core.analysis.boundary_novelty_proposals`
[fail: Novelty is measured only at declared boundaries and no boundary is proposed, or selecting plays from bar 1.]
Part 1 is MG-1420 (boundary cadence labels). The studio window part (an album panel that plays the selection) belongs to
another slot and is reported as a split; this feature gives the bar range the window plays and a playable excerpt.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04), recorded as a lead-reviewable
decision.

- Q: How does the musician pick a proposed boundary as well as a declared one? → A: The report gives one list of
  boundaries in bar order, each marked declared or proposed and numbered from 1; selecting number k picks the k-th entry
  of that list.
- Q: Which bar does the novelty of a boundary belong to? → A: The novelty curve value at the boundary's own first bar
  (the first bar of the section that starts there), so boundary bar 9 reads the curve at bar 9.
- Q: What range may `around` take? → A: Whole bars 1 to 8 (default 2); anything else is a usage error.
- Q: What happens when the track has no song yet? → A: The command fails with the album "track has no music" error
  naming the track; nothing is written.

## User Scenarios & Testing *(mandatory)*

The user is a musician shaping the form of an album track.

### User Story 1 - Every declared boundary with its transition measures (Priority: P1)

The musician wants one list of the song's section boundaries, each with the bar, the sections on either side, the
existing transition measures (the six seam measures: pitch jump, density step, harmonic continuity, cadence at the
boundary, closing long note, closing tonic) and the material change at that bar (checkerboard novelty), so the joins can
be compared at a glance.

**Independent Test**: a song with three declared sections; the report lists two boundaries with the same seam values
the existing seam report gives at those bars, and the novelty value of the novelty curve at those bars.

**Acceptance Scenarios**:

1. **Given** a song with sections A (bars 1-8), B (9-16), C (17-24), **When** the boundary report is made, **Then** it
   lists boundaries at bars 9 and 17 with the sections before and after, the six seam measures (or the reason one is
   unknown) and the novelty at that bar.
2. **Given** a song without sections, **When** the report is made, **Then** it lists no declared boundary and says so.

### User Story 2 - Selecting a boundary plays the bars around it (Priority: P1)

The musician selects one boundary and hears the bars around it, not the song from the start.

**Independent Test**: selecting the boundary at bar 17 gives the play range bars 15-18 (two before, two after) and an
excerpt whose first note is the first note of bar 15, moved to the excerpt start.

**Acceptance Scenarios**:

1. **Given** the song above, **When** boundary 2 (bar 17) is selected with the default of 2 bars each side, **Then** the
   play range is bars 15 to 18 and the excerpt holds exactly the notes that start in those bars.
2. **Given** a boundary at bar 2, **When** it is selected, **Then** the range is clamped to bar 1 and the report says it
   was clamped.
3. **Given** a planted excerpt that starts at bar 1, **When** it is checked, **Then** the test rejects it.

### User Story 3 - Proposed boundaries where the material changes but none is declared (Priority: P2)

The musician wants the analysis to point at bars where the music changes clearly but no section starts.

**Independent Test**: a song declared as one section whose material changes at bar 9; the report proposes bar 9.

**Acceptance Scenarios**:

1. **Given** one declared section over 16 bars whose bars 1-8 repeat one figure and bars 9-16 another, **When** the
   report is made, **Then** it proposes a boundary at bar 9 with its novelty value.
2. **Given** a song whose declared boundaries are the only change points, **When** the report is made, **Then** no bar
   at or next to a declared boundary is proposed.
3. **Given** planted reports with no proposal, or with proposals only at declared bars, **When** they are checked,
   **Then** the test rejects them.

### Edge Cases

- Songs shorter than 4 bars have no novelty curve: the novelty is unknown (never 0) and nothing is proposed.
- A boundary in the first or last two bars has no novelty value (the kernel needs two bars each side): unknown.
- Selecting a boundary number that does not exist is an error naming the valid range.
- A track without a song fails with the album "track has no music" error; nothing is written.
- A proposal is advisory: the song and album are never changed.
- Songs longer than the analysed bar limit of the novelty curve: bars past the limit get no novelty and no proposal;
  the report states the analysed bar count: the last song bar the curve reads (the last curve bar + 1), so a 16-bar
  song has 16 analysed bars.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The boundary report MUST list every declared section boundary (each section start after the first) in
  bar order with its 1-based bar, the section before and after, the six seam measures as the existing seam report gives
  them at that bar (value or unknown with its reason) and the checkerboard novelty at that bar (unknown when outside
  the curve).
- **FR-002**: The report MUST measure novelty at every bar of the curve, not only at declared bars, and propose a
  boundary at each bar where the novelty is a local peak of the curve, at least the proposal threshold 0.25, and at
  least 2 bars from every declared boundary. A local peak is higher than the curve value before it and the one after
  it (the first and last curve points have one neighbour). A run of equal neighbouring values (equal within 1e-9) is one
  peak, proposed at the first bar of the run when the run is higher than the values on both sides of it: 8 bars of A,
  one fill bar and 8 bars of B give two equal novelty values around the fill and one proposal at the first of them.
- **FR-003**: Selecting boundary k (1-based over the one list of declared and proposed boundaries in bar order) MUST give the play range from
  `around` bars before the boundary bar to `around - 1` bars after it (default around = 2: bars b-2 to b+1), clamped
  to the song's bars, with the start and end ticks and a flag when it was clamped; around is 1 to 8 whole bars.
- **FR-004**: The excerpt of a selection MUST hold exactly the notes that start inside the play range, shifted so the
  range start is time 0, with the song's tempo and metre at the range start; it never starts at bar 1 unless the range
  does.
- **FR-005**: A read-only album command MUST give the report for one album track's song, the play range of a selected
  boundary, and write the excerpt as a MIDI file only when an output path is given.
- **FR-006**: Advisory and read-only: the song and album are never changed; offline, deterministic; the existing seam
  report and novelty curve are unchanged; no metric registry rows.

### Key Entities

- **Declared boundary**: bar, sections before and after, six seam measures, novelty.
- **Proposed boundary**: bar, novelty, the nearest declared boundary distance.
- **Play range**: first bar, last bar, start tick, end tick, clamped flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the test songs, every declared boundary appears once with seam values equal to the seam report's.
- **SC-002**: The planted change at bar 9 inside one section is proposed; no proposal lies within 2 bars of a declared
  boundary.
- **SC-003**: The excerpt of every selected boundary starts at its range start and contains only notes from its range.
- **SC-004**: 3 of 3 planted faults (no proposal, proposals only at declared bars, excerpt from bar 1) are rejected.

## Assumptions

- The transition measures are the frozen seam measures; this feature adds no new measure.
- The proposal threshold 0.25 and the 2-bar distance are stated defaults of this report, not tuned on any corpus.
- The studio window part (album panel playback of the selection) is a split for the studio-window slot.
