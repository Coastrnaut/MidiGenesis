# Feature Specification: Richer synthetic calibration set for the calibrated fit

**Feature Branch**: `feat/g017-evaluation`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-1888 AC-2: "A richer synthetic calibration set lowers the number of degenerate bands (35 of 94 pop_rock, 43 of
95 common_practice, 25 of 95 electronic). A band that is still degenerate stays flagged band_degenerate with the advisory
fit. The check fails on an unflagged degenerate band, not on every degenerate band, since some metrics may be constant by
construction." (Research-only AC-1, the source-register duplicates, was removed from this id by research.)

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: no blocking questions); each answer is the recommended default, recorded as a reversible decision.

- Q: Which readers use the richer set? → A: Only the agent-facing calibrated fit (metric evaluation and style listing); the validity study, discovery lab, catalog checks and tools keep the original set.
- Q: Which split does a derived variant take? → A: The split of the piece it is derived from, so no held-out piece leaks into calibration.
- Q: Is the richer set a new schema version? → A: Yes, it is labelled as version 2 of the synthetic set; version 1 stays as it is.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - More metrics get a usable calibrated band (Priority: P1)

A researcher or agent asks for a song's metrics against a calibrated style. Today many bands for that style are
degenerate (the reference pieces never vary on that metric, so the band has no width) and those metrics fall back to the
advisory range. With a richer reference set, fewer bands are degenerate in each of the three calibrated styles, so more
metrics are read against a band that has real spread.

**Why this priority**: it is the acceptance: fewer degenerate bands per style.

**Independent Test**: count degenerate bands per style with the old and the richer reference set; the richer set has fewer
in each style.

**Acceptance Scenarios**:

1. **Given** the three calibrated styles, **When** the bands are fitted on the richer set, **Then** each style has fewer
   degenerate bands than with the original set (35 pop_rock, 43 common_practice, 25 electronic at the time of writing).
2. **Given** the style listing, **When** an agent reads it, **Then** the counts of calibrated and degenerate bands are those
   of the richer set.

---

### User Story 2 - A band that stays degenerate is still flagged (Priority: P1)

Some metrics are constant by construction, so a band may stay degenerate. Every degenerate band must still be marked as
degenerate and read against the advisory range, never presented as a calibrated fit.

**Why this priority**: an unflagged degenerate band would give a false calibrated verdict.

**Independent Test**: for every calibrated style, read all metrics of a song; each degenerate band is flagged and uses the
advisory fit; each flagged band is degenerate. The check fails only on an unflagged degenerate band.

**Acceptance Scenarios**:

1. **Given** a band whose width is at most twice the calibration margin, **When** a song is measured against it, **Then**
   it is flagged degenerate and its fit comes from the advisory range.
2. **Given** a band with real spread, **When** a song is measured, **Then** it is not flagged and its fit is calibrated.

---

### Edge Cases

- A metric constant by construction (the same value on every reference piece) stays degenerate; that is allowed.
- A metric unknown on most reference pieces stays insufficient (no band), not degenerate.
- The original reference set and everything else that reads it (the validity study, the discovery lab, the metric
  catalog checks) keep their results byte for byte.
- No metric value changes: the CHART, its lock rules and every number the CHART reads are untouched.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A richer synthetic reference set is offered beside the original one: every original piece plus derived
  variants of each piece that vary note density, loudness, note length, timing, melodic contour and the ending, built by
  fixed rules from the original pieces (original synthetic material, no corpus, no copied music, no human ratings), split
  into calibration and held-out parts before fitting (a variant takes its source piece's split), with ids unique across the set.
- **FR-002**: Calibrated fits offered to agents (the metric evaluation and the style listing) use bands fitted on the
  richer set.
- **FR-003**: In each of the three calibrated styles the richer set has fewer degenerate bands than the original set.
- **FR-004**: The degenerate rule is unchanged: a sufficient band whose width is at most twice the calibration margin.
  A degenerate band is flagged and read against the advisory range; a non-degenerate band is not flagged.
- **FR-005**: The original set, its fitted bands and every other reader of it are unchanged; no metric computation changes.
- **FR-006**: The check reports, per style, the degenerate counts of both sets and fails when a style does not drop, or
  when any degenerate band is not flagged (or a flagged band is not degenerate); it does not fail merely because some
  bands stay degenerate.

### Key Entities

- **Reference set**: labelled synthetic pieces with style, split and provenance.
- **Band**: per style and metric, the calibrated range, with sufficiency and the degenerate flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Degenerate band count drops in all three styles (each strictly below the original set's count).
- **SC-002**: 100% of degenerate bands are flagged and use the advisory fit; 0 non-degenerate bands are flagged.
- **SC-003**: The original set's fitted report is byte-identical before and after the change.

## Assumptions

- The counts in the acceptance (35/94, 43/95, 25/95) describe the original set at the time of writing; the check compares
  against the original set computed at test time, so a later registry change does not break it.
- Bands are descriptions of synthetic pieces, not real-world genre statistics or quality; the richer set does not change
  that meaning.
- Only the agent-facing calibrated fit moves to the richer set; the research studies keep the original set so that their
  recorded results stay reproducible.
