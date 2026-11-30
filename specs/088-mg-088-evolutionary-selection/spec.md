# Feature Specification: MG-088 Evolutionary selection

**Feature Branch**: `main` (spec directory `088-mg-088-evolutionary-selection`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-088 Evolutionary selection: Implement rank/elitism/diversity selection with configurable population, generation and seed. Acceptance: Preserve elites and diversity on deterministic test landscape."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Diversity measure? → A: Jaccard distance over (role, 16th position, pitch) note sets.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Evolutionary selection (Priority: P1)

Rank, elitism and diversity selection with configurable population and seed.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Elites kept; unique survivors; zero diversity = pure ranking; distance properties.

**Acceptance Scenarios**:

1. **Given** diversity weight 0, **When** selection runs, **Then** top-ranked order

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Elites MUST be preserved.
- **FR-002**: Diversity MUST be configurable.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Elitism verified.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
