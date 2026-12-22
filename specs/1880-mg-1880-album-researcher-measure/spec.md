# Feature Specification: Album continuity percentiles against the permutation baseline

**Feature Branch**: `feat/r7-g147-album` (spec folder `specs/1880-mg-1880-album-researcher-measure`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1880 (album, researcher: measure; source CAP-0354, unit RR18-0021). AC-1: The control is the existing
sequence permutation baseline: every order of the same tracks when the count is small, a seeded sample of shuffled
orders otherwise. The report gives each continuity metric for the album's order and its percentile among the controls,
as a descriptive number with no quality claim.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04), recorded as a lead-reviewable
decision.

- Q: Which join declaration are the measures read under? → A: The all-free join (no key or tempo relation, no bands):
  continuity reads values only, so the album's relation plan never changes them.
- Q: Which order does the report place, the album order or the proposed one? → A: The album order (the current order of
  the measured songs); an order profile, if given, changes the proposal but not the continuity report.
- Q: Is the album order itself one of the controls? → A: As in the sequence baseline: when exhaustive it is one of the
  orders and only the other orders count as equal ties; when sampled the controls are the 100,000 shuffled orders and
  the album order is placed among them without being counted.

## User Scenarios & Testing *(mandatory)*

The user is a researcher describing how the album's chosen order joins its songs, compared with the other orders of
the same songs.

### User Story 1 - Each continuity metric with its percentile among the album's own orders (Priority: P1)

The researcher asks the album sequence for continuity. For each of the nine song-to-song join measures (pitch jump,
density step, harmonic continuity, cadence at the join, closing long note, closing tonic, key distance in fifths, key
profile distance, tempo ratio) the report gives the album order's value and where it lies among the control orders.

**Why this priority**: A join measure on its own cannot be read without knowing what other orders of the same songs
would give; the percentile places it among them without claiming it is better or worse.

**Independent Test**: `cli.studio.album_continuity_percentile` builds 3- and 4-song albums and recomputes every
percentile itself over all orders of the songs.

**Acceptance Scenarios**:

1. **Given** an album of 3 measured songs, **When** continuity is asked for, **Then** the report names the method
   "exhaustive", 6 control orders, and for each metric the album order's value and its percentile, equal to an
   independent recomputation over the 6 orders.
2. **Given** an album above 8 measured songs, **When** continuity is asked for twice with the same seed, **Then** the
   method is "sampled" with the album order plus 100,000 seeded orders, and both reports are identical; a different
   seed may give different percentiles.
3. **Given** planted reports that rank the album order against one order only, or against a different control set,
   **When** they are checked, **Then** the test rejects them.
4. **Given** the album, **When** the sequence runs without the continuity option, **Then** the result is exactly as
   before.

### Edge Cases

- Fewer than two measured songs: nothing to order; continuity reports no controls and null percentiles.
- A metric with no defined value at any join of the album order: value and percentile are null (never 0).
- A control order whose value is unknown is left out of that metric's control count; the count used is reported.
- Ties: half of the other controls with an equal value count below.
- The report never changes the album and makes no quality claim.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The continuity metrics MUST be the nine existing song-to-song join measures, each measured once per
  ordered pair of measured songs on the realised notes.
- **FR-002**: The value of a metric for an order MUST be the mean over the order's adjacent joins where it is defined;
  unknown when it is defined at none.
- **FR-003**: The controls MUST be the existing sequence baseline: every order of the measured songs when there are at
  most 8 (exhaustive), else 100,000 orders shuffled from the sequence's seeded stream (seed 20261203 unless a seed
  is given); measured under the all-free join.
- **FR-004**: The percentile of the album order for a metric MUST be 100 x (controls with a lower value + half of the
  other controls with an equal value) / controls with a defined value; null with fewer than two such controls or an
  unknown album value.
- **FR-005**: The report MUST state the method, the control count, the seed when sampled, and a plain statement that the
  numbers are positions among the album's own orders, not quality judgements.
- **FR-006**: The report is given only when asked for; without it the sequence result is byte-identical. Read-only,
  offline, deterministic for a seed; no metric registry row.

### Key Entities

- **Continuity metric row**: metric id, album order value, percentile, controls counted.
- **Continuity report**: method, orders, seed, rows, statement.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the 3- and 4-song test albums every percentile equals an independent recomputation over all orders.
- **SC-002**: Two sampled runs with the same seed give identical reports.
- **SC-003**: 2 of 2 planted reports (one control order; a different control set) are rejected.
- **SC-004**: Without the option the sequence result is byte-identical.

## Assumptions

- The join measures and the permutation baseline exist (MG-759, MG-765) and are reused unchanged.
- "Lower" is only a direction for the percentile; no direction is called better.
