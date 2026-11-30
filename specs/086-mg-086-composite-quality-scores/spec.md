# Feature Specification: MG-086 Composite quality scores

**Feature Branch**: `main` (spec directory `086-mg-086-composite-quality-scores`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-086 Composite quality scores: Implement at least 30 named metrics, per-genre weights, explanations and confidence/unknown states. Acceptance: Weights normalize, zero weights handled, missing metrics not silently scored zero."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Missing metrics? → A: Excluded from the weighted mean and reported; coverage shows the scorable weight share.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Composite scores (Priority: P1)

39 named metrics, normalized per-genre weights with optional targets, explanations and unknown handling.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Unknown excluded not zero; zero weights handled; targets applied; 10 profiles normalized and referencing catalog metrics.

**Acceptance Scenarios**:

1. **Given** an unknown metric, **When** scored, **Then** excluded, coverage < 1

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: At least 30 named metrics MUST exist.
- **FR-002**: Weights MUST normalize; zero weights MUST be handled.
- **FR-003**: Unknown metrics MUST NOT be scored as zero.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 39 metrics, 10 profiles.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
