# Feature Specification: MG-2395 Extends MG-245 Narrative energy planning (planned energy changes, section register, mixed chord articulation)

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2395-mg-2395-extends-mg-245-narrative-energy-planning`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2395: Extends passed MG-245 Narrative energy planning. AC-1 show the source (planned) energy change in the analyze output; AC-2 show the chorus texture register raise in the realised section texture; AC-3 keep chord-level mixed articulation in song.musicxml; AC-4 regenerate a section toward a new energy target, checked by song.energy_curve_fit. Tests backlog.r8_122.ac01..ac04 with planted faults reverting to MG-245 behaviour."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: Which measured energy does the energy-change view show per section? → A: The per-section energy that `song.energy_curve_fit` already describes, e = (d / max d + mean velocity / 127 + active tracks / tracks with notes) / 3, before its min-max normalisation, read through a new read-only helper; the metric itself, its value and its explanation stay unchanged.
- Q: How does a person ask for the view? → A: A new `analyze --energy-changes` flag adds an `energy_changes` array (from, to, planned, measured or null, difference or null) and an `energy_plan_flat` boolean to the JSON output; without the flag the output is byte-identical.
- Q: Where is the section register shown? → A: In the section texture library as an opt-in register row set and text (the trace has no CLI surface today); the existing `sectionTexture` rows, text and JSON are unchanged.
- Q: When does a chorus count as "raised"? → A: When its mean pitch is strictly above the previous section's mean pitch; the change is rounded to one decimal place in the text.
- Q: Which articulation does each chord note get in the score? → A: Its own (staccato, accent, tenuto, strong-accent), written on that note; legato from slurs keeps its current handling; when all notes share one articulation the first note alone carries it as today.

## User Scenarios & Testing *(mandatory)*

MG-245 plans energy per section and realises it in density, dynamics and register. A producer reading the analysis
cannot see where the plan itself asked for a change, cannot see the register of each section next to its texture,
and loses per-note articulation of chords in the exported score.

### User Story 1 - Planned energy change in the analyze output (Priority: P1)

A producer runs the analyze command and wants, for each pair of consecutive sections, the planned energy change
(from the song's stored section energy targets) beside the measured change, so a planned lift that did not happen is
visible.

**Why this priority**: AC-1; the plan is the source of every later energy check.

**Independent Test**: a planted song with sections verse 0.4, chorus 0.8, verse 0.4 and notes that realise only the
first lift. The output lists two boundaries with planned +0.4 and -0.4 and the measured changes; the second boundary
shows a planned drop that was not measured.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** analyze runs with the energy-change view, **Then** each boundary lists planned change, measured change and their difference, in section order.
2. **Given** a section with no notes, **Then** its measured value and difference are null (unknown), never 0.
3. **Given** a song whose sections all carry the default target 0.5, **Then** every planned change is 0 and the view says the plan is flat.
4. **Given** analyze without the view, **Then** its output is byte-identical to today's.

---

### User Story 2 - Register beside the realised section texture (Priority: P2)

A producer reads the section texture trace and wants each section's register (lowest, highest and mean pitch of
pitched notes) and the change from the previous section, with a marker when a chorus is higher than the section
before it.

**Why this priority**: AC-2; the trace lists roles but not where they sit.

**Independent Test**: a planted song whose chorus is 5 semitones higher in mean pitch than the verse before it; the
chorus row shows the register, +5.0, and the "register raised" marker; the verse rows show no marker.

**Acceptance Scenarios**:

1. **Given** the planted song, **Then** the chorus row shows its register and "register raised (+5.0)".
2. **Given** a section with no pitched notes, **Then** its register is "none" and no change is computed for it or the next section.
3. **Given** the existing texture text and JSON without the register view, **Then** they are unchanged.

---

### User Story 3 - Mixed articulation inside a chord survives the score export (Priority: P2)

A producer exports a song whose chords hold notes with different articulations (one note staccato, one accented).
The exported score writes each note's own articulation, and the export report no longer lists an articulation loss
for that chord.

**Why this priority**: AC-3; the score writes one articulation per chord today and reports the others as lost.

**Independent Test**: a two-note chord with a staccato and an accent; the exported score carries a staccato on one
note and an accent on the other; reading the score back gives both articulations; a chord whose notes share one
articulation exports byte-identically to today.

**Acceptance Scenarios**:

1. **Given** the mixed chord, **When** exported, **Then** each note carries its own articulation and the round-trip reports no articulation loss for it.
2. **Given** chords with a single shared articulation, **Then** the exported score is byte-identical to today's.

---

### User Story 4 - Regenerate a section toward a new energy target (Priority: P3, needs research ruling)

A producer sets a new energy target for one section and regenerates that section, then checks the result with the
energy-curve fit metric.

**Why this priority**: AC-4; it is checked by a metric the CHART reads (`song.energy_curve_fit` is in the range
declaration and genre statistics), so it waits for a research ruling and is not planned here.

### Edge Cases

- Songs with fewer than two sections: no boundaries; the energy-change view says so.
- Sections without notes: measured change is unknown, never 0.
- A chord with three notes and two articulations: each note keeps its own.
- Legato marks derived from slurs keep their current handling.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analyze command MUST offer an opt-in energy-change view listing, per consecutive section pair, planned change (difference of stored section energy targets), measured change (difference of the MG-245 per-section energy measure read from the notes) and their difference (AC-1).
- **FR-002**: The section texture trace MUST offer, opt-in, each section's register (lowest, highest, mean pitch of pitched non-drum notes), the change in mean pitch from the previous section, and a "register raised" marker on sections labelled chorus whose mean pitch is above the previous section's (AC-2).
- **FR-003**: The score export MUST write each chord note's own articulation when a chord's notes differ in articulation; chords whose notes share one articulation export byte-identically (AC-3).
- **FR-004**: AC-4 (regeneration toward a new target checked by `song.energy_curve_fit`) needs research or owner ruling, because the CHART reads that metric; nothing of AC-4 is built here.
- **FR-005**: Stored songs and projects replay unchanged: no stored field is added; views are opt-in; without the opt-in every output is byte-identical; exported scores change only for chords with mixed articulation.
- **FR-006**: No metric registry row; no metric value, definition or stored score changes.
- **FR-007**: Read-only analysis; offline; no provider calls.

### Key Entities

- **Energy boundary**: from-section, to-section, planned change, measured change (or unknown), difference.
- **Section register**: lowest, highest, mean pitch (or none), change from previous, raised marker.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted energy song lists 2 boundaries with planned +0.4 and -0.4 and the missed drop shown (backlog.r8_122.ac01).
- **SC-002**: The planted chorus shows "register raised (+5.0)" and no verse shows the marker (backlog.r8_122.ac02).
- **SC-003**: The mixed chord round-trips both articulations with no articulation loss reported (backlog.r8_122.ac03).
- **SC-004**: backlog.r8_122.ac04 stays not built and is reported as waiting for a research ruling.
- **SC-005**: Each built check fails with its planted fault (MG-245 behaviour: no planned change, no register, one articulation per chord).
- **SC-006**: Existing analyze, section texture and score export outputs are byte-identical on every existing fixture without mixed-articulation chords.
- **SC-007**: On a 200-bar song with 12 sections both views finish in under 100 ms.

## Assumptions

- "Measured energy" per section is the MG-245 model (density, dynamics, register mean per bar, averaged over the section's bars).
- "Chorus" means a section whose label starts with "chorus" (case-insensitive), as in the section labels the generators write.

## Notes

- **Needs research or owner ruling**: AC-4.
- **Proposed splits** (the four parts touch three subsystems, over 3 hours together): MG-2395a analyze energy-change view (AC-1); MG-2395b section register view (AC-2); MG-2395c score export mixed chord articulation (AC-3); AC-4 stays parked under this id until the ruling.
