# Feature Specification: MG-087 Batch candidates

**Feature Branch**: `main` (spec directory `087-mg-087-batch-candidates`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-087 Batch candidates: Generate configurable populations including 100 candidates with seeds and bounded compute. Acceptance: Cancellation leaves valid partial outputs; repeat deterministic run matches."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Budget kinds? → A: Wall time and total-note budgets; cancellation flag checked between candidates.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Batch candidates (Priority: P1)

Configurable populations of 100 candidates with distinct seeds and bounded compute; cancellation leaves valid partial results.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: 100 valid distinct candidates; deterministic repeat; cancelled batch partial and valid; note budget stops early.

**Acceptance Scenarios**:

1. **Given** cancel set, **When** batch runs, **Then** partial valid output

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Batches MUST be deterministic and bounded.
- **FR-002**: Cancellation MUST leave valid partial output.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100 candidates.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
