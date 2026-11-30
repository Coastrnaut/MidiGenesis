# Feature Specification: MG-091 Refinement orchestration

**Feature Branch**: `main` (spec directory `091-mg-091-refinement-orchestration`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-091 Refinement orchestration: Iteratively rank, mutate, regenerate and stop by budget or stagnation. Acceptance: Small run converges on known objective and reports no-improvement case."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Stop conditions? → A: Generation limit, stagnation limit, time budget or cancellation; reason reported.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Refinement orchestration (Priority: P1)

Iterative ranking, mutation and regeneration converge on a known objective and report no-improvement cases.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Monotone best-per-generation; flat objective stops on stagnation without improvement; cancellation reported.

**Acceptance Scenarios**:

1. **Given** a constant objective, **When** evolved, **Then** stopReason stagnation

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Evolution MUST stop by budget or stagnation.
- **FR-002**: No-improvement MUST be reported.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 runs correct.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
