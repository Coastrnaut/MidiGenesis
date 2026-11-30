# Feature Specification: MG-081 Arrangement metrics

**Feature Branch**: `main` (spec directory `081-mg-081-arrangement-metrics`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-081 Arrangement metrics: Measure density, register collisions, instrumentation, balance and section contrast. Acceptance: Overcrowded fixture penalized with explanations; deliberate dense music allowed."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Is density penalized? → A: Collisions are reported; dense music is allowed by weights.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Arrangement metrics (Priority: P1)

Register collisions, role separation, density balance, coverage, section contrast and polyphony with explanations.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Overcrowded fixture has more collisions and less separation; explanation names collisions.

**Acceptance Scenarios**:

1. **Given** four overlapping piano tracks, **When** measured, **Then** collision rate high

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Arrangement metrics MUST explain penalties.
- **FR-002**: Deliberately dense music MUST remain allowed via weights.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Orderings correct.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
