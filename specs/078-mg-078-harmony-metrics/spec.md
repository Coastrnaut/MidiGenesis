# Feature Specification: MG-078 Harmony metrics

**Feature Branch**: `main` (spec directory `078-mg-078-harmony-metrics`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-078 Harmony metrics: Measure scale/chord alignment, dissonance and cadence according to genre and intent. Acceptance: Synthetic consonant and intentionally dissonant fixtures yield interpretable results."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which dissonances? → A: Seconds, tritones and sevenths between simultaneous notes; weighting per genre allows intentional dissonance.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Harmony metrics (Priority: P1)

Scale/chord alignment, dissonance, cadence strength, harmonic rhythm, voice-leading smoothness and chromaticism with explanations.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Consonant vs intentionally dissonant fixtures ordered correctly with explanations.

**Acceptance Scenarios**:

1. **Given** a cluster-chord fixture, **When** measured, **Then** higher dissonance, lower alignment

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Harmony metrics MUST produce interpretable explanations.
- **FR-002**: Dissonance MUST be measurable without being forbidden.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 orderings correct.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
