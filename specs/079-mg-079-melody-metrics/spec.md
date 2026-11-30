# Feature Specification: MG-079 Melody metrics

**Feature Branch**: `main` (spec directory `079-mg-079-melody-metrics`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-079 Melody metrics: Score contour, motif recurrence, interval distribution and phrase development. Acceptance: Compare purposeful motif variants to random-note fixtures without claiming taste certainty."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Taste certainty? → A: None claimed; metrics only describe structure.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Melody metrics (Priority: P1)

Contour, motif recurrence, interval distribution, stepwise ratio, leap recovery, entropy and phrase development.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Purposeful motif fixture vs random notes: recurrence and stepwise higher, entropy lower.

**Acceptance Scenarios**:

1. **Given** random notes, **When** measured, **Then** lower motif recurrence

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Melody metrics MUST separate motivic from random material.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 orderings correct.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
