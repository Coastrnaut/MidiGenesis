# Feature Specification: MG-080 Rhythm metrics

**Feature Branch**: `main` (spec directory `080-mg-080-rhythm-metrics`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-080 Rhythm metrics: Measure syncopation, groove, rhythmic diversity, accents and meter coherence. Acceptance: Known rhythm examples and stable normalized scores."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Syncopation model? → A: Mean metric-position weakness (downbeat 1, beat .75, eighth .5, sixteenth .25).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Rhythm metrics (Priority: P1)

Syncopation, groove consistency, rhythmic diversity, density consistency, accent alignment and meter coherence.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Off-beat fixture more syncopated and less metrically coherent; stable on repeat.

**Acceptance Scenarios**:

1. **Given** all off-beat notes, **When** measured, **Then** syncopation higher

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Rhythm metrics MUST be stable and normalized.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Known examples ordered.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
