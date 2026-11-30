# Feature Specification: MG-082 Long-form metrics

**Feature Branch**: `main` (spec directory `082-mg-082-long-form-metrics`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-082 Long-form metrics: Measure repetition/variation, section transitions, tension, resolution and theme recurrence. Acceptance: Compare shuffled sections against coherent reference plans."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Coherence measure? → A: Correlation of planned section energy with measured density, theme presence, final resolution, tension release.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Long-form metrics (Priority: P1)

Repetition/variation, transitions, tension resolution, theme recurrence and energy-arc fit compare coherent plans to shuffled ones.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Coherent song beats an inverted-energy version on arc fit; theme recurrence > 0; final resolution 1.

**Acceptance Scenarios**:

1. **Given** inverted energy plan, **When** measured, **Then** lower arc fit

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Long-form metrics MUST distinguish coherent from shuffled plans.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 checks pass.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
