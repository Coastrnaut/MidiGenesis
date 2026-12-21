# Feature Specification: Section contrast contributions listed apart (MG-3040)

**Feature Branch**: `feat/g-critique-5`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3040 (capability evaluation-metrics | section-contrast-report, 2 asks, started under owner decision
323). AC-1: onset, voicing and dynamics contributions listed apart. AC-2: density and material change reported apart;
skipped sections flagged. Each with a planted run the test must reject.

## Clarifications

### Session 2026-12-21

Answered by the agent with the recommended option under the owner's standing rule for routine, reversible choices.

- Q: Does this change song.section_contrast or any metric the CHART reads? → A: No. It is a new read-only report beside the MG-2034 report; song.section_contrast, its report and every metric stay unchanged (no _v2 id is needed, decision 325 does not apply).
- Q: What does each contribution measure? → A: For two consecutive measured segments: onset = half the L1 distance of their onset-position histograms on a 16-step bar grid; voicing = relative change of the mean number of pitched notes starting together; dynamics = absolute change of mean velocity / 127; density = relative change of onsets per bar (the MG-2034 rule); material = half the L1 distance of their pitch-class histograms (pitched notes). Each in [0, 1].
- Q: What counts as skipped? → A: A segment with no onset (the MG-2034 rule); it is listed with skipped true and the reason "no onset", and the pair across it compares its neighbours, as the metric does. A contribution that cannot be measured (voicing or material with no pitched onset on one side) is null with a reason, never 0.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what makes two sections differ (Priority: P1)

A musician or reviewer reads the section contrast parts report of a song and sees, for each consecutive pair of sections,
the onset, voicing, dynamics, density and material contributions each on its own, and which sections were skipped.

**Why this priority**: It is the whole acceptance (AC-1 and AC-2).

**Independent Test**: A planted three-section song: verse and chorus differ only in velocity, chorus and bridge only in
pitch classes, with a silent section between; the report lists dynamics high and the others 0 for the first pair, material
high for the second, and flags the silent section. A planted report that merges two contributions is rejected.

**Acceptance Scenarios**:

1. **Given** two sections that differ only in velocity, **When** the report is built, **Then** dynamics is above 0 and onset, voicing, density and material are 0.
2. **Given** two sections that differ only in pitch classes (same rhythm, velocity and voicing), **When** the report is built, **Then** material is above 0 and density is 0.
3. **Given** a section with no onset, **When** the report is built, **Then** it is listed with skipped true and reason "no onset", and no pair uses it.
4. **Given** a report where one contribution is missing or two are merged into one field, **When** the test's completeness check runs, **Then** it is rejected.

### Edge Cases

- Fewer than two measured segments: no pairs, and the reason is stated.
- A drum-only side: voicing and material are null with reason "no pitched onset".
- No declared sections: the MG-2034 8-bar fallback segments are used and named.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST use the segmentation of song.section_contrast and name its source (declared, fallback_8_bar_blocks or none).
- **FR-002**: For each consecutive pair of measured segments the report MUST list onset, voicing and dynamics contributions as separate fields.
- **FR-003**: For each pair it MUST list density and material change as separate fields.
- **FR-004**: Every segment MUST be listed with its bars and onsets; a skipped segment MUST say skipped true with its reason.
- **FR-005**: A contribution that cannot be measured MUST be null with a reason, never 0.
- **FR-006**: The report MUST be read-only and deterministic and MUST NOT change song.section_contrast or any other metric.

### Key Entities

- **Parts report** (`mg.section_contrast_parts/1`): source, segments, pairs, reason.
- **Pair**: from, to, onset, voicing, dynamics, density, material, and reasons for null fields.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted songs dynamics, onset position and material each move alone when only their feature changes (3 of 3: the other four are 0); a voicing change (notes added to chords) and a density change are each detected above 0.
- **SC-002**: 2 planted reports (a merged contribution, a skipped section not flagged) are each rejected.
- **SC-003**: song.section_contrast values on the existing MG-2034 fixtures are unchanged.

## Assumptions

- "Voicing" means how many pitched notes start together; "material" means which pitch classes are used.
