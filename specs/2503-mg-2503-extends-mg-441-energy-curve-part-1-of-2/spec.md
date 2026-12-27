# Feature Specification: MG-2503 Extends MG-441 Energy curve (part 1 of 2)

**Feature Branch**: `feat/r7-g059-evaluation` (spec directory `2503-mg-2503-extends-mg-441-energy-curve-part-1-of-2`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2503 (extends the passed MG-441 energy curve, part 1 of 2). A read-only section transition report over the MG-441 curve that leaves the MG-441 curve, its note and every stored value unchanged and adds no metric registry row. AC-1: boundary matching and transient classification. AC-4: relative note activity is a proxy, not actual loudness. AC-5: sections whose average matches the target while the bar profile is not steady. AC-6 (test backlog.r8_230.ac06): the harmony of each section's arrival note. AC-7: a contradiction mark for opposing planned and measured directions, cleared after a density edit. Each AC has a test and a planted-fault test. AC-2 and AC-3 are proposed as a split, not built here."

**Dependency**: MG-441 (pass). The intended energy is each section's stored target; the measured energy is the MG-441
per-bar measurement (MG-276, relative to the busiest bar). This feature reads the curve as it is; the curve, its
caveat note, target edits and generation requests are unchanged.

**Scope of this id**: AC-1, AC-4, AC-5, AC-6 and AC-7 of the ledger row. AC-2 ("keep named character across sound change
@ plan.themes") and AC-3 ("keep deliberate section outlier revision @ localized-revision") change the AI plan themes and
the localized revision path, which are outside the energy curve module; they are proposed as a separate split id.

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults (lead brief), not owner approvals.

- Q: Which bars are the "boundary bars"? → A: The last bar of the earlier section (startBar + bars - 1) and the first bar of the later section (startBar), with their MG-441 measured values; no averaging over several bars.
- Q: Which chord sounds at the arrival note when chords overlap, and what if a chord lists no pitch classes? → A: The first chord in song order with start <= onset < start + duration; a chord with an empty pitch-class list counts its root only.
- Q: Which value does "average matches the target" use? → A: The MG-441 section measured mean (its bars with material) against the section's stored target, |mean - target| <= 0.10.
- Q: What exactly is the MG-441 "reverted" state each planted test feeds the oracle? → A: A report built only from the MG-441 curve's per-section values (label, target, measured mean, difference): no boundaries, no shapes, no "average hides" mark, no arrivals and no proxy statement (the MG-441 note is the only text).
- Q: Which tests are named? → A: backlog.r8_230.ac01, ac04, ac05, ac06 and ac07, each with an _planted twin; ac06 is the ledger-named test, the others follow the same naming.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Does each section boundary move the way the plan says? (Priority: P1)

A musician has planned the chorus louder than the verse. At every section boundary they want to see the planned
direction (rise, drop or hold), the measured change across the boundary bars, whether the two match, and a clear
contradiction mark when the music goes the other way.

**Why this priority**: The section average and its target difference (MG-441) do not say whether the music actually
turns at the boundary.

**Independent Test**: Verse target 0.30 with dense bars, chorus target 0.80 with sparse bars: the boundary is planned
"rise", measured "drop", does not match and is marked as a contradiction. After notes are added to the chorus bars (a
density edit), the same boundary measures "rise", matches and the contradiction mark is gone.

**Acceptance Scenarios**:

1. **Given** two consecutive sections, **When** the report is built, **Then** the boundary lists the planned change (later target minus earlier target), the planned direction, the measured change (first bar of the later section minus last bar of the earlier section), the measured direction and whether they match.
2. **Given** a planned rise measured as a drop (or a planned drop measured as a rise), **Then** the boundary carries the contradiction mark and the report text names it.
3. **Given** that contradiction and a density edit that makes the later section's first bar busier than the earlier section's last bar, **When** the report is rebuilt, **Then** the contradiction mark is cleared.
4. **Given** a boundary bar without material, **Then** the measured direction is unknown and no contradiction is marked.

---

### User Story 2 - What shape does each section have, and what does its average hide? (Priority: P1)

The musician wants each section's bar profile named (steady, build, fade, spike, dip, uneven, or unknown) and a mark on
sections whose average matches the target although the bars inside move a lot, a case the section average alone cannot
show.

**Independent Test**: A section whose bars rise 0.25, 0.50, 0.75, 1.00 is a build; a section of equal bars is steady; a
section with one bar far above the rest is a spike. A section with target 0.50 whose bars alternate 0.25 and 0.75 has a
mean of 0.50 (matching the target) and is marked "average hides".

**Acceptance Scenarios**:

1. **Given** a section's measured bars, **Then** it is classified by the fixed rules of FR-002.
2. **Given** a section whose mean is within 0.10 of its target and whose shape is neither steady nor unknown, **Then** it is marked "average hides" with a sentence saying the average cannot show the shape.
3. **Given** a section with fewer than two bars with material, **Then** its shape is unknown and it is never marked.

---

### User Story 3 - Does each section arrive on the harmony? (Priority: P2)

At each section's start the musician wants to know whether the first melody note heard there is a chord tone of the
chord sounding at that moment.

**Independent Test**: A section that begins on E over a C major chord reports "chord tone"; one that begins on F# over
C major reports "non-chord tone"; a section with no chord at its first melody note reports "no chord"; a section with no
melody note in its first bar reports "no melody note".

**Acceptance Scenarios**:

1. **Given** each section, **Then** the arrival note is the first melody note whose onset lies in the section's first bar, and its pitch class is compared with the pitch classes of the chord sounding at that onset.
2. **Given** the four cases above, **Then** each is reported with its name, the note's bar and pitch, and the chord symbol when one sounds.

---

### User Story 4 - The measurement says what it is (Priority: P2)

The report states plainly that relative note activity is a proxy for energy and not actual loudness.

**Acceptance Scenarios**:

1. **Given** any report, **Then** it carries the proxy statement and marks the measurement kind as "relative note activity".

### Edge Cases

- Sections are taken in order of their start bar (song order on ties); a section with zero bars is skipped. Overlapping sections are reported as they are, with their own first and last bars.
- A song with fewer than two sections has no boundaries; shapes, arrivals and the proxy statement are still reported.
- A song without notes: every measured value is unknown, shapes are unknown, arrivals are "no melody note".
- The report never changes the song, the curve, the targets or any stored value.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1, AC-7): For each pair of consecutive sections, report the planned change and direction (rise above +0.05, drop below -0.05, else hold), the measured change and direction across the boundary bars (same thresholds; unknown when either bar has no material), `matches`, and `contradiction` = (planned rise and measured drop) or (planned drop and measured rise).
- **FR-002** (AC-1): Classify each section's bar profile over its bars with material, in this order: unknown (fewer than 2 bars); steady (max minus min below 0.10); build (never falling bar to bar); fade (never rising); spike (exactly one bar at least 0.25 above the mean of the other bars, the others within 0.10 of each other); dip (the same, one bar at least 0.25 below); else uneven.
- **FR-003** (AC-5): Mark "average hides" when the section's measured mean is within 0.10 of its target and its shape is neither steady nor unknown.
- **FR-004** (AC-6): For each section, report the arrival harmony: chord tone, non-chord tone, no chord, or no melody note, with the note's bar, pitch and the chord symbol.
- **FR-005** (AC-4): The report carries the statement "Relative note activity is a proxy for energy, not actual loudness" and the measurement kind "relative note activity".
- **FR-006**: Read-only and deterministic; the MG-441 curve, its note text and every stored value are unchanged; no metric registry row.
- **FR-007**: Every built AC (1, 4, 5, 6, 7) has a test, and a planted-fault test in which the MG-441 behaviour reverted to its passed state (the curve's per-section averages only) fails the ask's oracle.

### Key Entities

- **Section shape**: section, measured bars, mean, target, shape, average hides.
- **Boundary**: earlier and later section, planned change and direction, measured change and direction, matches, contradiction.
- **Arrival**: section, outcome, bar, pitch, chord symbol.
- **Transition report**: shapes, boundaries, arrivals, proxy statement, measurement kind.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted fixtures every boundary direction, match and contradiction is as worked; the contradiction clears after the density edit (1 of 1).
- **SC-002**: The six named shapes and unknown are each produced by their fixture (7 of 7), and the "average hides" mark appears on exactly the expected section.
- **SC-003**: All four arrival outcomes are produced by their fixtures (4 of 4).
- **SC-004**: Each planted fault is caught (5 of 5); the MG-441 curve output of the fixtures is byte-identical before and after.

## Assumptions

- The report is an analysis API with a readable text for the section-transition report; studio panel and CLI wiring is a follow-up, so no CLI command, schema literal or golden changes here.
- The melody line is the existing analysis melody line (Lead tracks, else theme tracks, else the highest pitched track; top note per onset).
- Thresholds (0.05, 0.10, 0.25) are fixed reporting conventions, not calibrated quality thresholds; no quality judgement is made.
- Offline; no provider call; no new dependency.
